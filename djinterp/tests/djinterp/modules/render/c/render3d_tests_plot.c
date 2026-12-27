/*******************************************************************************
* djinterp [render]                                        render3d_tests_plot.c
*
* The 3D suite, block "plot": a space of numbers with its title, its axes and
* its words (plot3d.h), dots in it (dots3d.h), and what is before what.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests_plot.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./render3d_tests.h"  // corresponding header

// std
#include <math.h>     // fabs, HUGE_VAL, NAN
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// tested
#include "../../../../../inc/djinterp/modules/render/c/axes3d.h"  // d_axis3d_*
#include "../../../../../inc/djinterp/modules/render/c/captions2d.h"  // dj_key2d
#include "../../../../../inc/djinterp/modules/render/c/dots3d.h"  // d_dots3d_*
#include "../../../../../inc/djinterp/modules/render/c/heights3d.h"  // d_heights3d_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // dj_look2d
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_of_paper
#include "../../../../../inc/djinterp/modules/render/c/plot3d.h"  // d_plot3d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*
#include "../../../../../inc/djinterp/modules/render/c/stage3d.h"  // d_stage3d_*
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw.h"  // d_scene2d_draw
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // dj_surface2d


// ROWS, COLUMNS
//   constants: how large the land below is.
#define ROWS    4u
#define COLUMNS 5u

/**
 * @brief A look on white paper, its marks and its words with roles.
 *
 * @return it.
 */
static
struct dj_look2d
d_internal_tests_render3d_look()
{
    const struct dj_color_rgba_u8 white   =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);
    const struct dj_palette2d     palette = d_palette2d_of_paper(white);
    struct dj_look2d              look    = d_look2d_of(&palette);

    look.roles.tick  = 7u;
    look.roles.label = 8u;

    return look;
}

/**
 * @brief A land that goes up along both its sides, with one number missing.
 *
 * @param[out] _numbers  its numbers, which outlive it.
 * @return it.
 */
static
struct dj_heights3d
d_internal_tests_render3d_land(
    double _numbers[ROWS * COLUMNS]
)
{
    for (uint32_t at = 0u; at < (ROWS * COLUMNS); ++at)
    {
        _numbers[at] = (double)(at % COLUMNS) + (3.0 * (double)(at / COLUMNS));
    }

    _numbers[7] = NAN;

    return d_heights3d_of(_numbers,
                          COLUMNS,
                          ROWS);
}

/*
d_tests_render3d_plot_axis
  - it begins and ends at round numbers, or at the least and the most where it
    is held
  - whole numbers have no fraction between them
*/
bool
d_tests_render3d_plot_axis(void)
{
    const struct dj_axis3d round = d_axis3d_over(12.0,
                                                 88.0,
                                                 5u,
                                                 false,
                                                 false);
    const struct dj_axis3d held  = d_axis3d_over(12.0,
                                                 88.0,
                                                 5u,
                                                 false,
                                                 true);
    const struct dj_axis3d whole = d_axis3d_over(1.0,
                                                 3.0,
                                                 9u,
                                                 true,
                                                 false);

    D_TEST_EXPECT( (round.scale.from == 0.0)  &&
                   (round.scale.to == 100.0)  &&
                   (round.count == 0u) );
    D_TEST_EXPECT( (held.scale.from == 12.0) &&
                   (held.scale.to == 88.0) );
    D_TEST_EXPECT( (whole.scale.step >= 1.0)  &&
                   (whole.scale.from <= 1.0)  &&
                   (whole.scale.to >= 3.0) );
    D_TEST_EXPECT( (d_axis3d_place(&held,
                                   0u) > 0.0) &&
                   (d_axis3d_place(&round,
                                   0u) == 0.0) );

    return true;
}

/*
d_tests_render3d_plot_order
  - each is as far from the eye as the one before it, or nearer
  - a place with no number is left out, and every other is there once
  - from the other side the row is the other way round
*/
bool
d_tests_render3d_plot_order(void)
{
    double                    numbers[ROWS * COLUMNS];
    uint32_t                  order[ROWS * COLUMNS] = { 0u };
    uint32_t                  seen                  = 0u;
    uint32_t                  count                 = 0u;
    uint32_t                  row[3]                = { 9u, 9u, 9u };
    const struct dj_vec3d     points[3] =
        { { 0.0, 0.0, -0.8 }, { 0.0, 0.0, 0.0 }, { 0.0, 0.0, 0.8 } };
    const struct dj_heights3d land                  =
        d_internal_tests_render3d_land(numbers);
    struct dj_stage3d_eye     eye                   = d_stage3d_eye_plain();
    struct dj_stage3d*        stage                 = d_stage3d_new(NULL);
    const struct dj_look2d    look                  =
        d_internal_tests_render3d_look();

    D_TEST_REQUIRE(stage != NULL);
    D_TEST_REQUIRE(d_heights3d_stand(&land,
                                     &look.palette,
                                     true,
                                     stage));
    D_TEST_EXPECT(stage->count == 2u);

    for (uint32_t side = 0u; side < 2u; ++side)
    {
        double before = HUGE_VAL;
        bool   sorted = true;

        eye.turn = (side == 0u) ? 0.0 : 180.0;
        d_stage3d_look(stage,
                       land.low,
                       land.high,
                       &eye,
                       400.0,
                       300.0,
                       look.palette.paper,
                       look.palette.ink);
        D_TEST_REQUIRE(d_stage3d_order(stage,
                                       points,
                                       3u,
                                       row));
        D_TEST_EXPECT( (row[1] == 1u)                        &&
                       (row[0] == ((side == 0u) ? 0u : 2u))  &&
                       (row[2] == ((side == 0u) ? 2u : 0u)) );
        D_TEST_REQUIRE(d_heights3d_order(&land,
                                         stage,
                                         order,
                                         &count));
        D_TEST_EXPECT(count == ((ROWS * COLUMNS) - 1u));
        seen = 0u;

        for (uint32_t at = 0u; at < count; ++at)
        {
            const struct dj_vec3d there = d_heights3d_place(&land,
                                                            order[at] % COLUMNS,
                                                            order[at] / COLUMNS,
                                                            numbers[order[at]]);
            const double          depth = d_stage3d_depth(stage,
                                                          there);

            sorted = ( (sorted) &&
                       (depth <= before) );
            before = depth;
            seen  |= 1u << order[at];
        }

        D_TEST_EXPECT( (sorted) &&
                       (seen ==
                        (((1u << (ROWS * COLUMNS)) - 1u) & ~(1u << 7))) );
    }

    d_stage3d_free(stage);

    return true;
}

/*
d_tests_render3d_plot_about
  - what is over the space takes its room from it, and all of it is in the room
    there is
  - a point of the space is where its picture has it
  - a word is written where there is room for it, and not over another
  - a pointer finds a mesh by its outline
*/
bool
d_tests_render3d_plot_about(void)
{
    static const char* const  NAMES[COLUMNS] =
        { "Mon", "Tue", "Wed", "Thu", "Fri" };
    double                    numbers[ROWS * COLUMNS];
    const struct dj_heights3d land           =
        d_internal_tests_render3d_land(numbers);
    const struct dj_look2d    look           = d_internal_tests_render3d_look();
    struct dj_stage3d*        stage          = d_stage3d_new(NULL);
    struct dj_key2d           keys[2];
    struct dj_plot3d          plot;  // filled before they are read
    struct dj_scene2d         scene;
    struct dj_rect2d          box;
    struct dj_surface2d       surface;
    uint32_t                  written        = 0u;

    D_TEST_REQUIRE(stage != NULL);
    keys[0].label = "Dry";
    keys[0].paint = d_look2d_series(&look,
                                    0u);
    keys[0].mark  = D_KEY2D_BOX;
    keys[1]       = keys[0];
    keys[1].label = "Wet";
    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       640.0,
                       440.0);
    d_plot3d_init(&plot,
                  &look,
                  d_rect2d_make(20.0,
                                20.0,
                                600.0,
                                400.0));
    D_TEST_EXPECT( (plot.axes[1].scale.from == 0.0)  &&
                   (plot.axes[1].scale.to == 1.0)    &&
                   (plot.high.x == 1.0) );
    plot.title   = "Rain";
    plot.axes[0] = d_axis3d_names(NAMES,
                                  COLUMNS);
    plot.axes[1] = d_axis3d_numbers(land.scale);
    plot.low     = land.low;
    plot.high    = land.high;
    d_plot3d_head(&plot,
                  keys,
                  2u,
                  &scene);
    D_TEST_EXPECT( (plot.room.y0 > 40.0)    &&
                   (plot.room.y1 == 420.0)  &&
                   (plot.room.x0 == 20.0) );
    D_TEST_REQUIRE(d_heights3d_stand(&land,
                                     &look.palette,
                                     false,
                                     stage));
    D_TEST_EXPECT(stage->count == 1u);
    d_plot3d_look(&plot,
                  stage);
    d_plot3d_frame(&plot,
                   stage,
                   &scene);
    D_TEST_EXPECT( (!plot.words.lost) &&
                   (plot.words.count >= 9u) );

    const struct dj_vec3d   peak   = d_heights3d_place(&land,
                                                       COLUMNS - 1u,
                                                       ROWS - 1u,
                                                       13.0);
    const struct dj_point2d there  = d_plot3d_place(&plot,
                                                    stage,
                                                    peak);
    const struct dj_point2d drawn  = d_stage3d_place(stage,
                                                     peak);
    const struct dj_point2d middle = d_plot3d_place(&plot,
                                                    stage,
                                                    d_heights3d_place(&land,
                                                                      2u,
                                                                      2u,
                                                                      8.0));

    D_TEST_EXPECT( (there.x == (drawn.x + 20.0)) &&
                   (there.y == (drawn.y + plot.room.y0)) );
    D_TEST_REQUIRE(d_plot3d_outline(&plot,
                                    stage,
                                    &stage->parts[0].mesh,
                                    &box,
                                    &scene) != NULL);
    D_TEST_EXPECT( (there.x >= (box.x0 - 1.0))  &&
                   (there.x <= (box.x1 + 1.0))  &&
                   (there.y >= (box.y0 - 1.0))  &&
                   (there.y <= (box.y1 + 1.0)) );
    D_TEST_REQUIRE(d_plot3d_show(&plot,
                                 stage,
                                 &scene) != NULL);

    for (uint32_t at = 0u; at < COLUMNS; ++at)
    {
        const struct dj_vec3d of = d_heights3d_place(&land,
                                                     at,
                                                     0u,
                                                     numbers[at]);

        written += (d_plot3d_word(&plot,
                                  d_plot3d_place(&plot,
                                                 stage,
                                                 of),
                                  NAMES[at],
                                  &scene)) ? 1u : 0u;
    }

    // the same word at the same place has no room any more
    D_TEST_EXPECT( (written > 0u) &&
                   (d_scene2d_count(&scene,
                                    8u) >= written) );
    D_TEST_EXPECT(!d_plot3d_word(
        &plot,
        there,
        "a name that is much longer than all the room there is over any space "
        "of numbers there is",
        &scene));
    D_TEST_EXPECT(d_scene2d_finish(&scene));

    const struct dj_rect2d all = d_scene2d_bounds(&scene);

    D_TEST_EXPECT( (all.x0 >= 0.0)    &&
                   (all.y0 >= 0.0)    &&
                   (all.x1 <= 640.0)  &&
                   (all.y1 <= 440.0) );
    d_stage3d_free(stage);

    // the picture has what it is of, though the stage was let go of
    D_TEST_REQUIRE(d_surface2d_init(&surface,
                                    640u,
                                    440u));
    d_surface2d_clear(&surface,
                      look.palette.paper);
    D_TEST_REQUIRE(d_scene2d_draw(&scene,
                                  NULL,
                                  NULL,
                                  &surface));

    const struct dj_color_rgba_u8 within = d_surface2d_pixel(&surface,
                                                             (size_t)middle.x,
                                                             (size_t)middle.y);

    D_TEST_EXPECT( (within.r != 255u)  ||
                   (within.g != 255u)  ||
                   (within.b != 255u) );
    d_surface2d_release(&surface);
    d_plot3d_release(&plot);
    d_plot3d_release(&plot);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_render3d_plot_dots
  - a dot is where the axes of the plot say
  - one with eight times as much is twice as wide, for it is as much of a ball
  - each has a stem to the floor where that is asked for
  - a pointer finds a dot by no less than a finger, and by all that is seen of a
    large one
*/
bool
d_tests_render3d_plot_dots(void)
{
    const struct dj_look2d look     = d_internal_tests_render3d_look();
    struct dj_stage3d*     stage    = d_stage3d_new(NULL);
    struct dj_dots3d_dot   dots[4];
    uint32_t               order[4] = { 0u };
    struct dj_plot3d       plot;  // filled before it is read
    struct dj_vec3d        least    = d_vec3d_make(HUGE_VAL,
                                                   HUGE_VAL,
                                                   HUGE_VAL);
    struct dj_vec3d        most     = d_vec3d_make(-HUGE_VAL,
                                                   -HUGE_VAL,
                                                   -HUGE_VAL);

    D_TEST_REQUIRE(stage != NULL);
    d_plot3d_init(&plot,
                  &look,
                  d_rect2d_make(0.0,
                                0.0,
                                500.0,
                                400.0));
    plot.axes[0]   = d_axis3d_over(0.0,
                                   10.0,
                                   5u,
                                   false,
                                   true);
    plot.axes[1]   = d_axis3d_over(0.0,
                                   100.0,
                                   5u,
                                   false,
                                   true);
    plot.axes[2]   = d_axis3d_over(-1.0,
                                   1.0,
                                   5u,
                                   false,
                                   true);
    dots[0]        = d_dots3d_dot_of(d_vec3d_make(0.0,
                                                  0.0,
                                                  -1.0),
                                     0u);
    dots[1]        = d_dots3d_dot_of(d_vec3d_make(5.0,
                                                  50.0,
                                                  0.0),
                                     1u);
    dots[2]        = d_dots3d_dot_of(d_vec3d_make(10.0,
                                                  100.0,
                                                  1.0),
                                     0u);
    dots[3]        = d_dots3d_dot_of(d_vec3d_make(2.5,
                                                  25.0,
                                                  1.0),
                                     1u);
    dots[0].much   = 1.0;
    dots[1].much   = 8.0;
    dots[2].much   = NAN;
    dots[2].picked = true;
    d_dots3d_lay(&plot,
                 dots,
                 4u,
                 false);
    D_TEST_EXPECT( (dots[0].at.x == plot.low.x)  &&
                   (dots[0].at.y == plot.low.y)  &&
                   (dots[0].at.z == plot.low.z) );
    D_TEST_EXPECT( (dots[2].at.x == plot.high.x)  &&
                   (dots[2].at.y == plot.high.y)  &&
                   (dots[2].at.z == plot.high.z) );
    D_TEST_EXPECT( (fabs(dots[1].at.x) < 1e-12) &&
                   (fabs(dots[1].at.y - (plot.high.y / 2.0)) < 1e-12) );
    D_TEST_EXPECT( (dots[0].radius == dots[1].radius) &&
                   (dots[0].radius == dots[2].radius) );
    d_dots3d_lay(&plot,
                 dots,
                 4u,
                 true);
    D_TEST_EXPECT( (d_tests_render3d_near(dots[1].radius,
                                          2.0 * dots[0].radius,
                                          1e-9)) &&
                   (dots[2].radius > 0.0) );
    D_TEST_REQUIRE(d_dots3d_stand(&plot,
                                  dots,
                                  4u,
                                  true,
                                  stage));
    D_TEST_EXPECT(stage->count == 8u);
    D_TEST_EXPECT( (stage->parts[4].picked)   &&
                   (!stage->parts[5].picked)  &&
                   (!stage->parts[0].picked) );

    // a ball and a stem, which ends on the floor
    d_mesh3d_bounds(&stage->parts[3].mesh,
                    &least,
                    &most);
    D_TEST_EXPECT(fabs(least.y - plot.low.y) < 0.01);
    d_plot3d_look(&plot,
                  stage);
    D_TEST_REQUIRE(d_dots3d_order(dots,
                                  4u,
                                  stage,
                                  order));

    for (uint32_t at = 1u; at < 4u; ++at)
    {
        const double farther = d_stage3d_depth(stage,
                                               dots[order[at - 1u]].at);
        const double nearer  = d_stage3d_depth(stage,
                                               dots[order[at]].at);

        D_TEST_EXPECT(nearer <= farther);
    }

    const double small = d_dots3d_reach(&plot,
                                        stage,
                                        &dots[3]);
    const double large = d_dots3d_reach(&plot,
                                        stage,
                                        &dots[1]);

    D_TEST_EXPECT( (small >= 4.0) &&
                   (large > small) );
    D_TEST_REQUIRE(d_dots3d_stand(&plot,
                                  dots,
                                  4u,
                                  false,
                                  stage));
    D_TEST_EXPECT(stage->count == 12u);
    D_TEST_REQUIRE( (d_dots3d_stand(&plot,
                                    NULL,
                                    0u,
                                    true,
                                    stage)) &&
                    (d_dots3d_order(NULL,
                                    0u,
                                    stage,
                                    order)) );
    d_dots3d_lay(&plot,
                 NULL,
                 0u,
                 true);
    d_plot3d_release(&plot);
    d_stage3d_free(stage);

    return true;
}
