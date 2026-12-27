/*******************************************************************************
* djinterp [chart]                                           chart_tests_space.c
*
* The charts' suite, block "space": where parts of the way are in a picture
* (chart_space.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_space.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, sqrt
#include <stddef.h>  // NULL
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_space.h"  // d_chart_space_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_of
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_*
#include "../../../../../inc/djinterp/c/util/color/color_rgb.h"  // d_color_rgba_u8_from_rgb_hex


/**
 * @brief A space of a program's own: aslant, and bent up its way.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _x      how far x is.
 * @param[in] _y      how far y is.
 * @return where it is.
 */
static
struct dj_point2d
d_internal_tests_chart_slant(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    double                       _x,
    double                       _y
)
{
    struct dj_point2d at;

    (void)_space;
    at.x = _plot.x0 + ((_plot.x1 - _plot.x0) * ((_x * 0.7) + (_y * _y * 0.3)));
    at.y = _plot.y1 - ((_plot.y1 - _plot.y0) * _y);

    return at;
}

/*
d_tests_chart_space_places
  - a place is found again where it was put
  - the ends of the ways are where they are said to be
  - a round one is as large as there is room for, and none of it is outside
*/
bool
d_tests_chart_space_places(void)
{
    const struct dj_rect2d plot = d_rect2d_make(10.0,
                                                20.0,
                                                400.0,
                                                200.0);
    struct dj_chart_space  spaces[4];  // made before they are read

    spaces[0]       = d_chart_flat();
    spaces[1]       = d_chart_round(D_CHART_WAY_Y);
    spaces[1].inner = 0.4;
    spaces[2]       = d_chart_round(D_CHART_WAY_X);
    spaces[2].begin = 0.25;
    spaces[2].sweep = -0.5;
    spaces[3]       = d_chart_round(D_CHART_WAY_X);
    spaces[3].begin = 0.1;
    spaces[3].sweep = 0.1;

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        struct dj_rect2d box = d_rect2d_none();

        for (uint32_t at = 0u; at < 121u; ++at)
        {
            const double            x        =
                0.001 + ((double)(at % 11u) * 0.0998);
            const double            y        =
                0.001 + ((double)(at / 11u) * 0.0998);
            const struct dj_point2d place    = spaces[each].place(&spaces[each],
                                                                  plot,
                                                                  x,
                                                                  y);
            double                  found[2] = { -1.0, -1.0 };

            D_TEST_EXPECT(spaces[each].find(&spaces[each],
                                            plot,
                                            place,
                                            &found[0],
                                            &found[1]));
            D_TEST_EXPECT( (fabs(found[0] - x) < 1e-9) &&
                           (fabs(found[1] - y) < 1e-9) );
            box = d_rect2d_add(box,
                               place.x,
                               place.y);
        }

        D_TEST_EXPECT( (box.x0 >= (plot.x0 - 1e-9))  &&
                       (box.x1 <= (plot.x1 + 1e-9))  &&
                       (box.y0 >= (plot.y0 - 1e-9))  &&
                       (box.y1 <= (plot.y1 + 1e-9)) );
        // it goes to an edge one way or the other
        D_TEST_EXPECT( ((box.x1 - box.x0) > 390.0) ||
                       ((box.y1 - box.y0) > 190.0) );
    }

    const struct dj_point2d corner = spaces[0].place(&spaces[0],
                                                     plot,
                                                     0.0,
                                                     0.0);
    const struct dj_point2d top    = spaces[1].place(&spaces[1],
                                                     plot,
                                                     1.0,
                                                     0.0);
    const struct dj_point2d right  = spaces[1].place(&spaces[1],
                                                     plot,
                                                     1.0,
                                                     0.25);
    const struct dj_point2d inner  = spaces[1].place(&spaces[1],
                                                     plot,
                                                     0.0,
                                                     0.0);

    D_TEST_EXPECT( (corner.x == 10.0) &&
                   (corner.y == 220.0) );
    D_TEST_EXPECT( (fabs(top.x - 210.0) < 1e-9)    &&
                   (fabs(top.y - 20.0) < 1e-9)     &&
                   (fabs(right.x - 310.0) < 1e-9)  &&
                   (fabs(right.y - 120.0) < 1e-9)  &&
                   (fabs(inner.y - 80.0) < 1e-9) );
    D_TEST_EXPECT( (d_chart_space_along(&spaces[0],
                                        plot,
                                        D_CHART_WAY_Y) == 200.0) &&
                   (fabs(d_chart_space_along(&spaces[1],
                                             plot,
                                             D_CHART_WAY_X) - 60.0) < 1e-9) );

    return true;
}

/*
d_tests_chart_space_drawn
  - a box holds what is between its parts, and nothing else
  - a run bends as its space does, to a tenth of a pixel
  - the words about a plot are outside it, and the lines in it
  - a space needs no more than where a point is
*/
bool
d_tests_chart_space_drawn(void)
{
    static const double       PARTS[3] = { 0.0, 0.5, 1.0 };
    static const char* const  WORDS[3] = { "none", "half", "all" };
    const struct dj_palette2d palette  =
        d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(0xffffffu));
    const struct dj_look2d    look     = d_look2d_of(&palette);
    const struct dj_rect2d    whole    = d_rect2d_make(0.0,
                                                       0.0,
                                                       300.0,
                                                       240.0);
    const struct dj_rect2d    parts    = { 0.2, 0.3, 0.6, 0.9 };
    struct dj_chart_axis      axes[2];  // filled before they are read
    struct dj_chart_space     spaces[3];

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        axes[way].parts  = PARTS;
        axes[way].words  = WORDS;
        axes[way].count  = 3u;
        axes[way].ground = 0.0;
        axes[way].across = 0.0;
        axes[way].label  = "";
        axes[way].banded = false;
        axes[way].turned = false;
        axes[way].ruled  = true;
        axes[way].shown  = true;
        axes[way].ref    = way + 1u;
    }

    spaces[0] = d_chart_flat();
    spaces[1] = d_chart_round(D_CHART_WAY_X);
    spaces[2] = d_chart_space_of("slant",
                                 d_internal_tests_chart_slant);

    for (uint32_t each = 0u; each < 3u; ++each)
    {
        const struct dj_rect2d  plot   = d_chart_space_lay(&spaces[each],
                                                           axes,
                                                           &look,
                                                           whole);
        const struct dj_point2d run[2] = { { 0.1, 0.5 }, { 0.9, 0.5 } };
        struct dj_scene2d       scene;  // begun before they are read
        struct dj_path2d        path;

        D_TEST_EXPECT( (plot.x0 > whole.x0)           &&
                       (plot.y1 < whole.y1)           &&
                       (plot.x1 > (plot.x0 + 150.0))  &&
                       (plot.y1 > (plot.y0 + 150.0)) );
        d_path2d_init(&path);
        d_chart_space_box(&spaces[each],
                          plot,
                          parts,
                          0.0,
                          &path);

        for (uint32_t at = 0u; at < 400u; ++at)
        {
            const double            x     = (double)(at % 20u) / 19.0;
            const double            y     = (double)(at / 20u) / 19.0;
            const struct dj_point2d place = spaces[each].place(&spaces[each],
                                                               plot,
                                                               x,
                                                               y);
            const bool              in    = ( (x > 0.2)  &&
                                              (x < 0.6)  &&
                                              (y > 0.3)  &&
                                              (y < 0.9) );

            D_TEST_EXPECT(d_path2d_contains(&path,
                                            place.x,
                                            place.y,
                                            D_PATH2D_NONZERO,
                                            0.01) == in);
        }

        const struct dj_point2d first = spaces[each].place(&spaces[each],
                                                           plot,
                                                           run[0].x,
                                                           run[0].y);

        d_path2d_clear(&path);
        d_path2d_move_to(&path,
                         first.x,
                         first.y);
        d_chart_space_run(&spaces[each],
                          plot,
                          run,
                          2u,
                          &path);

        for (double x = 0.1; x < 0.9; x += 0.01)
        {
            const struct dj_point2d place = spaces[each].place(&spaces[each],
                                                               plot,
                                                               x,
                                                               0.5);

            D_TEST_EXPECT(d_path2d_distance(&path,
                                            place.x,
                                            place.y,
                                            0.01) < 0.11);
        }

        d_path2d_release(&path);
        d_scene2d_init(&scene);
        d_chart_space_behind(&spaces[each],
                             axes,
                             &look,
                             whole,
                             plot,
                             &scene);
        d_chart_space_before(&spaces[each],
                             axes,
                             &look,
                             whole,
                             plot,
                             &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));

        const struct dj_rect2d all   = d_scene2d_bounds(&scene);
        uint32_t               words = 0u;

        D_TEST_EXPECT(d_tests_chart_is_right(&scene));
        // a figure is not as high as the line it is in
        D_TEST_EXPECT( (all.x0 >= (whole.x0 - 1.0))  &&
                       (all.x1 <= (whole.x1 + 1.0))  &&
                       (all.y0 >= (whole.y0 - 2.0))  &&
                       (all.y1 <= (whole.y1 + 1.0)) );

        for (uint32_t at = 0u; at < scene.item_count; ++at)
        {
            words += (scene.items[at].shape == D_SCENE2D_SHAPE_TEXT) ? 1u : 0u;
        }

        // the end of a way that goes round is where it begins
        D_TEST_EXPECT(words == ((each == 1u) ? 5u : 6u));
        d_scene2d_release(&scene);
    }

    return true;
}
