/*******************************************************************************
* djinterp [chart]                                           chart_tests_marks.c
*
* The charts' suite, block "marks": the marks there are (chart_mark.h), and the
* charts they make of what they are drawn by.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_marks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, sin, sqrt
#include <stddef.h>  // NULL
#include <string.h>  // strcmp
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_mark.h"  // d_chart_boxes
#include "../../../../../inc/djinterp/modules/chart/c/chart_step.h"  // d_chart_stacked
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


/**
 * @brief Where a place in the data is in a chart of one panel.
 *
 * @param[in] _chart  the chart, drawn.
 * @param[in] _x      the number along x, or which name.
 * @param[in] _y      the same along y.
 * @return it; -1 for a place that is nowhere.
 */
static
struct dj_point2d
d_internal_tests_chart_at(
    const struct dj_chart* _chart,
    double                 _x,
    double                 _y
)
{
    const struct dj_chart_at at    = { 0u, _x, _y };
    struct dj_point2d        place = { -1.0, -1.0 };

    (void)d_chart_place(_chart,
                        at,
                        &place);

    return place;
}

/**
 * @brief Whether a line or an outline in a scene goes through a point.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the line.
 * @param[in] _at     the point.
 * @return true if so.
 */
static
bool
d_internal_tests_chart_through(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_point2d             _at
)
{
    const struct dj_path2d path = d_scene2d_path_of(_scene,
                                                    _item);

    return (d_path2d_distance(&path,
                              _at.x,
                              _at.y,
                              0.01) < 0.05);
}

/**
 * @brief Whether a shape in a scene has a point in it.
 *
 * @param[in] _scene  the scene.
 * @param[in] _item   the shape.
 * @param[in] _at     the point.
 * @return true if so.
 */
static
bool
d_internal_tests_chart_holds(
    const struct dj_scene2d*      _scene,
    const struct dj_scene2d_item* _item,
    struct dj_point2d             _at
)
{
    const struct dj_path2d path = d_scene2d_path_of(_scene,
                                                    _item);

    return d_path2d_contains(&path,
                             _at.x,
                             _at.y,
                             D_PATH2D_NONZERO,
                             0.01);
}

/*
d_tests_chart_marks_bars
  - a bar goes from 0 to its number by the scale
  - those of one region are side by side in its room, and do not lie on one
    another
  - lying they go down the picture in the order that is said
*/
bool
d_tests_chart_marks_bars(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* bars;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    bars = d_chart_add(&chart,
                       &frame,
                       d_chart_boxes());
    d_chart_bind(bars,
                 D_CHART_X,
                 "region");
    d_chart_bind(bars,
                 D_CHART_Y,
                 "units");
    d_chart_bind(bars,
                 D_CHART_COLOR,
                 "year");
    d_chart_bind(bars,
                 D_CHART_BESIDE,
                 "year");
    d_chart_scale(&chart,
                  D_CHART_COLOR)->measure = d_chart_named();
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_tests_chart_is_right(&scene));

    for (uint32_t row = 0u; row < D_TESTS_CHART_SALES; ++row)
    {
        const struct dj_scene2d_item* bar    = d_tests_chart_row(&scene,
                                                                 row);
        const double                  region = d_tests_chart_number(&frame,
                                                                    "region",
                                                                    row);
        const struct dj_point2d       end    = d_internal_tests_chart_at(
                                                   &chart,
                                                   region,
                                                   d_tests_chart_number(&frame,
                                                                        "units",
                                                                        row));
        const struct dj_point2d       ground = d_internal_tests_chart_at(&chart,
                                                                         region,
                                                                         0.0);

        D_TEST_REQUIRE(bar != NULL);
        // half the paper between bars is taken from each end
        D_TEST_EXPECT( (fabs(bar->y - end.y) < 0.51) &&
                       (fabs((bar->y + bar->height) - ground.y) < 0.51) );
        D_TEST_EXPECT( (row < 4u)
                       ? ((bar->x + bar->width) <= end.x)
                       : (bar->x >= end.x) );
        D_TEST_EXPECT(bar->width > 20.0);
    }

    d_chart_release(&chart);
    bars = d_chart_add(&chart,
                       &frame,
                       d_chart_boxes());
    d_chart_step(bars,
                 d_chart_ranked("region",
                                "units",
                                true));
    d_chart_step(bars,
                 d_chart_step_by(d_chart_summary("units",
                                                 D_CHART_SUM),
                                 "region"));
    d_chart_bind(bars,
                 D_CHART_Y,
                 "region");
    d_chart_bind(bars,
                 D_CHART_X,
                 "units_sum");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_chart_frame* sums = d_chart_rows(&chart,
                                                     0u);

    D_TEST_REQUIRE( (sums != NULL) &&
                    (sums->rows == 4u) );

    for (uint32_t row = 0u; row < 4u; ++row)
    {
        const struct dj_scene2d_item* bar = d_tests_chart_row(&scene,
                                                              row);
        const struct dj_point2d       end = d_internal_tests_chart_at(
                                                &chart,
                                                d_tests_chart_number(
                                                    sums,
                                                    "units_sum",
                                                    row),
                                                d_tests_chart_number(sums,
                                                                     "region",
                                                                     row));

        D_TEST_REQUIRE(bar != NULL);
        D_TEST_EXPECT( (fabs((bar->x + bar->width) - end.x) < 0.51) &&
                       (fabs((bar->y + (bar->height / 2.0)) - end.y) < 0.01) );
        D_TEST_EXPECT( (row == 0u) ||
                       ( (bar->y > d_tests_chart_row(&scene,
                                                     row - 1u)->y) &&
                         (bar->width < d_tests_chart_row(&scene,
                                                         row - 1u)->width) ) );
    }

    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_marks_stacks
  - the parts of a bar are one on another, with paper between them
  - a part of a ring is as far round as it is much, and they come to once round
  - what is written of a part is in the middle of it, and to be read there
*/
bool
d_tests_chart_marks_stacks(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* parts;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    parts = d_chart_add(&chart,
                        &frame,
                        d_chart_boxes());
    d_chart_step(parts,
                 d_chart_step_by(d_chart_stacked("units",
                                                 "region",
                                                 D_CHART_STACK_APART),
                                 "year"));
    d_chart_bind(parts,
                 D_CHART_X,
                 "year");
    d_chart_bind(parts,
                 D_CHART_Y,
                 "units_from");
    d_chart_bind(parts,
                 D_CHART_Y2,
                 "units_to");
    d_chart_bind(parts,
                 D_CHART_COLOR,
                 "region");
    d_chart_scale(&chart,
                  D_CHART_X)->measure = d_chart_named();
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    // a region of both years after another
    for (uint32_t row = 0u; row < 6u; ++row)
    {
        const struct dj_scene2d_item* under = d_tests_chart_row(&scene,
                                                                row);
        const struct dj_scene2d_item* over  = d_tests_chart_row(&scene,
                                                                row + 2u);

        D_TEST_REQUIRE( (under != NULL) &&
                        (over != NULL) );
        D_TEST_EXPECT( (fabs(under->y - (over->y + over->height) - 1.0) <
                        1e-6) &&
                       (fabs(under->x - over->x) < 1e-6) );
        D_TEST_EXPECT(memcmp(&under->fill.color,
                             &over->fill.color,
                             sizeof(under->fill.color)) != 0);
    }

    d_chart_release(&chart);
    chart.options.space       = d_chart_round(D_CHART_WAY_Y);
    chart.options.space.inner = 0.5;

    for (uint32_t layer = 0u; layer < 2u; ++layer)
    {
        parts              = d_chart_add(
            &chart,
            &frame,
            (layer == 0u) ? d_chart_boxes() : d_chart_words());
        parts->mark.inside = true;
        d_chart_step(parts,
                     d_chart_within("year",
                                    2026.0,
                                    2026.0));
        d_chart_step(parts,
                     d_chart_stacked("units",
                                     "region",
                                     D_CHART_STACK_SHARE));
        d_chart_bind(parts,
                     D_CHART_Y,
                     "units_from");
        d_chart_bind(parts,
                     D_CHART_Y2,
                     "units_to");
        d_chart_bind(parts,
                     D_CHART_COLOR,
                     "region");
    }

    d_chart_bind(parts,
                 D_CHART_TEXT,
                 "region");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_chart_frame* shares = d_chart_rows(&chart,
                                                       0u);

    D_TEST_REQUIRE( (shares != NULL)      &&
                    (shares->rows == 4u)  &&
                    (d_tests_chart_same(d_tests_chart_number(shares,
                                                             "units_to",
                                                             3u),
                                        1.0)) );

    for (uint32_t row = 0u; row < 4u; ++row)
    {
        const struct dj_scene2d_item* part = d_tests_chart_row(&scene,
                                                               row);
        const struct dj_scene2d_item* word = d_tests_chart_row(&scene,
                                                               row + 4u);
        const double                  from = d_tests_chart_number(shares,
                                                                  "units_from",
                                                                  row);
        const double                  to   = d_tests_chart_number(shares,
                                                                  "units_to",
                                                                  row);

        D_TEST_REQUIRE( (part != NULL)  &&
                        (word != NULL)  &&
                        (part->shape == D_SCENE2D_SHAPE_PATH) );

        for (double round = 0.005; round < 1.0; round += 0.01)
        {
            const struct dj_point2d at = d_internal_tests_chart_at(&chart,
                                                                   0.5,
                                                                   round);
            const bool              in = ( (round > (from + 0.003)) &&
                                           (round < (to - 0.003)) );

            D_TEST_EXPECT( (d_internal_tests_chart_holds(&scene,
                                                         part,
                                                         at) == in)  ||
                           (fabs(round - from) < 0.003)              ||
                           (fabs(round - to) < 0.003) );
        }

        const struct dj_point2d middle = d_internal_tests_chart_at(
                                             &chart,
                                             0.5,
                                             (from + to) / 2.0);

        D_TEST_EXPECT( (fabs(word->x - middle.x) < 1e-6) &&
                       (fabs(word->y - middle.y) < 8.0) );
        D_TEST_EXPECT(d_color_rgba_u8_contrast(word->fill.color,
                                               part->fill.color) >= 2.4);
    }

    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_marks_runs
  - a line goes through every one of its rows, in the order of what is along the
    chart, however they are
  - it is broken where one is missing
  - an area is between its two lines
  - round a plot both go back to where they begin
*/
bool
d_tests_chart_marks_runs(void)
{
    static const double      WHEN[12] =
        { 5.0, 1.0, 2.0, 3.0, 4.0, 0.0, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0 };
    static const char* const WHO[12] =
        { "a", "a", "a", "a", "a", "a", "b", "b", "b", "b", "b", "b" };
    double                   much[12] =
        { 9.0, 4.0, 6.0, 5.0, 7.0, 3.0, 1.0, 2.0, 0.0, 4.0, 2.0, 1.0 };
    double                   more[12];
    struct dj_chart_frame    frame;  // begun before they are read
    struct dj_chart          chart;
    struct dj_scene2d        scene;
    struct dj_chart_layer*   layer;

    for (uint32_t row = 0u; row < 12u; ++row)
    {
        more[row] = much[row] + 2.0;
    }

    much[8] = d_chart_missing();
    d_chart_frame_init(&frame);
    D_TEST_REQUIRE( (d_chart_frame_add(&frame,
                                       "when",
                                       D_CHART_FROM_DOUBLE,
                                       WHEN,
                                       0u,
                                       12u))  &&
                    (d_chart_frame_add(&frame,
                                       "who",
                                       D_CHART_FROM_TEXT,
                                       WHO,
                                       0u,
                                       12u))  &&
                    (d_chart_frame_add(&frame,
                                       "much",
                                       D_CHART_FROM_DOUBLE,
                                       much,
                                       0u,
                                       12u))  &&
                    (d_chart_frame_add(&frame,
                                       "more",
                                       D_CHART_FROM_DOUBLE,
                                       more,
                                       0u,
                                       12u)) );
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_lines());
    d_chart_bind(layer,
                 D_CHART_X,
                 "when");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "much");
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "who");
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_areas());
    d_chart_bind(layer,
                 D_CHART_X,
                 "when");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "much");
    d_chart_bind(layer,
                 D_CHART_Y2,
                 "more");
    d_chart_bind(layer,
                 D_CHART_GROUP,
                 "who");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_tests_chart_is_right(&scene));

    // a line is called after the first of its rows along the chart
    const struct dj_scene2d_item* a = d_tests_chart_row(&scene,
                                                        5u);
    const struct dj_scene2d_item* b = d_tests_chart_row(&scene,
                                                        6u);
    const struct dj_scene2d_item* c = d_tests_chart_row(&scene,
                                                        17u);

    D_TEST_REQUIRE( (a != NULL)  &&
                    (b != NULL)  &&
                    (c != NULL) );

    for (uint32_t row = 0u; row < 12u; ++row)
    {
        const double                  half =
            d_chart_is_number(much[row])
            ? ((much[row] + more[row]) / 2.0)
            : 0.0;
        const struct dj_scene2d_item* line = (row < 6u) ? a : b;

        if (d_chart_is_number(much[row]))
        {
            D_TEST_EXPECT(d_internal_tests_chart_through(
                              &scene,
                              line,
                              d_internal_tests_chart_at(&chart,
                                                        WHEN[row],
                                                        much[row])));
        }

        if ( (row < 6u)         &&
             (WHEN[row] > 0.0)  &&
             (WHEN[row] < 5.0) )
        {
            D_TEST_EXPECT(d_internal_tests_chart_holds(
                              &scene,
                              c,
                              d_internal_tests_chart_at(&chart,
                                                        WHEN[row],
                                                        half)));
            D_TEST_EXPECT(!d_internal_tests_chart_holds(
                               &scene,
                               c,
                               d_internal_tests_chart_at(&chart,
                                                         WHEN[row],
                                                         more[row] + 0.5)));
            D_TEST_EXPECT(!d_internal_tests_chart_holds(
                               &scene,
                               c,
                               d_internal_tests_chart_at(&chart,
                                                         WHEN[row],
                                                         much[row] - 0.5)));
        }
    }

    D_TEST_EXPECT(!d_internal_tests_chart_through(&scene,
                                                  b,
                                                  d_internal_tests_chart_at(
                                                      &chart,
                                                      2.0,
                                                      3.0)));
    D_TEST_EXPECT(!d_internal_tests_chart_through(&scene,
                                                  b,
                                                  d_internal_tests_chart_at(
                                                      &chart,
                                                      1.5,
                                                      2.5)));

    d_chart_release(&chart);
    chart.options.space = d_chart_round(D_CHART_WAY_X);
    layer               = d_chart_add(&chart,
                                      &frame,
                                      d_chart_lines());
    d_chart_step(layer,
                 d_chart_within("more",
                                5.0,
                                11.0));
    d_chart_bind(layer,
                 D_CHART_X,
                 "when");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "more");
    d_chart_bind(layer,
                 D_CHART_GROUP,
                 "who");
    d_chart_scale(&chart,
                  D_CHART_X)->measure = d_chart_named();
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_chart_at first = { 0u, 0.0, 5.0 };
    const struct dj_chart_at last  = { 0u, 5.0, 11.0 };
    struct dj_point2d        ends[2];

    D_TEST_REQUIRE( (d_chart_place(&chart,
                                   first,
                                   &ends[0])) &&
                    (d_chart_place(&chart,
                                   last,
                                   &ends[1])) );

    const struct dj_rect2d plot = d_chart_plot(&chart,
                                               0u);

    ends[1].x = (ends[0].x + ends[1].x) / 2.0;
    ends[1].y = (ends[0].y + ends[1].y) / 2.0;
    // the first name is at the top, and the last goes back to it
    D_TEST_EXPECT(fabs(ends[0].x - ((plot.x0 + plot.x1) / 2.0)) < 1e-6);
    D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                 d_tests_chart_row(&scene,
                                                                   5u),
                                                 ends[1]));
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

// ROWS
//   constant: how many rows a dense line has.
#define ROWS 40000u

/*
d_tests_chart_marks_dense
  - of a line with many points to a strip of the picture what is left goes as
    far up and down, begins and ends where it did, and is few points
  - one whose points are apart has all of them
*/
bool
d_tests_chart_marks_dense(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;
    double*                when;
    double*                much;
    uint32_t               low  = 0u;
    uint32_t               high = 0u;

    d_chart_frame_init(&frame);
    when = d_chart_frame_numbers(&frame,
                                 "when",
                                 D_CHART_NUMBER,
                                 ROWS);
    D_TEST_REQUIRE(when != NULL);

    for (uint32_t row = 0u; row < ROWS; ++row)
    {
        when[row] = (double)row;
    }

    much = d_chart_frame_numbers(&frame,
                                 "much",
                                 D_CHART_NUMBER,
                                 ROWS);
    D_TEST_REQUIRE(much != NULL);

    for (uint32_t row = 0u; row < ROWS; ++row)
    {
        much[row] = sin((double)row / 700.0) + (0.3 * sin((double)row * 2.4));
        low       = (much[row] < much[low]) ? row : low;
        high      = (much[row] > much[high]) ? row : high;
    }

    d_scene2d_init(&scene);
    d_chart_init(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_lines());
    d_chart_bind(layer,
                 D_CHART_X,
                 "when");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "much");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_scene2d_item* line = d_tests_chart_row(&scene,
                                                           0u);

    D_TEST_REQUIRE(line != NULL);
    D_TEST_EXPECT( (line->point_count > 1000u) &&
                   (line->point_count < (4u * 4u * 640u)) );

    // the farthest each way, and both ends
    const uint32_t kept[4] = { 0u, low, high, ROWS - 1u };

    for (uint32_t at = 0u; at < 4u; ++at)
    {
        D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                     line,
                                                     d_internal_tests_chart_at(
            &chart,
            (double)kept[at],
            d_chart_frame_find(&frame,
                               "much")->numbers[kept[at]])));
    }

    d_chart_step(layer,
                 d_chart_within("when",
                                0.0,
                                299.0));
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    line = d_tests_chart_row(&scene,
                             0u);
    D_TEST_EXPECT( (line != NULL) &&
                   (line->point_count == 300u) );
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_marks_places
  - a dot is where its row is, and as large by its area as it is much
  - a word is over what it is of, and one that would lie on another is left out
  - a rule goes from its one end to the other, or all across the plot
  - a level is as wide as the bar that it is of
*/
bool
d_tests_chart_marks_places(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_dots());
    d_chart_bind(layer,
                 D_CHART_X,
                 "units");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");
    d_chart_bind(layer,
                 D_CHART_SIZE,
                 "units");
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_words());
    d_chart_bind(layer,
                 D_CHART_X,
                 "units");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");
    d_chart_bind(layer,
                 D_CHART_TEXT,
                 "region");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const double each = d_tests_chart_row(&scene,
                                          0u)->radius / sqrt(120.0);

    for (uint32_t row = 0u; row < D_TESTS_CHART_SALES; ++row)
    {
        const double                  units = d_tests_chart_number(&frame,
                                                                   "units",
                                                                   row);
        const struct dj_scene2d_item* dot   = d_tests_chart_row(&scene,
                                                                row);
        const struct dj_scene2d_item* word  = d_tests_chart_row(&scene,
                                                                row + 8u);
        const struct dj_point2d       at    = d_internal_tests_chart_at(&chart,
                                                                        units,
                                                                        units);

        D_TEST_REQUIRE(dot != NULL);
        D_TEST_EXPECT( (fabs(dot->x - at.x) < 1e-6)  &&
                       (fabs(dot->y - at.y) < 1e-6)  &&
                       (fabs(dot->radius - (each * sqrt(units))) < 1e-6) );
        D_TEST_EXPECT( (!word) ||
                       ( (fabs(word->x - at.x) < 1e-6)  &&
                         (word->y < at.y)               &&
                         (strcmp(d_scene2d_text_of(&scene,
                                                   word),
                                 d_tests_chart_name(&frame,
                                                    "region",
                                                    row)) == 0) ) );
    }

    // 86 and 88 are too near one another for two words
    D_TEST_EXPECT( (d_tests_chart_row(&scene,
                                      9u) != NULL) &&
                   (d_tests_chart_row(&scene,
                                      14u) == NULL) );
    d_chart_release(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_boxes());
    d_chart_step(layer,
                 d_chart_step_by(d_chart_summary("units",
                                                 D_CHART_MEAN),
                                 "region"));
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units_mean");
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_rules());
    d_chart_step(layer,
                 d_chart_step_by(d_chart_summary("units",
                                                 D_CHART_LEAST | D_CHART_MOST),
                                 "region"));
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units_least");
    d_chart_bind(layer,
                 D_CHART_Y2,
                 "units_most");
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_levels());
    d_chart_step(layer,
                 d_chart_step_by(d_chart_summary("units",
                                                 D_CHART_MOST),
                                 "region"));
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units_most");
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_rules());
    d_chart_step(layer,
                 d_chart_summary("units",
                                 D_CHART_MEAN));
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units_mean");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    for (uint32_t row = 0u; row < 4u; ++row)
    {
        const struct dj_scene2d_item* bar     = d_tests_chart_row(&scene,
                                                                  row);
        const struct dj_scene2d_item* whisker = d_tests_chart_row(&scene,
                                                                  row + 4u);
        const struct dj_scene2d_item* level   = d_tests_chart_row(&scene,
                                                                  row + 8u);
        const double                  region  = (double)row;
        const double                  least   = d_tests_chart_number(
                                                    d_chart_rows(&chart,
                                                                 1u),
                                                    "units_least",
                                                    row);
        const double                  most    = d_tests_chart_number(
                                                    d_chart_rows(&chart,
                                                                 1u),
                                                    "units_most",
                                                    row);
        struct dj_point2d             at      = d_internal_tests_chart_at(
                                                    &chart,
                                                    region,
                                                    least);

        D_TEST_REQUIRE( (bar != NULL)      &&
                        (whisker != NULL)  &&
                        (level != NULL) );
        D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                     whisker,
                                                     at));
        at = d_internal_tests_chart_at(&chart,
                                       region,
                                       most);
        D_TEST_EXPECT( (d_internal_tests_chart_through(&scene,
                                                       whisker,
                                                       at)) &&
                       (d_internal_tests_chart_through(&scene,
                                                       level,
                                                       at)) );
        at.x = bar->x;
        D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                     level,
                                                     at));
        at.x = bar->x - 3.0;
        D_TEST_EXPECT(!d_internal_tests_chart_through(&scene,
                                                      level,
                                                      at));
    }

    const struct dj_rect2d plot = d_chart_plot(&chart,
                                               0u);
    struct dj_point2d      at   = d_internal_tests_chart_at(&chart,
                                                            0.0,
                                                            787.0 / 8.0);

    at.x = plot.x0;
    D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                 d_tests_chart_row(&scene,
                                                                   12u),
                                                 at));
    at.x = plot.x1;
    D_TEST_EXPECT(d_internal_tests_chart_through(&scene,
                                                 d_tests_chart_row(&scene,
                                                                   12u),
                                                 at));
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_marks_rooms
  - a bin goes from where it begins to where it ends
  - cells have all their room, by numbers as by names, and are darker for more
  - a span is from its first time to its last
  - a scale that things are side by side along ends where they do
*/
bool
d_tests_chart_marks_rooms(void)
{
    static const double      HOUR[6] = { 0.0, 2.0, 4.0, 0.0, 2.0, 4.0 };
    static const char* const DAY[6] =
        { "Mon", "Mon", "Mon", "Tue", "Tue", "Tue" };
    static const double      LOAD[6] = { 1.0, 5.0, 9.0, 3.0, 7.0, 11.0 };
    static const double      FROM[6] = { 0.0, 3.0, 2.0, 7.0, 5.0, 1.0 };
    static const double      TO[6]   = { 2.0, 6.0, 5.0, 9.0, 8.0, 4.0 };
    struct dj_chart_frame    frame;  // begun before they are read
    struct dj_chart          chart;
    struct dj_scene2d        scene;
    struct dj_chart_layer*   layer;

    d_chart_frame_init(&frame);
    D_TEST_REQUIRE( (d_chart_frame_add(&frame,
                                       "hour",
                                       D_CHART_FROM_DOUBLE,
                                       HOUR,
                                       0u,
                                       6u))  &&
                    (d_chart_frame_add(&frame,
                                       "day",
                                       D_CHART_FROM_TEXT,
                                       DAY,
                                       0u,
                                       6u))  &&
                    (d_chart_frame_add(&frame,
                                       "load",
                                       D_CHART_FROM_DOUBLE,
                                       LOAD,
                                       0u,
                                       6u))  &&
                    (d_chart_frame_add(&frame,
                                       "from",
                                       D_CHART_FROM_DOUBLE,
                                       FROM,
                                       0u,
                                       6u))  &&
                    (d_chart_frame_add(&frame,
                                       "to",
                                       D_CHART_FROM_DOUBLE,
                                       TO,
                                       0u,
                                       6u)) );
    D_TEST_REQUIRE( (d_chart_frame_is_time(&frame,
                                           "from")) &&
                    (d_chart_frame_is_time(&frame,
                                           "to")) );
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_cells());
    d_chart_bind(layer,
                 D_CHART_X,
                 "hour");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "day");
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "load");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_rect2d plot = d_chart_plot(&chart,
                                               0u);

    for (uint32_t row = 0u; row < 6u; ++row)
    {
        const struct dj_scene2d_item* cell = d_tests_chart_row(&scene,
                                                               row);

        D_TEST_REQUIRE(cell != NULL);
        D_TEST_EXPECT( (fabs(cell->width -
                             (((plot.x1 - plot.x0) / 3.0) - 1.0)) < 1e-6) &&
                       (fabs(cell->height -
                             (((plot.y1 - plot.y0) / 2.0) - 1.0)) < 1e-6) );
        D_TEST_EXPECT( (fabs(cell->x -
                             (plot.x0 +
                              ((double)(row % 3u) *
                               ((plot.x1 - plot.x0) / 3.0)) + 0.5)) < 1e-6) &&
                       ( (cell->y < ((plot.y0 + plot.y1) / 2.0)) ==
                         (row < 3u) ) );
        D_TEST_EXPECT( ((row % 3u) == 0u) ||
                       (d_color_rgba_u8_contrast(
                            cell->fill.color,
                            d_color_rgba_u8_from_rgb_hex(0xffffffu)) >
                        d_color_rgba_u8_contrast(
            d_tests_chart_row(&scene,
                              row - 1u)->fill.color,
            d_color_rgba_u8_from_rgb_hex(0xffffffu))) );
    }

    d_chart_release(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_boxes());
    d_chart_step(layer,
                 d_chart_binned_wide("load",
                                     4.0));
    d_chart_step(layer,
                 d_chart_step_by(d_chart_step_by(d_chart_summary(NULL,
                                                                 D_CHART_COUNT),
                                                 "load_from"),
                                 "load_to"));
    d_chart_bind(layer,
                 D_CHART_X,
                 "load_from");
    d_chart_bind(layer,
                 D_CHART_X2,
                 "load_to");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "count");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_chart_rows(&chart,
                               0u)->rows == 3u);

    for (uint32_t row = 0u; row < 3u; ++row)
    {
        const struct dj_scene2d_item* bin  = d_tests_chart_row(&scene,
                                                               row);
        const struct dj_point2d       from = d_internal_tests_chart_at(
                                                 &chart,
                                                 (double)row * 4.0,
                                                 2.0);

        D_TEST_REQUIRE(bin != NULL);
        D_TEST_EXPECT( (fabs(bin->x - from.x - 0.5) < 1e-6) &&
                       (fabs(bin->y - from.y) < 0.51) );
    }

    const struct dj_rect2d bins = d_chart_plot(&chart,
                                               0u);

    D_TEST_EXPECT( (fabs(d_internal_tests_chart_at(&chart,
                                                   0.0,
                                                   0.0).x - bins.x0) < 1e-6) &&
                   (fabs(d_internal_tests_chart_at(&chart,
                                                   12.0,
                                                   0.0).x - bins.x1) < 1e-6) );
    d_chart_release(&chart);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_boxes());
    d_chart_bind(layer,
                 D_CHART_X,
                 "from");
    d_chart_bind(layer,
                 D_CHART_X2,
                 "to");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "load");
    d_chart_scale(&chart,
                  D_CHART_Y)->measure = d_chart_named();
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    for (uint32_t row = 0u; row < 6u; ++row)
    {
        const struct dj_scene2d_item* span = d_tests_chart_row(&scene,
                                                               row);

        D_TEST_REQUIRE(span != NULL);
        D_TEST_EXPECT( (fabs(span->x - 0.5 - d_internal_tests_chart_at(
                                                 &chart,
                                                 FROM[row],
                                                 0.0).x) < 1e-6) &&
                       (fabs(span->x + span->width + 0.5 -
                             d_internal_tests_chart_at(
                                                               &chart,
                                                               TO[row],
                                                               0.0).x) <
                        1e-6) );
    }

    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_marks_written
  - cells end where they do, and so do the scales that they are along
  - words that are written on them change nothing of that
*/
bool
d_tests_chart_marks_written(void)
{
    static const double   AT[3] = { 0.0, 3.0, 6.0 };
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart       chart;
    struct dj_scene2d     scene;

    d_chart_frame_init(&frame);
    D_TEST_REQUIRE(d_chart_frame_add(&frame,
                                     "at",
                                     D_CHART_FROM_DOUBLE,
                                     AT,
                                     0u,
                                     3u));
    d_scene2d_init(&scene);
    d_chart_init(&chart);

    for (uint32_t written = 0u; written < 2u; ++written)
    {
        struct dj_chart_layer* layer = d_chart_add(
            &chart,
            &frame,
            (written == 0u) ? d_chart_cells() : d_chart_words());

        d_chart_bind(layer,
                     D_CHART_X,
                     "at");
        d_chart_bind(layer,
                     D_CHART_Y,
                     "at");
        d_chart_bind(layer,
                     (written == 0u) ? D_CHART_COLOR : D_CHART_TEXT,
                     "at");
        D_TEST_REQUIRE(d_chart_picture(&chart,
                                       &scene));

        const struct dj_rect2d  plot  = d_chart_plot(&chart,
                                                     0u);
        const struct dj_point2d least = d_internal_tests_chart_at(&chart,
                                                                  -1.5,
                                                                  -1.5);
        const struct dj_point2d most  = d_internal_tests_chart_at(&chart,
                                                                  7.5,
                                                                  7.5);

        D_TEST_EXPECT( (fabs(least.x - plot.x0) < 1e-6) &&
                       (fabs(least.y - plot.y1) < 1e-6) );
        D_TEST_EXPECT( (fabs(most.x - plot.x1) < 1e-6) &&
                       (fabs(most.y - plot.y0) < 1e-6) );
    }

    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}
