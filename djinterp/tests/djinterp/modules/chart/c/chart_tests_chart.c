/*******************************************************************************
* djinterp [chart]                                           chart_tests_chart.c
*
* The charts' suite, block "chart": a chart as a whole (chart.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_chart.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // fabs
#include <stddef.h>  // NULL
#include <string.h>  // strcmp, strstr
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_mark.h"  // d_chart_boxes
#include "../../../../../inc/djinterp/modules/chart/c/chart_step.h"  // d_chart_stacked
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


// D_TESTS_CHART_KEY, D_TESTS_CHART_TICK, D_TESTS_CHART_AXIS, D_TESTS_CHART_GRID
//   constants: what the words of keys and of axes are called in these scenes,
// and the lines of axes and those across.
#define D_TESTS_CHART_KEY  71u
#define D_TESTS_CHART_TICK 72u
#define D_TESTS_CHART_AXIS 73u
#define D_TESTS_CHART_GRID 74u

/**
 * @brief Begins a chart of bars, whose keys and axes have roles.
 *
 * @param[out] _chart  the chart.
 * @param[in]  _frame  its table.
 * @return its layer.
 */
static
struct dj_chart_layer*
d_internal_tests_chart_begin(
    struct dj_chart*             _chart,
    const struct dj_chart_frame* _frame
)
{
    struct dj_chart_layer* layer;

    d_chart_init(_chart);
    _chart->options.look.roles.key  = D_TESTS_CHART_KEY;
    _chart->options.look.roles.tick = D_TESTS_CHART_TICK;
    _chart->options.look.roles.axis = D_TESTS_CHART_AXIS;
    _chart->options.look.roles.grid = D_TESTS_CHART_GRID;
    layer                           = d_chart_add(_chart,
                                                  _frame,
                                                  d_chart_boxes());
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");

    return layer;
}

/**
 * @brief Whether a chart can not be drawn, and says so in these words.
 *
 * @param[in,out] _chart  the chart.
 * @param[in]     _code   what kind of thing is wrong.
 * @param[in]     _text   the words.
 * @return true if so, and nothing of it was drawn.
 */
static
bool
d_internal_tests_chart_says(
    struct dj_chart*         _chart,
    enum dj_chart_fault_code _code,
    const char*              _text
)
{
    struct dj_scene2d scene;  // begun before it is read
    bool              says;

    d_scene2d_init(&scene);
    says = ( (!d_chart_draw(_chart,
                            &scene))        &&
             (_chart->fault.code == _code)  &&
             (strcmp(_chart->fault.text,
                     _text) == 0)           &&
             (scene.item_count <= 1u) );
    d_scene2d_release(&scene);

    return says;
}

/**
 * @brief A mark of a program's own: a flag at each row.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_tests_chart_flags(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    for (uint32_t at = 0u; at < _count; ++at)
    {
        struct dj_point2d place;

        if (d_chart_pen_point(_pen,
                              _rows[at],
                              &place))
        {
            const double            high = d_chart_pen_value(_pen,
                                                             D_CHART_OWN,
                                                             _rows[at]) / 10.0;
            struct dj_scene2d_item* flag = d_scene2d_rect(_pen->scene,
                                                          place.x,
                                                          place.y - high,
                                                          _mark->size,
                                                          high,
                                                          0.0);

            flag->fill = d_chart_pen_paint(_mark,
                                           _pen,
                                           _rows[at]);
            d_chart_pen_done(_mark,
                             _pen,
                             _rows[at],
                             flag);
        }
    }

    return;
}

/**
 * @brief A space of a program's own: a flat one with its ways changed about.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _x      how far x is.
 * @param[in] _y      how far y is.
 * @return where it is.
 */
static
struct dj_point2d
d_internal_tests_chart_crossed(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    double                       _x,
    double                       _y
)
{
    struct dj_point2d at;

    (void)_space;
    at.x = _plot.x0 + (_y * (_plot.x1 - _plot.x0));
    at.y = _plot.y0 + (_x * (_plot.y1 - _plot.y0));

    return at;
}

/*
d_tests_chart_chart_panels
  - there is one for each name that is in a row, all of a size, in rows as they
    fit
  - on one scale a number is as high in every one, and on its own as high as it
    can be
  - a layer that has not got the column is in all of them
  - more than can be looked at are not drawn
*/
bool
d_tests_chart_chart_panels(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart_frame  target;
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;
    static const double    HUNDRED[1] = { 100.0 };

    d_tests_chart_sales(&frame);
    d_chart_frame_init(&target);
    D_TEST_REQUIRE(d_chart_frame_add(&target,
                                     "at",
                                     D_CHART_FROM_DOUBLE,
                                     HUNDRED,
                                     0u,
                                     1u));
    d_scene2d_init(&scene);
    layer = d_internal_tests_chart_begin(&chart,
                                         &frame);
    d_chart_bind(layer,
                 D_CHART_X,
                 "year");
    d_chart_panels(&chart,
                   "region",
                   NULL);
    layer = d_chart_add(&chart,
                        &target,
                        d_chart_rules());
    d_chart_bind(layer,
                 D_CHART_Y,
                 "at");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_tests_chart_is_right(&scene));
    D_TEST_EXPECT(d_chart_panel_count(&chart) == 4u);

    const struct dj_rect2d first = d_chart_plot(&chart,
                                                0u);
    uint32_t               lines = 0u;

    for (uint32_t panel = 0u; panel < 4u; ++panel)
    {
        const struct dj_rect2d plot = d_chart_plot(&chart,
                                                   panel);

        D_TEST_EXPECT( (fabs((plot.x1 - plot.x0) - (first.x1 - first.x0)) <
                        1e-6) &&
                       (fabs((plot.y1 - plot.y0) - (first.y1 - first.y0)) <
                        1e-6) );
        D_TEST_EXPECT( (panel == 0u)         ||
                       (plot.x0 > first.x0)  ||
                       (plot.y0 > first.y0) );
    }

    for (uint32_t at = 0u; at < scene.item_count; ++at)
    {
        lines += (scene.items[at].ref == 9u) ? 1u : 0u;
    }

    D_TEST_EXPECT( (lines == 4u) &&
                   (d_rect2d_is_none(d_chart_plot(&chart,
                                                  4u))) );
    // 120 of North is higher than 64 of East, by as much as it is more
    D_TEST_EXPECT(fabs((d_tests_chart_row(&scene,
                                          0u)->height / d_tests_chart_row(
                                                            &scene,
                                                            2u)->height) -
                       (120.0 / 64.0)) < 0.05);
    chart.options.own_y = true;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const struct dj_rect2d own = d_chart_plot(&chart,
                                              2u);

    D_TEST_EXPECT(d_tests_chart_row(&scene,
                                    6u)->height > ((own.y1 - own.y0) * 0.6));
    d_chart_panels(&chart,
                   "region",
                   "year");
    chart.options.own_y = false;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT( (d_chart_panel_count(&chart) == 8u)           &&
                   (d_chart_plot(&chart,
                                 3u).y0 == d_chart_plot(&chart,
                                                        0u).y0)  &&
                   (d_chart_plot(&chart,
                                 4u).y0 > d_chart_plot(&chart,
                                                       0u).y0) );
    chart.options.wrap = 1u;
    d_chart_panels(&chart,
                   "region",
                   NULL);
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT( (d_chart_plot(&chart,
                                 3u).x0 == d_chart_plot(&chart,
                                                        0u).x0) &&
                   (d_chart_plot(&chart,
                                 3u).y0 > d_chart_plot(&chart,
                                                       2u).y0) );
    d_chart_panels(&chart,
                   "regions",
                   NULL);
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_COLUMN,
                      "there is no column 'regions'; there is 'region'"));

    double* many = d_chart_frame_numbers(&target,
                                         "many",
                                         D_CHART_NUMBER,
                                         1u);

    D_TEST_REQUIRE(many != NULL);
    d_chart_frame_release(&target);
    many = d_chart_frame_numbers(&target,
                                 "many",
                                 D_CHART_NUMBER,
                                 1000u);
    D_TEST_REQUIRE(many != NULL);

    for (uint32_t row = 0u; row < 1000u; ++row)
    {
        many[row] = (double)row;
    }

    d_chart_release(&chart);
    layer = d_chart_add(&chart,
                        &target,
                        d_chart_dots());
    d_chart_bind(layer,
                 D_CHART_X,
                 "many");
    d_chart_panels(&chart,
                   "many",
                   NULL);
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_ASK,
                      "1000 panels are more than can be looked at"));
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&target);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_chart_keys
  - a key for each name that is drawn, and none for one alone or for what an
    axis says
  - colours that are how much have a key from the least to the most
  - one of no use is not drawn, nor any that is not wanted
  - a scale is called what its column is, or what is said
*/
bool
d_tests_chart_chart_keys(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    layer = d_internal_tests_chart_begin(&chart,
                                         &frame);
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 0u);
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "region");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 0u);
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "year");
    d_chart_scale(&chart,
                  D_CHART_COLOR)->measure = d_chart_named();
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 2u);
    chart.options.keys = false;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 0u);
    chart.options.keys = true;
    d_chart_step(layer,
                 d_chart_within("year",
                                2026.0,
                                2026.0));
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 0u);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_rules());
    d_chart_bind_number(layer,
                        D_CHART_Y,
                        100.0);
    d_chart_bind_text(layer,
                      D_CHART_COLOR,
                      "Target");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 2u);
    d_chart_release(&chart);
    layer = d_internal_tests_chart_begin(&chart,
                                         &frame);
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "units");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    // what it is of, a word at each end, and the colours between them
    D_TEST_EXPECT(d_scene2d_count(&scene,
                                  D_TESTS_CHART_KEY) == 4u);

    bool found = false;
    bool named = false;

    d_chart_label(&chart,
                  D_CHART_Y,
                  "Tons");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    for (uint32_t at = 0u; at < scene.item_count; ++at)
    {
        const struct dj_scene2d_item* item = &scene.items[at];

        if (item->shape == D_SCENE2D_SHAPE_TEXT)
        {
            found = ( (found) ||
                      ( (item->role == D_TESTS_CHART_TICK) &&
                        (strcmp(d_scene2d_text_of(&scene,
                                                  item),
                                "Tons") == 0) ) );
            named = ( (named) ||
                      ( (item->role == D_TESTS_CHART_KEY) &&
                        (strcmp(d_scene2d_text_of(&scene,
                                                  item),
                                "units") == 0) ) );
        }
    }

    D_TEST_EXPECT( (found) &&
                   (named) );
    d_chart_scale(&chart,
                  D_CHART_X)->shown = false;
    d_chart_scale(&chart,
                  D_CHART_Y)->shown = false;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    D_TESTS_CHART_TICK) == 0u) &&
                   (d_scene2d_count(&scene,
                                    D_TESTS_CHART_GRID) > 0u) );

    // nor is there a line at 0 where the ways have no lines across either
    const uint32_t lines = d_scene2d_count(&scene,
                                           D_TESTS_CHART_AXIS);

    d_chart_scale(&chart,
                  D_CHART_X)->ruled = false;
    d_chart_scale(&chart,
                  D_CHART_Y)->ruled = false;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT( (d_scene2d_count(&scene,
                                    D_TESTS_CHART_AXIS) < lines) &&
                   (d_scene2d_count(&scene,
                                    D_TESTS_CHART_GRID) == 0u) );
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/**
 * @brief Whether a chart's keys are of so many things, and the last of them is
 *        called so.
 *
 * @param[in] _scene  the chart, drawn.
 * @param[in] _count  how many.
 * @param[in] _last   what the last is called.
 * @return true if so.
 */
static
bool
d_internal_tests_chart_keyed(
    const struct dj_scene2d* _scene,
    uint32_t                 _count,
    const char*              _last
)
{
    const char* last  = "";
    uint32_t    count = 0u;

    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        const struct dj_scene2d_item* item = &_scene->items[at];

        if ( (item->shape == D_SCENE2D_SHAPE_TEXT) &&
             (item->role == D_TESTS_CHART_KEY) )
        {
            last   = d_scene2d_text_of(_scene,
                                       item);
            count += 1u;
        }
    }

    return ( (count == _count) &&
             (strcmp(last,
                     _last) == 0) );
}

/*
d_tests_chart_chart_many
  - the names past the last colour have one key together, which says how many;
    one alone has its own name there
  - so have those past the last symbol, and all of them that symbol
  - keys that would take more than half of the room are not drawn
  - a chart that is a picture has paper about it
*/
bool
d_tests_chart_chart_many(void)
{
    static const char* const NAMES[12] =
        { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l" };
    static const double      PLACES[12] =
        { 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0 };
    struct dj_chart_frame    frame;  // begun before they are read
    struct dj_chart          chart;
    struct dj_scene2d        scene;
    struct dj_chart_layer*   layer;

    d_scene2d_init(&scene);
    d_chart_frame_init(&frame);
    d_chart_frame_add(&frame,
                      "at",
                      D_CHART_FROM_DOUBLE,
                      PLACES,
                      0u,
                      12u);
    d_chart_frame_add(&frame,
                      "name",
                      D_CHART_FROM_TEXT,
                      NAMES,
                      0u,
                      12u);
    d_chart_init(&chart);
    chart.options.look.roles.key = D_TESTS_CHART_KEY;
    layer                        = d_chart_add(&chart,
                                               &frame,
                                               d_chart_dots());
    d_chart_bind(layer,
                 D_CHART_X,
                 "at");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "at");
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 "name");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_internal_tests_chart_keyed(&scene,
                                               9u,
                                               "4 others"));
    D_TEST_EXPECT(d_chart_plot(&chart,
                               0u).x1 <= (640.0 - 16.0));
    chart.options.others = "autres";
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_internal_tests_chart_keyed(&scene,
                                               9u,
                                               "4 autres"));
    chart.options.height = 40.0;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_internal_tests_chart_keyed(&scene,
                                               0u,
                                               ""));
    chart.options.height = 400.0;
    d_chart_step(layer,
                 d_chart_within("at",
                                0.0,
                                8.0));
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_internal_tests_chart_keyed(&scene,
                                               9u,
                                               "i"));
    d_chart_bind(layer,
                 D_CHART_COLOR,
                 NULL);
    d_chart_bind(layer,
                 D_CHART_SHAPE,
                 "name");
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_internal_tests_chart_keyed(&scene,
                                               8u,
                                               "2 autres"));
    D_TEST_EXPECT( (d_chart_symbol(6u) == 6u)  &&
                   (d_chart_symbol(7u) == 7u)  &&
                   (d_chart_symbol(8u) == 7u)  &&
                   (d_chart_symbol(900u) == 7u) );
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_chart_asked
  - every thing that is drawn is of the row it is called by
  - what is at a place in the scene is what was put there
  - what is in no plot is nothing
*/
bool
d_tests_chart_chart_asked(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;
    uint32_t               which = 9u;
    uint32_t               row   = 9u;
    struct dj_chart_at     at;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    layer = d_internal_tests_chart_begin(&chart,
                                         &frame);
    D_TEST_EXPECT( (!d_chart_pick(&chart,
                                  1u,
                                  &which,
                                  &row))                &&
                   (d_chart_panel_count(&chart) == 0u)  &&
                   (d_chart_rows(&chart,
                                 0u) == NULL) );
    layer->mark.width = 1.0;
    layer             = d_chart_add(&chart,
                                    &frame,
                                    d_chart_dots());
    d_chart_step(layer,
                 d_chart_within("units",
                                100.0,
                                200.0));
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");
    d_chart_panels(&chart,
                   "year",
                   NULL);
    chart.options.first = 1000u;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT( (d_chart_pick(&chart,
                                 1007u,
                                 &which,
                                 &row))  &&
                   (which == 0u)         &&
                   (row == 7u) );
    D_TEST_EXPECT( (d_chart_pick(&chart,
                                 1009u,
                                 &which,
                                 &row))  &&
                   (which == 1u)         &&
                   (row == 1u) );
    D_TEST_EXPECT( (d_tests_chart_number(d_chart_rows(&chart,
                                                      1u),
                                         "units",
                                         1u) == 142.0)  &&
                   (!d_chart_pick(&chart,
                                  1011u,
                                  &which,
                                  &row))                &&
                   (!d_chart_pick(&chart,
                                  999u,
                                  &which,
                                  &row)) );

    for (uint32_t bar = 0u; bar < D_TESTS_CHART_SALES; ++bar)
    {
        const struct dj_scene2d_item* item = d_scene2d_find(&scene,
                                                            1000u + bar);
        struct dj_point2d             top;

        D_TEST_REQUIRE(item != NULL);
        top.x = item->x + (item->width / 2.0);
        top.y = item->y - 0.5 + 1e-6;
        D_TEST_REQUIRE(d_chart_find(&chart,
                                    top,
                                    &at));
        D_TEST_EXPECT( (at.panel == (bar / 4u))             &&
                       (at.x == d_tests_chart_number(&frame,
                                                     "region",
                                                     bar))  &&
                       (fabs(at.y - d_tests_chart_number(&frame,
                                                         "units",
                                                         bar)) < 1e-3) );
        D_TEST_EXPECT( (d_chart_place(&chart,
                                      at,
                                      &top)) &&
                       (fabs(top.x - (item->x + (item->width / 2.0))) < 1e-6) );
    }

    const struct dj_point2d out = { 1.0, 1.0 };

    D_TEST_EXPECT(!d_chart_find(&chart,
                                out,
                                &at));
    at.panel = 7u;

    struct dj_point2d none;

    D_TEST_EXPECT(!d_chart_place(&chart,
                                 at,
                                 &none));
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_chart_faults
  - it says which of its layers, and in words what was asked and what there is
  - nothing is drawn of it, and once it is mended it is
*/
bool
d_tests_chart_chart_faults(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart_frame  broken;
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    layer = d_internal_tests_chart_begin(&chart,
                                         &frame);
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_lines());
    D_TEST_EXPECT(d_internal_tests_chart_says(
        &chart,
        D_CHART_FAULT_CHANNEL,
        "lines are drawn by their x, and nothing says what that is"));
    D_TEST_EXPECT(chart.fault.layer == 1u);
    d_chart_bind(layer,
                 D_CHART_X,
                 "yaer");
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_COLUMN,
                      "there is no column 'yaer'; there is 'year'"));
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");
    D_TEST_EXPECT( (d_chart_draw(&chart,
                                 &scene)) &&
                   (chart.fault.code == D_CHART_FAULT_NONE) );
    d_chart_bind(layer,
                 D_CHART_WIDTH,
                 "region");
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_TYPE,
                      "'region' is of names, which have no width"));
    d_chart_bind(layer,
                 D_CHART_WIDTH,
                 NULL);
    d_chart_scale(&chart,
                  D_CHART_X)->measure = d_chart_log();
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_TYPE,
                      "what is on x is names, and 'log' is a measure of "
                      "numbers"));
    d_chart_scale(&chart,
                  D_CHART_X)->measure = d_chart_named();
    D_TEST_EXPECT(d_chart_draw(&chart,
                               &scene));
    layer = d_chart_add(&chart,
                        &frame,
                        d_chart_boxes());
    d_chart_bind(layer,
                 D_CHART_Y2,
                 "units");
    D_TEST_EXPECT(d_internal_tests_chart_says(
        &chart,
        D_CHART_FAULT_CHANNEL,
        "y2 is where a thing ends that begins at y, and nothing says where "
        "that is"));
    D_TEST_EXPECT(chart.fault.layer == 2u);
    d_chart_bind(layer,
                 D_CHART_Y2,
                 NULL);

    for (uint32_t at = 0u; at <= D_CHART_STEPS; ++at)
    {
        d_chart_step(layer,
                     d_chart_sorted("units",
                                    false));
    }

    D_TEST_EXPECT(d_internal_tests_chart_says(&chart,
                                              D_CHART_FAULT_ASK,
                                              "a layer has 8 steps at the "
                                              "most"));
    d_chart_release(&chart);
    layer = d_chart_add(&chart,
                        NULL,
                        d_chart_dots());
    D_TEST_EXPECT(d_internal_tests_chart_says(&chart,
                                              D_CHART_FAULT_ASK,
                                              "a layer has no table"));
    d_chart_release(&chart);
    d_chart_frame_init(&broken);
    (void)d_chart_frame_label(&broken,
                              "price",
                              "Price");
    layer = d_chart_add(&chart,
                        &broken,
                        d_chart_dots());
    D_TEST_EXPECT(d_internal_tests_chart_says(
                      &chart,
                      D_CHART_FAULT_COLUMN,
                      "there is no column 'price', nor any"));
    d_chart_fault_init(&broken.fault);
    D_TEST_EXPECT(d_chart_picture(&chart,
                                  &scene));
    d_chart_release(&chart);
    D_TEST_EXPECT( (d_chart_picture(&chart,
                                    &scene)) &&
                   (d_tests_chart_is_right(&scene)) );
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&broken);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_chart_own
  - a mark asks the pen where its rows are, and what the channel has
  - a space changes where everything is, and nothing else
  - the names of a scale are in it all the same
*/
bool
d_tests_chart_chart_own(void)
{
    struct dj_chart_frame  frame;  // begun before they are read
    struct dj_chart        chart;
    struct dj_scene2d      scene;
    struct dj_chart_layer* layer;
    struct dj_chart_mark   flags =
        d_chart_mark_of("flags",
                        d_internal_tests_chart_flags);

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);
    d_chart_init(&chart);
    flags.size  = 9.0;
    flags.needs = flags.needs | (1u << (uint32_t)D_CHART_OWN);
    layer       = d_chart_add(&chart,
                              &frame,
                              flags);
    d_chart_bind(layer,
                 D_CHART_X,
                 "region");
    d_chart_bind(layer,
                 D_CHART_Y,
                 "units");
    D_TEST_EXPECT(d_internal_tests_chart_says(
        &chart,
        D_CHART_FAULT_CHANNEL,
        "flags are drawn by their own, and nothing says what that is"));
    d_chart_bind(layer,
                 D_CHART_OWN,
                 "units");

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        if (each == 1u)
        {
            chart.options.space       = d_chart_space_of(
                                            "crossed",
                                            d_internal_tests_chart_crossed);
            chart.options.space.bends = false;
            chart.options.space.wide  = D_CHART_WAY_Y;
        }

        D_TEST_REQUIRE(d_chart_picture(&chart,
                                       &scene));
        D_TEST_EXPECT(d_tests_chart_is_right(&scene));

        const struct dj_rect2d plot = d_chart_plot(&chart,
                                                   0u);

        for (uint32_t row = 0u; row < D_TESTS_CHART_SALES; ++row)
        {
            const struct dj_scene2d_item* flag  = d_tests_chart_row(&scene,
                                                                    row);
            const double                  units = d_tests_chart_number(&frame,
                                                                       "units",
                                                                       row);
            const struct dj_chart_at      at =
                { 0u, d_tests_chart_number(&frame, "region", row), units };
            struct dj_point2d             place;

            D_TEST_REQUIRE( (flag != NULL) &&
                            (d_chart_place(&chart,
                                           at,
                                           &place)) );
            D_TEST_EXPECT( (fabs(flag->x - place.x) < 1e-6)                   &&
                           (fabs((flag->y + flag->height) - place.y) < 1e-6)  &&
                           (fabs(flag->height - (units / 10.0)) < 1e-9)       &&
                           (flag->width == 9.0) );
            D_TEST_EXPECT( (each == 0u)
                           ? (fabs(((flag->x - plot.x0) / (plot.x1 - plot.x0)) -
                                   ((at.x + 0.5) / 4.0)) < 1e-6)
                           : (fabs(((place.y - plot.y0) / (plot.y1 - plot.y0)) -
                                   ((at.x + 0.5) / 4.0)) < 1e-6) );
        }
    }

    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_chart_edges
  - each is drawn, and everything in it is somewhere
  - a table that is changed is found anew when the chart is drawn again
*/
bool
d_tests_chart_chart_edges(void)
{
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame some;
    struct dj_scene2d     scene;
    static const double   SIZES[4] = { 640.0, 60.0, 3.0, 0.0 };

    d_tests_chart_sales(&frame);
    d_scene2d_init(&scene);

    for (uint32_t each = 0u; each < 96u; ++each)
    {
        const uint32_t             mark     = each % 8u;
        const uint32_t             rows     = (each / 8u) % 3u;
        struct dj_chart            chart;
        struct dj_chart_layer*     layer;
        const struct dj_chart_mark marks[8] =
            { d_chart_dots(), d_chart_lines(), d_chart_areas(), d_chart_boxes(),
              d_chart_cells(), d_chart_rules(), d_chart_levels(),
              d_chart_words() };

        d_chart_frame_init(&some);
        D_TEST_REQUIRE(d_chart_frame_take(&some,
                                          &frame,
                                          NULL,
                                          (rows == 2u) ? 8u : rows));

        for (uint32_t row = 0u; ( (rows == 2u) &&
                                  (row < some.rows) ); ++row)
        {
            some.columns[2].numbers[row] = d_chart_missing();
        }

        d_chart_init(&chart);
        chart.options.width  = SIZES[each / 24u];
        chart.options.height = SIZES[each / 24u];
        d_chart_title(&chart,
                      "Sales",
                      "of nothing much");
        layer = d_chart_add(&chart,
                            &some,
                            marks[mark]);
        d_chart_bind(layer,
                     D_CHART_X,
                     "region");
        d_chart_bind(layer,
                     D_CHART_Y,
                     "units");
        d_chart_bind(layer,
                     D_CHART_COLOR,
                     "units");
        d_chart_bind(layer,
                     D_CHART_TEXT,
                     "units");
        D_TEST_EXPECT( (d_chart_picture(&chart,
                                        &scene)) &&
                       (d_tests_chart_is_right(&scene)) );
        d_chart_bind(layer,
                     D_CHART_Y,
                     NULL);
        layer->mark.needs = 0u;
        D_TEST_EXPECT( (d_chart_picture(&chart,
                                        &scene)) &&
                       (d_tests_chart_is_right(&scene)) );
        d_chart_release(&chart);
        d_chart_frame_release(&some);
    }

    struct dj_chart        chart;
    struct dj_chart_layer* bars = d_internal_tests_chart_begin(&chart,
                                                               &frame);

    bars->mark.round = 0.0;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));

    const double before = d_tests_chart_row(&scene,
                                            1u)->height;

    frame.columns[2].numbers[1] = 172.0;
    D_TEST_REQUIRE(d_chart_picture(&chart,
                                   &scene));
    D_TEST_EXPECT(d_tests_chart_row(&scene,
                                    1u)->height > (before * 1.4));
    d_chart_release(&chart);
    d_scene2d_release(&scene);
    d_chart_frame_release(&frame);

    return true;
}
