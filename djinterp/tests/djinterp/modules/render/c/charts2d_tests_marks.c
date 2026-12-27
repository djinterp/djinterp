/*******************************************************************************
* djinterp [render]                                       charts2d_tests_marks.c
*
* The charts' suite, block "marks": bars (bars2d.h), lines (lines2d.h), dots
* (dots2d.h), the parts of a whole (parts2d.h) and heat maps (heat2d.h), each
* drawn and held to the numbers it is of.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/charts2d_tests_marks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./charts2d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs, NAN
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
#include <stdlib.h>   // free, malloc
#include <string.h>   // strcmp
// tested
#include "../../../../../inc/djinterp/modules/render/c/bars2d.h"  // d_bars2d_*
#include "../../../../../inc/djinterp/modules/render/c/bins2d.h"  // d_bins2d_of
#include "../../../../../inc/djinterp/modules/render/c/chart2d.h"  // d_chart2d_*
#include "../../../../../inc/djinterp/modules/render/c/dots2d.h"  // d_dots2d_*
#include "../../../../../inc/djinterp/modules/render/c/heat2d.h"  // d_heat2d_*
#include "../../../../../inc/djinterp/modules/render/c/lines2d.h"  // d_lines2d_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_series
#include "../../../../../inc/djinterp/modules/render/c/parts2d.h"  // d_parts2d_*
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


/**
 * @brief Where a number is, up a chart.
 *
 * @param[in] _sales  the chart, laid out.
 * @param[in] _value  the number.
 * @return it.
 */
static
double
d_internal_tests_charts2d_up(
    const struct dj_tests_charts2d_sales* _sales,
    double                                _value
)
{
    return d_scale2d_place(&_sales->chart.axes.y.scale,
                           _value);
}

/**
 * @brief Where a number is, across a chart.
 *
 * @param[in] _sales  the chart, laid out.
 * @param[in] _value  the number.
 * @return it.
 */
static
double
d_internal_tests_charts2d_across(
    const struct dj_tests_charts2d_sales* _sales,
    double                                _value
)
{
    return d_scale2d_place(&_sales->chart.axes.x.scale,
                           _value);
}

/**
 * @brief Whether a line of a scene goes through a point.
 *
 * @param[in] _scene  the scene.
 * @param[in] _run    what the group of the line is called.
 * @param[in] _x      across.
 * @param[in] _y      down.
 * @return true if one of the group does.
 */
static
bool
d_internal_tests_charts2d_passes(
    const struct dj_scene2d* _scene,
    uint32_t                 _run,
    double                   _x,
    double                   _y
)
{
    const struct dj_scene2d_item* group = d_scene2d_find(_scene,
                                                         _run);

    for (uint32_t at = (uint32_t)(group - _scene->items); at < group->end; ++at)
    {
        const struct dj_scene2d_item* item = &_scene->items[at];

        if ( (item->role == D_TESTS_CHARTS2D_ROLE_MARK) &&
             (item->shape == D_SCENE2D_SHAPE_PATH) )
        {
            const struct dj_path2d path = d_scene2d_path_of(_scene,
                                                            item);

            if (d_path2d_distance(&path,
                                  _x,
                                  _y,
                                  0.01) < 0.05)
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief How dark a cell is, by how far its colour is from white.
 *
 * @param[in] _scene  the scene.
 * @param[in] _ref    what the cell is called.
 * @return it; 0 for no such cell.
 */
static
double
d_internal_tests_charts2d_dark(
    const struct dj_scene2d* _scene,
    uint32_t                 _ref
)
{
    const struct dj_scene2d_item* cell = d_tests_charts2d_mark(_scene,
                                                               _ref);

    return (cell) ? d_color_rgba_u8_contrast(
                        cell->fill.color,
                        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu)) : 0.0;
}

/*
d_tests_charts2d_marks_bars
  - a bar goes from nothing to its number, by the scale of its axis
  - bars side by side do not touch
  - those on one another have paper between them, and as parts they fill the
    plot
  - a pointer finds a bar by all the room over it
*/
bool
d_tests_charts2d_marks_bars(void)
{
    struct dj_bars2d_options how;  // filled before it is read

    d_bars2d_options_init(&how);

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        struct dj_tests_charts2d_sales sales;  // filled before they are read
        struct dj_bars2d               bars;
        const bool                     up    = (each < 3u);
        const enum dj_chart2d_stack    stack =
            (enum dj_chart2d_stack)(each % 3u);

        how.way   = (up) ? D_BARS2D_WAY_UP : D_BARS2D_WAY_RIGHT;
        how.stack = stack;
        d_tests_charts2d_open(&sales,
                              NULL);
        D_TEST_REQUIRE(d_bars2d_lay(&bars,
                                    &sales.chart,
                                    &how));
        D_TEST_EXPECT( (bars.up == up)                                    &&
                       (bars.stacked == (stack != D_CHART2D_STACK_NONE))  &&
                       (bars.keyed) );
        d_bars2d_draw(&bars,
                      &sales.scene);
        D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_MARK) == 12u);
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_SERIES) == 3u);

        for (uint32_t run = 0u; run < D_TESTS_CHARTS2D_RUNS; ++run)
        {
            for (uint32_t place = 0u; place < D_TESTS_CHARTS2D_PLACES; ++place)
            {
                const struct dj_scale2d* out  = &d_bars2d_out(&bars)->scale;
                const double             base =
                    (bars.stacked) ? sales.runs[run].bases[place] : 0.0;
                const double             from = d_scale2d_place(out,
                                                                base);
                const double             to   =
                    d_scale2d_place(out,
                                    sales.runs[run].tops[place]);
                const struct dj_rect2d   box  = d_bars2d_box(&bars,
                                                             run,
                                                             place);

                const double low  = (up) ? box.y1 : box.x0;
                const double high = (up) ? box.y0 : box.x1;

                D_TEST_EXPECT( (d_tests_charts2d_near(low,
                                                      from)) &&
                               (d_tests_charts2d_near(high,
                                                      to)) );

                const struct dj_scene2d_item* drawn = d_tests_charts2d_mark(
                    &sales.scene,
                    sales.refs[run][place]);

                D_TEST_REQUIRE(drawn != NULL);
                D_TEST_EXPECT( (drawn->x >= (box.x0 - 1e-6)) &&
                               (drawn->y >= (box.y0 - 1e-6)) );
                D_TEST_EXPECT( ((drawn->x + drawn->width) <= (box.x1 + 1e-6)) &&
                               ((drawn->y + drawn->height) <=
                                (box.y1 + 1e-6)) );
            }
        }

        const struct dj_rect2d first = d_bars2d_box(&bars,
                                                    0u,
                                                    0u);
        const struct dj_rect2d next  = d_bars2d_box(&bars,
                                                    1u,
                                                    0u);

        if (stack == D_CHART2D_STACK_NONE)
        {
            const double apart =
                (up) ? (next.x0 - first.x1) : (next.y0 - first.y1);

            D_TEST_EXPECT(apart >= (2.0 - 1e-6));

            // over the shortest bar there is, far from it
            const struct dj_rect2d        low   = d_bars2d_box(&bars,
                                                               2u,
                                                               0u);
            const struct dj_rect2d        plot  = sales.chart.axes.plot;
            const double                  x     =
                (up) ? ((low.x0 + low.x1) / 2.0) : (plot.x1 - 3.0);
            const double                  y     =
                (up) ? (plot.y0 + 3.0) : ((low.y0 + low.y1) / 2.0);
            const struct dj_scene2d_item* found = d_scene2d_hit(&sales.scene,
                                                                x,
                                                                y);

            D_TEST_REQUIRE(found != NULL);
            D_TEST_EXPECT(found->ref == sales.refs[2][0]);
        }
        else
        {
            const struct dj_scene2d_item* one = d_tests_charts2d_mark(
                                                    &sales.scene,
                                                    sales.refs[0][0]);
            const struct dj_scene2d_item* two = d_tests_charts2d_mark(
                                                    &sales.scene,
                                                    sales.refs[1][0]);
            const double                  gap =
                (up)
                ? (one->y - (two->y + two->height))
                : (two->x - (one->x + one->width));

            D_TEST_EXPECT(d_tests_charts2d_near(gap,
                                                2.0));
        }

        d_tests_charts2d_close(&sales);
    }

    return true;
}

/*
d_tests_charts2d_marks_bars_said
  - each has its number, and there is no scale beside them
  - what is below nothing goes the other way from the same line
  - what is missing has no bar
  - the bars go to the right where names would not fit under them
*/
bool
d_tests_charts2d_marks_bars_said(void)
{
    static const char* const LONG[D_TESTS_CHARTS2D_PLACES] =
        { "The first of the longest names there are",
          "The second of the longest names there are",
          "The third of the longest names there are",
          "The fourth of the longest names there are" };

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        struct dj_bars2d_options       how;  // filled before they are read
        struct dj_tests_charts2d_sales sales;
        struct dj_bars2d               bars;

        d_bars2d_options_init(&how);
        how.way = (each == 0u) ? D_BARS2D_WAY_UP : D_BARS2D_WAY_RIGHT;
        d_tests_charts2d_open(&sales,
                              NULL);
        sales.chart.run_count = 1u;
        sales.much[0][1]      = -10.0;
        sales.much[0][3]      = NAN;
        D_TEST_REQUIRE(d_bars2d_lay(&bars,
                                    &sales.chart,
                                    &how));
        D_TEST_EXPECT( (bars.labelled)  &&
                       (!bars.keyed)    &&
                       (!d_bars2d_out(&bars)->shown) );
        d_bars2d_draw(&bars,
                      &sales.scene);
        D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_MARK) == 3u);
        D_TEST_EXPECT( (d_tests_charts2d_says(&sales.scene,
                                              "30")) &&
                       (d_tests_charts2d_says(&sales.scene,
                                              "-10")) );
        D_TEST_EXPECT(d_scene2d_find(&sales.scene,
                                     sales.refs[0][3]) == NULL);

        const struct dj_rect2d up   = d_bars2d_box(&bars,
                                                   0u,
                                                   0u);
        const struct dj_rect2d down = d_bars2d_box(&bars,
                                                   0u,
                                                   1u);

        const double base =
            (each == 0u) ? (up.y1 - down.y0) : (up.x0 - down.x1);
        const double high = (each == 0u) ? (up.y1 - up.y0) : (up.x1 - up.x0);
        const double low  =
            (each == 0u) ? (down.y1 - down.y0) : (down.x1 - down.x0);

        D_TEST_EXPECT( (d_tests_charts2d_near(base,
                                              0.0)) &&
                       (d_tests_charts2d_near(high,
                                              3.0 * low)) );
        d_tests_charts2d_close(&sales);
    }

    struct dj_tests_charts2d_sales sales;  // filled before they are read
    struct dj_bars2d               bars;

    d_tests_charts2d_open(&sales,
                          NULL);
    D_TEST_REQUIRE(d_bars2d_lay(&bars,
                                &sales.chart,
                                NULL));
    D_TEST_EXPECT(bars.up);
    sales.chart.names = LONG;
    D_TEST_REQUIRE(d_bars2d_lay(&bars,
                                &sales.chart,
                                NULL));
    D_TEST_EXPECT(!bars.up);
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_marks_bins
  - the bars touch, but for the paper between them, and are as many as the bins
  - a bar is as high as there are numbers in its bin
  - there is a number at the end of a bin, and not a name
*/
bool
d_tests_charts2d_marks_bins(void)
{
    static const double            NUMBERS[20] =
        { 1.0, 2.0, 2.5, 3.0, 11.0, 12.0, 13.0, 14.0, 15.0, 16.0, 17.0, 18.0,
          21.0, 22.0, 23.0, 24.0, 25.0, 31.0, 32.0, 45.0 };
    const struct dj_scale2d        bins        = d_bins2d_of(1.0,
                                                             45.0,
                                                             20u,
                                                             5.0,
                                                             false);
    double                         counts[D_BINS2D_MOST];
    struct dj_bars2d_options       how;  // filled before they are read
    struct dj_tests_charts2d_sales sales;
    struct dj_bars2d               bars;

    D_TEST_REQUIRE(d_bins2d_fill(&bins,
                                 NUMBERS,
                                 20u,
                                 counts) == 20u);
    D_TEST_EXPECT( (counts[0] == 4.0)  &&
                   (counts[1] == 8.0)  &&
                   (counts[2] == 5.0) );
    d_bars2d_options_init(&how);
    how.bins = &bins;
    d_tests_charts2d_open(&sales,
                          NULL);
    sales.runs[0].values    = counts;
    sales.runs[0].refs      = NULL;
    sales.chart.run_count   = 1u;
    sales.chart.names       = NULL;
    sales.chart.place_count = d_bins2d_count(&bins);
    sales.chart.out.whole   = true;
    D_TEST_REQUIRE(d_bars2d_lay(&bars,
                                &sales.chart,
                                &how));

    const struct dj_rect2d one = d_bars2d_box(&bars,
                                              0u,
                                              0u);
    const struct dj_rect2d two = d_bars2d_box(&bars,
                                              0u,
                                              1u);

    D_TEST_EXPECT( (two.x0 > one.x1) &&
                   ((two.x0 - one.x1) <= 2.0) );
    D_TEST_EXPECT(d_tests_charts2d_near((two.y1 - two.y0),
                                        2.0 * (one.y1 - one.y0)));
    D_TEST_EXPECT( (d_internal_tests_charts2d_across(&sales,
                                                     10.0) >= one.x1) &&
                   (d_internal_tests_charts2d_across(&sales,
                                                     10.0) <= two.x0) );
    d_bars2d_draw(&bars,
                  &sales.scene);
    D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
    D_TEST_EXPECT( (d_tests_charts2d_says(&sales.scene,
                                          "10")) &&
                   (d_tests_charts2d_says(&sales.scene,
                                          "20")) );
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_marks_lines
  - each line goes through every one of its numbers
  - where a number is missing a line stops, and goes on after it
  - where a run has no place it goes on over it
  - a smooth one goes past none of its numbers
  - lines that end apart are named there, and have keys where they do not
*/
bool
d_tests_charts2d_marks_lines(void)
{
    static const double PLACES[D_TESTS_CHARTS2D_PLACES] =
        { 1.0, 2.0, 5.0, 11.0 };

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        struct dj_lines2d_options      how;  // filled before they are read
        struct dj_tests_charts2d_sales sales;
        struct dj_lines2d              lines;

        d_lines2d_options_init(&how);
        how.course = (enum dj_path2d_course)(each % 3u);
        d_tests_charts2d_open(&sales,
                              NULL);
        sales.chart.places = (each < 3u) ? NULL : PLACES;
        sales.chart.names  = (each < 3u) ? sales.chart.names : NULL;
        D_TEST_REQUIRE(d_lines2d_lay(&lines,
                                     &sales.chart,
                                     &how));
        d_lines2d_draw(&lines,
                       &sales.scene);
        D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_MARK) == 3u);
        D_TEST_EXPECT( (lines.ended)   &&
                       (!lines.keyed)  &&
                       (d_tests_charts2d_says(&sales.scene,
                                              "South")) );

        for (uint32_t run = 0u; run < D_TESTS_CHARTS2D_RUNS; ++run)
        {
            for (uint32_t place = 0u; place < D_TESTS_CHARTS2D_PLACES; ++place)
            {
                const double x = d_internal_tests_charts2d_across(
                    &sales,
                    (each < 3u) ? (double)place : PLACES[place]);

                D_TEST_EXPECT(d_internal_tests_charts2d_passes(
                                  &sales.scene,
                                  sales.runs[run].ref,
                                  x,
                                  d_internal_tests_charts2d_up(
                                      &sales,
                                      sales.much[run][place])));
            }
        }

        const struct dj_scene2d_item* drawn = d_tests_charts2d_mark(
                                                  &sales.scene,
                                                  201u);
        const struct dj_path2d        path  = d_scene2d_path_of(&sales.scene,
                                                                drawn);
        const struct dj_rect2d        box   = d_path2d_bounds(&path);

        // within half a unit: a box may have a curve's handles in it
        D_TEST_EXPECT( (box.y0 >= (d_internal_tests_charts2d_up(&sales,
                                                                40.0) - 0.5)) &&
                       (box.y1 <= (d_internal_tests_charts2d_up(&sales,
                                                                10.0) + 0.5)) );
        d_lines2d_release(&lines);
        d_tests_charts2d_close(&sales);
    }

    static const bool              THERE[D_TESTS_CHARTS2D_PLACES] =
        { true, false, true, true };
    struct dj_tests_charts2d_sales sales;  // filled before they are read
    struct dj_lines2d              lines;

    // one run has no number at a place, and another has no such place
    d_tests_charts2d_open(&sales,
                          NULL);
    sales.much[0][1]    = NAN;
    sales.much[1][1]    = NAN;
    sales.runs[1].there = THERE;
    sales.much[2][3]    = 10.0;
    D_TEST_REQUIRE(d_lines2d_lay(&lines,
                                 &sales.chart,
                                 NULL));
    d_lines2d_draw(&lines,
                   &sales.scene);
    D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));

    const double x = d_internal_tests_charts2d_across(&sales,
                                                      1.0);

    D_TEST_EXPECT(!d_internal_tests_charts2d_passes(
                       &sales.scene,
                       201u,
                       x,
                       d_internal_tests_charts2d_up(&sales,
                                                    35.0)));
    D_TEST_EXPECT(d_internal_tests_charts2d_passes(&sales.scene,
                                                   202u,
                                                   x,
                                                   d_internal_tests_charts2d_up(
                                                       &sales,
                                                       12.5)));

    // two of them end at 10
    D_TEST_EXPECT( (!lines.ended) &&
                   (lines.keyed) );
    d_lines2d_release(&lines);
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_marks_areas
  - there is nothing on the scale
  - the top of the last is the top of all of them
  - as parts of a whole they fill the plot
*/
bool
d_tests_charts2d_marks_areas(void)
{
    for (uint32_t each = 0u; each < 3u; ++each)
    {
        struct dj_lines2d_options      how;  // filled before they are read
        struct dj_tests_charts2d_sales sales;
        struct dj_lines2d              lines;

        d_lines2d_options_init(&how);
        how.area  = true;
        how.stack = (enum dj_chart2d_stack)each;
        d_tests_charts2d_open(&sales,
                              NULL);
        D_TEST_REQUIRE(d_lines2d_lay(&lines,
                                     &sales.chart,
                                     &how));
        d_lines2d_draw(&lines,
                       &sales.scene);
        D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_UNDER) == 3u);
        D_TEST_EXPECT( (lines.stacked == (each > 0u)) &&
                       (sales.chart.axes.y.scale.from == 0.0) );

        const double last = (each == 0u) ? 1.5 : (each == 1u) ? 36.5 : 1.0;

        D_TEST_EXPECT(d_internal_tests_charts2d_passes(
                          &sales.scene,
                          203u,
                          d_internal_tests_charts2d_across(&sales,
                                                           0.0),
                          d_internal_tests_charts2d_up(&sales,
                                                       last)));
        D_TEST_EXPECT( (each != 2u) ||
                       (d_tests_charts2d_near(d_internal_tests_charts2d_up(
                                                  &sales,
                                                  1.0),
                                              sales.chart.axes.plot.y0)) );
        d_lines2d_release(&lines);
        d_tests_charts2d_close(&sales);
    }

    return true;
}

/*
d_tests_charts2d_marks_dots
  - a dot is where its numbers are; one with a number missing is not drawn
  - one with four times as much is twice as wide, for it is its area that says
    it
  - the line that is least far from dots on a line is that line, and no name
    lies on it
  - one that is picked is lined with ink
*/
bool
d_tests_charts2d_marks_dots(void)
{
    static const char* const       NAMES[8] =
        { "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight" };
    struct dj_dots2d_dot           dots[8];
    struct dj_dots2d_options       how;  // filled before they are read
    struct dj_tests_charts2d_sales sales;
    struct dj_dots2d               laid;

    for (uint32_t at = 0u; at < 8u; ++at)
    {
        dots[at]      = d_dots2d_dot_of((double)at,
                                        3.0 + (2.0 * (double)at),
                                        NAMES[at]);
        dots[at].run  = (at >= 5u) ? 1u : 0u;
        dots[at].much = (double)((at + 1u) * (at + 1u));
        dots[at].ref  = 501u + at;
    }

    dots[6].y      = NAN;
    dots[2].picked = true;
    d_dots2d_options_init(&how);
    how.trend = true;
    d_tests_charts2d_open(&sales,
                          NULL);
    sales.chart.run_count = 2u;
    d_dots2d_lay(&laid,
                 &sales.chart,
                 dots,
                 8u,
                 &how);
    d_dots2d_draw(&laid,
                  &sales.scene);
    D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
    D_TEST_EXPECT( (laid.count == 7u)  &&
                   (laid.keyed)        &&
                   (!laid.many) );
    D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                  D_TESTS_CHARTS2D_ROLE_MARK) == 7u);
    D_TEST_EXPECT( (d_scene2d_find(&sales.scene,
                                   507u) == NULL) &&
                   (d_tests_charts2d_says(&sales.scene,
                                          "Three")) );

    for (uint32_t at = 0u; at < 5u; ++at)
    {
        const struct dj_scene2d_item* group = d_scene2d_find(&sales.scene,
                                                             501u + at);

        D_TEST_REQUIRE(group != NULL);
        D_TEST_EXPECT( (d_tests_charts2d_near(group->x,
                                              d_internal_tests_charts2d_across(
                                                  &sales,
                                                  dots[at].x))) &&
                       (d_tests_charts2d_near(group->y,
                                              d_internal_tests_charts2d_up(
                                                  &sales,
                                                  dots[at].y))) );
    }

    const struct dj_color_rgba_u8 ink   = sales.chart.axes.look.ink.color;
    const struct dj_color_rgba_u8 paper = sales.chart.axes.look.paper.color;

    D_TEST_EXPECT( (d_tests_charts2d_mark(&sales.scene,
                                          503u)->stroke.paint.color.r ==
                    ink.r) &&
                   (d_tests_charts2d_mark(&sales.scene,
                                          502u)->stroke.paint.color.r ==
                    paper.r) );

    // three dots or more have a line, and it is theirs
    D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                  D_TESTS_CHARTS2D_ROLE_TREND) == 1u);

    for (uint32_t at = 0u; at < sales.scene.item_count; ++at)
    {
        const struct dj_scene2d_item* item = &sales.scene.items[at];

        if (item->role == D_TESTS_CHARTS2D_ROLE_TREND)
        {
            const struct dj_path2d   path  = d_scene2d_path_of(&sales.scene,
                                                               item);
            const struct dj_affine2d space = d_scene2d_space_of(&sales.scene,
                                                                item);

            for (uint32_t dot = 0u; dot < 5u; ++dot)
            {
                const struct dj_rect2d box = d_dots2d_box(&laid,
                                                          dot);

                D_TEST_EXPECT(d_path2d_distance(
                                  &path,
                                  ((box.x0 + box.x1) / 2.0) - space.e,
                                  ((box.y0 + box.y1) / 2.0) - space.f,
                                  0.01) < 0.01);
            }
        }
    }

    how.sized = true;
    how.words = D_CHART2D_WORDS_NONE;
    d_dots2d_lay(&laid,
                 &sales.chart,
                 dots,
                 8u,
                 &how);

    const struct dj_rect2d small = d_dots2d_box(&laid,
                                                3u);
    const struct dj_rect2d large = d_dots2d_box(&laid,
                                                7u);

    D_TEST_EXPECT(d_tests_charts2d_near(large.x1 - large.x0,
                                        2.0 * (small.x1 - small.x0)));
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_marks_parts
  - nothing at all is no part
  - the largest comes first, and what is past the most goes together, with what
    it is
  - a ring says the whole in its middle
  - a hue goes with a thing wherever it comes
  - what is there is never none of it
*/
bool
d_tests_charts2d_marks_parts(void)
{
    static const char* const NAMES[6]  = { "a", "b", "c", "d", "e", "f" };
    static const double      VALUES[6] = { 5.0, 20.0, 0.0, 15.0, 10.0, 50.0 };

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        struct dj_parts2d_part         parts[6];
        struct dj_parts2d_options      how;  // filled before they are read
        struct dj_tests_charts2d_sales sales;
        struct dj_parts2d              laid;
        char                           text[D_NUMBER_TEXT_MAX];
        double                         all = 0.0;

        for (uint32_t at = 0u; at < 6u; ++at)
        {
            parts[at]     = d_parts2d_part_of(NAMES[at],
                                              VALUES[at]);
            parts[at].ref = 601u + at;
        }

        d_parts2d_options_init(&how);
        how.way      = (enum dj_parts2d_way)(each % 3u);
        how.most     = (each < 3u) ? 6u : 3u;
        how.rest_ref = 699u;
        how.ref      = 600u;
        d_tests_charts2d_open(&sales,
                              NULL);
        d_parts2d_lay(&laid,
                      &sales.chart,
                      parts,
                      6u,
                      &how);
        D_TEST_EXPECT( (laid.count == ((each < 3u) ? 5u : 3u)) &&
                       (laid.all == 100.0) );
        D_TEST_EXPECT( (laid.parts[0].value == 50.0)  &&
                       (laid.parts[0].at == 5u)       &&
                       (laid.parts[1].at == 1u) );

        const struct dj_scene2d_paint hue = d_look2d_series(
                                                &sales.chart.axes.look,
                                                5u);

        D_TEST_EXPECT( (laid.parts[0].paint.color.r == hue.color.r)  &&
                       (laid.parts[0].paint.color.g == hue.color.g)  &&
                       (laid.parts[0].paint.color.b == hue.color.b) );
        d_parts2d_draw(&laid,
                       &sales.scene);
        D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_MARK) ==
                      laid.count);
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_KEY) == laid.count);
        D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                      D_TESTS_CHARTS2D_ROLE_TOTAL) ==
                      ((how.way == D_PARTS2D_WAY_RING) ? 1u : 0u));
        D_TEST_EXPECT(d_tests_charts2d_says(&sales.scene,
                                            "Other") == (each >= 3u));

        for (uint32_t at = 0u; at < laid.count; ++at)
        {
            all += laid.parts[at].value;
        }

        D_TEST_EXPECT(all == laid.all);
        D_TEST_EXPECT( (each < 3u) ||
                       ( (laid.parts[2].many == 3u)   &&
                         (laid.parts[2].ref == 699u)  &&
                         (laid.parts[2].value == 30.0) ) );
        (void)d_parts2d_write_share(&laid,
                                    50.0,
                                    text);
        D_TEST_EXPECT(strcmp(text,
                             "50%") == 0);
        (void)d_parts2d_write_share(&laid,
                                    0.2,
                                    text);
        D_TEST_EXPECT(strcmp(text,
                             "0.2%") == 0);
        d_tests_charts2d_close(&sales);
    }

    return true;
}

/*
d_tests_charts2d_marks_heat
  - there is a cell for each, and more is darker on white paper
  - one that is missing is not one of nothing
  - two hues go out from the middle, which has none
  - the least and the most are said, unless the chart has no keys
*/
bool
d_tests_charts2d_marks_heat(void)
{
    struct dj_tests_charts2d_sales sales;  // filled before they are read
    struct dj_heat2d               heat;

    d_tests_charts2d_open(&sales,
                          NULL);
    sales.much[1][3] = NAN;
    D_TEST_REQUIRE(d_heat2d_lay(&heat,
                                &sales.chart,
                                NULL));
    D_TEST_EXPECT( (heat.least == 1.5)  &&
                   (heat.most == 40.0)  &&
                   (!heat.two)          &&
                   (heat.keyed) );
    d_heat2d_draw(&heat,
                  &sales.scene);
    D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
    D_TEST_EXPECT(d_scene2d_count(&sales.scene,
                                  D_TESTS_CHARTS2D_ROLE_MARK) == 12u);
    D_TEST_EXPECT( (d_tests_charts2d_says(&sales.scene,
                                          "West")) &&
                   (d_tests_charts2d_says(&sales.scene,
                                          "Apr")) );

    const double most  = d_internal_tests_charts2d_dark(&sales.scene,
                                                        sales.refs[0][2]);
    const double more  = d_internal_tests_charts2d_dark(&sales.scene,
                                                        sales.refs[0][0]);
    const double less  = d_internal_tests_charts2d_dark(&sales.scene,
                                                        sales.refs[1][2]);
    const double least = d_internal_tests_charts2d_dark(&sales.scene,
                                                        sales.refs[2][0]);

    D_TEST_EXPECT( (most > more)   &&
                   (more > less)   &&
                   (less > least)  &&
                   (least > 0.0) );
    D_TEST_EXPECT(d_scene2d_find(&sales.scene,
                                 sales.refs[1][3]) == NULL);

    // a pointer on the middle of a cell is on it
    const struct dj_rect2d        box   = d_heat2d_box(&heat,
                                                       1u,
                                                       2u);
    const struct dj_scene2d_item* found =
        d_scene2d_hit(&sales.scene,
                      (box.x0 + box.x1) / 2.0,
                      (box.y0 + box.y1) / 2.0);

    D_TEST_REQUIRE(found != NULL);
    D_TEST_EXPECT(found->ref == sales.refs[1][2]);
    d_heat2d_release(&heat);
    D_TEST_EXPECT( (heat.names == NULL) &&
                   (sales.chart.axes.y.names == NULL) );
    d_heat2d_release(&heat);
    sales.much[0][0]     = -40.0;
    sales.much[0][1]     = 0.0;
    sales.chart.how.keys = D_CHART2D_KEYS_NEVER;
    D_TEST_REQUIRE(d_heat2d_lay(&heat,
                                &sales.chart,
                                NULL));
    D_TEST_EXPECT( (heat.two)     &&
                   (!heat.keyed)  &&
                   (heat.middle == 0.0) );

    const struct dj_color_rgba_u8 cold   = d_heat2d_color(&heat,
                                                          -40.0);
    const struct dj_color_rgba_u8 middle = d_heat2d_color(&heat,
                                                          0.0);
    const struct dj_color_rgba_u8 warm   = d_heat2d_color(&heat,
                                                          40.0);

    D_TEST_EXPECT( (cold.b > cold.r) &&
                   (warm.r > warm.b) );
    D_TEST_EXPECT( (middle.r == middle.g) &&
                   (middle.g == middle.b) );
    d_heat2d_release(&heat);
    d_tests_charts2d_close(&sales);

    return true;
}

// MANY_RUNS, MANY_PLACES
//   constants: the most runs and the most places of a chart at random.
#define MANY_RUNS   9u
#define MANY_PLACES 60u

// dj_internal_tests_charts2d_any
//   struct: a chart at random, and all it is of.
struct dj_internal_tests_charts2d_any
{
    double                 values[MANY_RUNS][MANY_PLACES];
    double                 places[MANY_PLACES];
    bool                   there[MANY_PLACES];
    const char*            names[MANY_PLACES];
    struct dj_chart2d_run  runs[MANY_RUNS];
    struct dj_chart2d_rule rules[2];
    struct dj_chart2d      chart;
    struct dj_scene2d      scene;
};

/**
 * @brief A number at random: any, and now and then one that is missing, none at
 *        all, very large or very small.
 *
 * @param[in,out] _state  the numbers' state.
 * @return it.
 */
static
double
d_internal_tests_charts2d_value(
    uint32_t* _state
)
{
    const uint32_t kind  = d_tests_charts2d_next(_state,
                                                 16u);
    const double   value =
        ((double)d_tests_charts2d_next(_state,
                                       60000u) / 97.0) - 200.0;

    return (kind == 0u)
           ? NAN
           : (kind == 1u)
           ? 0.0
           : (kind == 2u)
           ? (value * 1e7)
           : (kind == 3u)
           ? (value * 1e-6)
           : value;
}

/**
 * @brief A chart at random: how many runs and places, of which numbers, named
 *        or not, with ends and lines someone asked for.
 *
 * @param[out]    _any    the chart, 640 by 360.
 * @param[in,out] _state  the numbers' state.
 */
static
void
d_internal_tests_charts2d_open_any(
    struct dj_internal_tests_charts2d_any* _any,
    uint32_t*                              _state
)
{
    static const char* const  LABELS[4] =
        { "", "One", "A name that goes on and on and does not end",
          "\xC3\x85ngstr\xC3\xB6m" };
    const struct dj_look2d    look      = d_tests_charts2d_look();
    struct dj_chart2d_options options;  // filled before it is read

    d_chart2d_options_init(&options);
    options.from  =
        (d_tests_charts2d_next(_state,
                               6u) == 0u)
        ? d_internal_tests_charts2d_value(_state)
        : NAN;
    options.to    =
        (d_tests_charts2d_next(_state,
                               6u) == 0u)
        ? d_internal_tests_charts2d_value(_state)
        : NAN;
    options.zero  = (d_tests_charts2d_next(_state,
                                           2u) == 0u);
    options.log   = (d_tests_charts2d_next(_state,
                                           4u) == 0u);
    options.ruled = (d_tests_charts2d_next(_state,
                                           2u) == 0u);
    options.keys  = (enum dj_chart2d_keys)d_tests_charts2d_next(_state,
                                                                3u);
    d_scene2d_init(&_any->scene);
    d_scene2d_set_view(&_any->scene,
                       0.0,
                       0.0,
                       640.0,
                       360.0);
    d_chart2d_init(&_any->chart,
                   &look,
                   d_rect2d_make(20.0,
                                 20.0,
                                 600.0,
                                 320.0),
                   &options);

    for (uint32_t run = 0u; run < MANY_RUNS; ++run)
    {
        for (uint32_t place = 0u; place < MANY_PLACES; ++place)
        {
            _any->values[run][place] = d_internal_tests_charts2d_value(_state);
        }

        _any->runs[run]       = d_chart2d_run_of(LABELS[d_tests_charts2d_next(
                                                            _state,
                                                            4u)],
                                                 d_look2d_series(&look,
                                                                 run),
                                                 _any->values[run]);
        _any->runs[run].there =
            (d_tests_charts2d_next(_state,
                                   3u) == 0u) ? _any->there : NULL;
        _any->runs[run].ref   = 201u + run;
    }

    for (uint32_t place = 0u; place < MANY_PLACES; ++place)
    {
        _any->places[place] =
            ((double)place * 3.7) + ((double)d_tests_charts2d_next(_state,
                                                                   300u) /
                                     100.0);
        _any->there[place]  = (d_tests_charts2d_next(_state,
                                                     5u) != 0u);
        _any->names[place]  = LABELS[d_tests_charts2d_next(_state,
                                                           4u)];
    }

    _any->rules[0].label    = "Goal";
    _any->rules[0].value    =
        ((double)d_tests_charts2d_next(_state,
                                       900u) / 3.0) - 100.0;
    _any->rules[0].ref      = 801u;
    _any->rules[1]          = _any->rules[0];
    _any->rules[1].label    = "";
    _any->rules[1].value   += 40.0;
    _any->chart.title       = LABELS[d_tests_charts2d_next(_state,
                                                           4u)];
    _any->chart.about       = LABELS[d_tests_charts2d_next(_state,
                                                           4u)];
    _any->chart.along.label = LABELS[d_tests_charts2d_next(_state,
                                                           4u)];
    _any->chart.along.whole = (d_tests_charts2d_next(_state,
                                                     2u) == 0u);
    _any->chart.out.label   = LABELS[d_tests_charts2d_next(_state,
                                                           4u)];
    _any->chart.out.whole   = (d_tests_charts2d_next(_state,
                                                     4u) == 0u);
    _any->chart.runs        = _any->runs;
    _any->chart.run_count   = d_tests_charts2d_next(_state,
                                                    MANY_RUNS + 1u);
    _any->chart.place_count = d_tests_charts2d_next(_state,
                                                    MANY_PLACES + 1u);
    _any->chart.names       =
        (d_tests_charts2d_next(_state,
                               3u) != 0u) ? _any->names : NULL;
    _any->chart.places      =
        (d_tests_charts2d_next(_state,
                               2u) != 0u) ? _any->places : NULL;
    _any->chart.rules       = _any->rules;
    _any->chart.rule_count  = d_tests_charts2d_next(_state,
                                                    3u);

    return;
}

/**
 * @brief Draws a chart as one of its kinds, with every choice at random.
 *
 * @param[in,out] _any    the chart.
 * @param[in]     _kind   bars, lines, dots, parts or cells.
 * @param[in,out] _state  the numbers' state.
 * @return true if it could be laid out.
 */
static
bool
d_internal_tests_charts2d_draw_any(
    struct dj_internal_tests_charts2d_any* _any,
    uint32_t                               _kind,
    uint32_t*                              _state
)
{
    struct dj_chart2d*          chart = &_any->chart;
    const enum dj_chart2d_words words =
        (enum dj_chart2d_words)d_tests_charts2d_next(_state,
                                                     3u);
    const enum dj_chart2d_stack stack =
        (enum dj_chart2d_stack)d_tests_charts2d_next(_state,
                                                     3u);
    const bool                  other = (d_tests_charts2d_next(_state,
                                                               2u) == 0u);
    bool                        laid  = true;

    if (_kind == 0u)
    {
        const struct dj_bars2d_options how =
            { (enum dj_bars2d_way)d_tests_charts2d_next(_state, 3u), stack,
              words, (other) ? 24.0 : 60.0, NULL };
        struct dj_bars2d               bars;  // filled before it is read

        laid = d_bars2d_lay(&bars,
                            chart,
                            &how);
        d_bars2d_draw(&bars,
                      &_any->scene);
    }
    else if (_kind == 1u)
    {
        const struct dj_lines2d_options how =
            { other, stack,
              (enum dj_path2d_course)d_tests_charts2d_next(_state, 3u),
              (d_tests_charts2d_next(_state, 2u) == 0u), words };
        struct dj_lines2d               lines;  // filled before it is read

        laid = d_lines2d_lay(&lines,
                             chart,
                             &how);
        d_lines2d_draw(&lines,
                       &_any->scene);
        d_lines2d_release(&lines);
    }
    else if (_kind == 2u)
    {
        const struct dj_dots2d_options how =
            { words, other, (d_tests_charts2d_next(_state, 2u) == 0u) };
        const uint32_t                 count =
            (chart->run_count > 0u) ? chart->place_count : 0u;
        struct dj_dots2d_dot           dots[MANY_PLACES];
        struct dj_dots2d               laid_out;  // filled before it is read

        for (uint32_t at = 0u; at < count; ++at)
        {
            dots[at]      = d_dots2d_dot_of(_any->values[1][at],
                                            _any->values[0][at],
                                            _any->names[at]);
            dots[at].much = fabs(_any->values[2][at]);
            dots[at].run  = at % chart->run_count;
        }

        d_dots2d_lay(&laid_out,
                     chart,
                     dots,
                     count,
                     &how);
        d_dots2d_draw(&laid_out,
                      &_any->scene);
    }
    else if (_kind == 3u)
    {
        const struct dj_parts2d_options how =
            { (enum dj_parts2d_way)d_tests_charts2d_next(_state, 3u), other,
              d_tests_charts2d_next(_state, 30u), "The rest", 0u, 0u };
        struct dj_parts2d_part          parts[MANY_PLACES];
        struct dj_parts2d               laid_out;  // filled before it is read

        for (uint32_t at = 0u; at < chart->place_count; ++at)
        {
            parts[at] = d_parts2d_part_of(_any->names[at],
                                          _any->values[0][at]);
        }

        d_parts2d_lay(&laid_out,
                      chart,
                      parts,
                      chart->place_count,
                      &how);
        d_parts2d_draw(&laid_out,
                       &_any->scene);
    }
    else
    {
        const struct dj_heat2d_options how = { words, (other) ? NAN : 12.0 };
        struct dj_heat2d               heat;  // filled before it is read

        laid = d_heat2d_lay(&heat,
                            chart,
                            &how);
        d_heat2d_draw(&heat,
                      &_any->scene);
        d_heat2d_release(&heat);
    }

    return laid;
}

/*
d_tests_charts2d_marks_any
  - all of a chart is in the room it has, and every place in it is a number
*/
bool
d_tests_charts2d_marks_any(void)
{
    struct dj_internal_tests_charts2d_any* any   =
        (struct dj_internal_tests_charts2d_any*)malloc(sizeof(*any));
    uint32_t                               state = 2026u;

    D_TEST_REQUIRE(any != NULL);

    for (uint32_t each = 0u; each < 3000u; ++each)
    {
        d_internal_tests_charts2d_open_any(any,
                                           &state);
        D_TEST_EXPECT(d_internal_tests_charts2d_draw_any(any,
                                                         each % 5u,
                                                         &state));
        D_TEST_EXPECT(d_tests_charts2d_is_right(&any->scene));
        d_chart2d_release(&any->chart);
        d_scene2d_release(&any->scene);
    }

    free(any);

    return true;
}
