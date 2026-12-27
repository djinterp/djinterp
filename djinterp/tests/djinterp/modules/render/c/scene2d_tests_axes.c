/*******************************************************************************
* djinterp [render]                                         scene2d_tests_axes.c
*
* The scenes' suite, block "axes": looks, titles, keys, names, and two axes
* about a plot.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_axes.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <math.h>     // HUGE_VAL, fabs, fmax
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
#include <string.h>   // strcmp
// tested
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // dj_axes2d
#include "../../../../../inc/djinterp/modules/render/c/captions2d.h"  // d_captions2d_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // dj_look2d
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // dj_path2d_symbol
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// ROLE_TITLE, ROLE_ABOUT, ROLE_KEY, ROLE_GRID, ROLE_AXIS, ROLE_TICK, ROLE_RULE,
// ROLE_LABEL
//   constants: what the parts of the pictures here are called.
#define ROLE_TITLE 1u
#define ROLE_ABOUT 2u
#define ROLE_KEY   3u
#define ROLE_GRID  4u
#define ROLE_AXIS  5u
#define ROLE_TICK  6u
#define ROLE_RULE  7u
#define ROLE_LABEL 8u

/**
 * @brief A look on white, its parts each with a role of its own.
 *
 * @return it.
 */
static
struct dj_look2d
d_internal_tests_scene2d_look()
{
    const struct dj_palette2d palette =
        d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(0xFFFFFFu));
    struct dj_look2d          look    = d_look2d_of(&palette);

    look.roles.title = ROLE_TITLE;
    look.roles.about = ROLE_ABOUT;
    look.roles.key   = ROLE_KEY;
    look.roles.grid  = ROLE_GRID;
    look.roles.axis  = ROLE_AXIS;
    look.roles.tick  = ROLE_TICK;
    look.roles.rule  = ROLE_RULE;
    look.roles.label = ROLE_LABEL;

    return look;
}

/**
 * @brief Whether a scene has a text with a role.
 *
 * @param[in] _scene  the scene.
 * @param[in] _role   the role.
 * @param[in] _text   the text.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_has(
    const struct dj_scene2d* _scene,
    uint32_t                 _role,
    const char*              _text
)
{
    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        const struct dj_scene2d_item* const item = &_scene->items[at];

        if ( (item->shape == D_SCENE2D_SHAPE_TEXT)  &&
             (item->role == _role)                  &&
             (strcmp(d_scene2d_text_of(_scene,
                                       item),
                     _text) == 0) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether no two texts of a scene with a role lie over each other, and
 *        all are in what it shows.
 *
 * @param[in] _scene  the scene, finished.
 * @param[in] _role   the role.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_clear(
    const struct dj_scene2d* _scene,
    uint32_t                 _role
)
{
    bool clear = true;

    for (uint32_t at = 0u; at < _scene->item_count; ++at)
    {
        const struct dj_scene2d_item* const item = &_scene->items[at];
        const struct dj_rect2d              box  = _scene->boxes[at];

        if ( (item->shape != D_SCENE2D_SHAPE_TEXT) ||
             (item->role != _role) )
        {
            continue;
        }

        clear = ( (clear)                            &&
                  (box.x0 >= -0.5)                   &&
                  (box.y0 >= -0.5)                   &&
                  (box.x1 <= (_scene->width + 0.5))  &&
                  (box.y1 <= (_scene->height + 0.5)) );

        for (uint32_t other = 0u; other < at; ++other)
        {
            if ( (_scene->items[other].shape == D_SCENE2D_SHAPE_TEXT) &&
                 (_scene->items[other].role == _role) )
            {
                clear = ( (clear) &&
                          (!d_rect2d_overlap(box,
                                             _scene->boxes[other])) );
            }
        }
    }

    return clear;
}

/*
d_tests_scene2d_axes_open
  - a look is its palette in paints, whose parts a program calls what it likes
  - a picture that is begun is called its title, in the look's letters, on its
    paper
*/
bool
d_tests_scene2d_axes_open(void)
{
    struct dj_scene2d      scene;  // filled before it is read
    const struct dj_look2d look = d_internal_tests_scene2d_look();

    d_scene2d_init(&scene);
    d_look2d_open(&look,
                  "Sales",
                  &scene);
    D_TEST_EXPECT(strcmp(d_scene2d_title(&scene),
                         "Sales") == 0);
    D_TEST_EXPECT(strcmp(d_scene2d_font(&scene),
                         look.font) == 0);
    D_TEST_EXPECT(d_color_rgba_u8_equal(scene.background.color,
                                        look.palette.paper));
    D_TEST_EXPECT( (look.ink.kind == D_SCENE2D_PAINT_SOLID) &&
                   (d_color_rgba_u8_equal(look.ink.color,
                                          look.palette.ink)) );
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_look2d_on(look.palette.ink).color,
                                        d_palette2d_ink_on(look.palette.ink)));
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_axes_captions
  - what is measured without a scene is what is drawn with one
  - a title wider than its room is cut, and there is no room taken for one that
    is not there
  - keys go on in the next row where the first is full, each beside what the
    picture draws of it
  - a name is written once where there is room, and not where something is
*/
bool
d_tests_scene2d_axes_captions(void)
{
    static const char* const NAMES[5] =
        { "North", "South", "East", "West", "The middle of it all" };
    struct dj_scene2d        scene;  // filled before they are read
    struct dj_key2d          keys[5];
    struct dj_color_rgba_u8  colors[D_CAPTIONS2D_RANGE];
    struct dj_labels2d       labels;
    const struct dj_look2d   look     = d_internal_tests_scene2d_look();

    for (uint32_t at = 0u; at < 5u; ++at)
    {
        keys[at].label = NAMES[at];
        keys[at].paint = d_scene2d_paint_solid(look.palette.series[at],
                                               0u);
        keys[at].mark  = (enum dj_key2d_mark)(at % 3u);
    }

    // a symbol, whose place is as wide as a dot's
    keys[4].mark = (enum dj_key2d_mark)((uint32_t)D_KEY2D_SYMBOL + 3u);

    for (uint32_t at = 0u; at < D_CAPTIONS2D_RANGE; ++at)
    {
        colors[at] = d_palette2d_ramp(
                         &look.palette,
                         (double)at / (double)(D_CAPTIONS2D_RANGE - 1u));
    }

    d_scene2d_init(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       220.0,
                       200.0);

    const double head = d_captions2d_title(NULL,
                                           &look,
                                           0.0,
                                           0.0,
                                           200.0,
                                           "Sales",
                                           "by month");

    D_TEST_EXPECT( (head > (look.title + look.text)) &&
                   (head < 60.0) );
    D_TEST_EXPECT(d_captions2d_title(&scene,
                                     &look,
                                     0.0,
                                     0.0,
                                     200.0,
                                     "Sales",
                                     "by month") == head);
    D_TEST_EXPECT( (d_captions2d_title(NULL,
                                       &look,
                                       0.0,
                                       0.0,
                                       200.0,
                                       "",
                                       "") == 0.0) &&
                   (d_captions2d_title(NULL,
                                       &look,
                                       0.0,
                                       0.0,
                                       200.0,
                                       "Sales",
                                       "") < head) );

    const double rows = d_captions2d_keys(NULL,
                                          &look,
                                          0.0,
                                          head,
                                          220.0,
                                          keys,
                                          5u);
    const double row  = d_captions2d_keys(NULL,
                                          &look,
                                          0.0,
                                          head,
                                          2000.0,
                                          keys,
                                          5u);

    D_TEST_EXPECT( (rows > row) &&
                   (d_captions2d_keys(NULL,
                                      &look,
                                      0.0,
                                      head,
                                      220.0,
                                      keys,
                                      0u) == 0.0) );
    D_TEST_EXPECT(d_captions2d_keys(&scene,
                                    &look,
                                    0.0,
                                    head,
                                    220.0,
                                    keys,
                                    5u) == rows);
    D_TEST_EXPECT(d_captions2d_range(&scene,
                                     &look,
                                     0.0,
                                     head + rows,
                                     colors,
                                     "0",
                                     "21K") == d_captions2d_range(NULL,
                                                                  &look,
                                                                  0.0,
                                                                  head + rows,
                                                                  colors,
                                                                  "0",
                                                                  "21K"));
    d_labels2d_init(&labels,
                    d_scene2d_view(&scene));

    static const struct dj_point2d PLACE = { 110.0, 190.0 };

    D_TEST_EXPECT(d_captions2d_name(&scene,
                                    &look,
                                    &labels,
                                    PLACE,
                                    "here"));
    D_TEST_EXPECT(!d_captions2d_name(&scene,
                                     &look,
                                     &labels,
                                     PLACE,
                                     "there"));
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_EXPECT( (d_internal_tests_scene2d_has(&scene,
                                                 ROLE_TITLE,
                                                 "Sales")) &&
                   (d_internal_tests_scene2d_has(&scene,
                                                 ROLE_ABOUT,
                                                 "by month")) );
    D_TEST_EXPECT(d_internal_tests_scene2d_has(&scene,
                                               ROLE_LABEL,
                                               "here"));
    D_TEST_EXPECT(d_internal_tests_scene2d_clear(&scene,
                                                 ROLE_KEY));
    d_labels2d_release(&labels);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_labels_beside
  - words are to the right of what they are of, and to its left where the room
    ends
  - they are where no line runs, if there is such a place
  - where there is no room there are none, and nothing is taken
*/
bool
d_tests_scene2d_labels_beside(void)
{
    const struct dj_point2d size    = { 30.0, 10.0 };
    const struct dj_point2d line[2] = { { 0.0, 50.0 }, { 100.0, 50.0 } };
    const struct dj_rect2d  middle  = d_rect2d_make(47.0,
                                                    47.0,
                                                    6.0,
                                                    6.0);
    struct dj_labels2d      labels;  // filled before they are read
    struct dj_rect2d        box;

    d_labels2d_init(&labels,
                    d_rect2d_make(0.0,
                                  0.0,
                                  100.0,
                                  100.0));
    D_TEST_REQUIRE(d_labels2d_beside(&labels,
                                     middle,
                                     size,
                                     4.0,
                                     NULL,
                                     0u,
                                     &box));
    D_TEST_EXPECT( (box.x0 >= 57.0)             &&
                   ((box.x1 - box.x0) == 30.0)  &&
                   (box.y0 < 50.0)              &&
                   (box.y1 > 50.0)              &&
                   (labels.count == 1u) );
    d_labels2d_clear(&labels);
    D_TEST_REQUIRE(d_labels2d_beside(&labels,
                                     d_rect2d_make(90.0,
                                                   47.0,
                                                   6.0,
                                                   6.0),
                                     size,
                                     4.0,
                                     NULL,
                                     0u,
                                     &box));
    D_TEST_EXPECT( (box.x1 <= 86.0) &&
                   (box.x0 >= 0.0) );
    d_labels2d_clear(&labels);
    D_TEST_REQUIRE(d_labels2d_beside(&labels,
                                     middle,
                                     size,
                                     4.0,
                                     line,
                                     1u,
                                     &box));
    D_TEST_EXPECT( (box.y1 <= 50.0) ||
                   (box.y0 >= 50.0) );
    d_labels2d_clear(&labels);
    D_TEST_REQUIRE(d_labels2d_take(&labels,
                                   d_rect2d_make(0.0,
                                                 0.0,
                                                 100.0,
                                                 100.0)));
    D_TEST_EXPECT( (!d_labels2d_beside(&labels,
                                       middle,
                                       size,
                                       4.0,
                                       NULL,
                                       0u,
                                       &box)) &&
                   (labels.count == 1u) );
    d_labels2d_release(&labels);

    return true;
}

/*
d_tests_scene2d_axes_lay
  - a plot is what its words leave of the room, and its scales begin and end in
    it
  - a number is where its scale has it, in the fewest letters that say it
  - names that are too long for their room are slanted, in two lines or left
    out, and lie over none
  - what is written at the ends is in the picture
*/
bool
d_tests_scene2d_axes_lay(void)
{
    static const char* const MONTHS[12] =
        { "January", "February", "March", "April", "May", "June", "July",
          "August", "September", "October", "November", "December" };
    const struct dj_look2d   look       = d_internal_tests_scene2d_look();

    for (double width = 160.0; width < 900.0; width += 61.0)
    {
        struct dj_scene2d scene;  // filled before they are read
        struct dj_axes2d  axes;

        d_scene2d_init(&scene);
        d_scene2d_set_view(&scene,
                           0.0,
                           0.0,
                           width,
                           300.0);
        d_axes2d_init(&axes,
                      &look,
                      d_rect2d_make(0.0,
                                    0.0,
                                    width,
                                    300.0));
        d_axis2d_names(&axes.x,
                       MONTHS,
                       12u,
                       true,
                       &axes);
        d_axis2d_numbers(&axes.y,
                         d_scale2d_linear(0.0,
                                          21000.0,
                                          6u,
                                          true),
                         &axes);
        axes.y.label = "Dollars";
        axes.y.ruled = true;
        d_axes2d_lay(&axes,
                     40.0,
                     10.0);
        D_TEST_EXPECT( (axes.plot.x0 > 0.0)              &&
                       (axes.plot.y0 >= 40.0)            &&
                       (axes.plot.x1 <= (width - 10.0))  &&
                       (axes.plot.y1 < 300.0) );
        D_TEST_EXPECT( (axes.y.scale.start == axes.plot.y1)  &&
                       (axes.x.scale.start == axes.plot.x0)  &&
                       (axes.x.scale.end == axes.plot.x1) );
        D_TEST_EXPECT(fabs(d_scale2d_place(&axes.y.scale,
                                           0.0) - axes.plot.y1) < 1e-9);
        d_axes2d_draw_behind(&axes,
                             &scene);
        d_axes2d_draw_before(&axes,
                             &scene);
        d_axes2d_draw_rule(&axes,
                           true,
                           16000.0,
                           "Target",
                           6u,
                           9u,
                           &scene);
        D_TEST_EXPECT(d_scene2d_finish(&scene));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      ROLE_GRID) >= 4u);
        D_TEST_EXPECT( (d_internal_tests_scene2d_has(&scene,
                                                     ROLE_TICK,
                                                     "20K")) &&
                       (d_internal_tests_scene2d_has(&scene,
                                                     ROLE_LABEL,
                                                     "Target")) );
        D_TEST_EXPECT(d_internal_tests_scene2d_has(&scene,
                                                   ROLE_TICK,
                                                   "January"));
        D_TEST_EXPECT( (d_scene2d_find(&scene,
                                       9u) != NULL) &&
                       (d_scene2d_count(&scene,
                                        ROLE_RULE) >= 1u) );
        D_TEST_EXPECT( (axes.x.slanted) ||
                       (d_internal_tests_scene2d_clear(&scene,
                                                       ROLE_TICK)) );

        const struct dj_rect2d all = d_scene2d_bounds(&scene);

        D_TEST_EXPECT( (all.x0 >= -1.0)           &&
                       (all.x1 <= (width + 1.0))  &&
                       (all.y1 <= 301.0) );
        d_scene2d_release(&scene);
    }

    return true;
}

/*
d_tests_scene2d_axes_names
  - none of them goes past the room there is, aslant, in two lines or side by
    side
  - those side by side lie over none before them
  - places with no names have no words, and the plot has their room
*/
bool
d_tests_scene2d_axes_names(void)
{
    static const char* const NAMES[8] =
        { "A name that is longer than the rest of them", "One", "Two words",
          "Another of the longer ones there are", "Five",
          "\xC3\x85ngstr\xC3\xB6m", "", "Eight" };
    const struct dj_look2d   look     = d_internal_tests_scene2d_look();
    const char*              names[40];

    for (uint32_t at = 0u; at < 40u; ++at)
    {
        names[at] = NAMES[at % 8u];
    }

    for (uint32_t each = 0u; each < 160u; ++each)
    {
        const double      width = 120.0 + (47.0 * (double)(each % 16u));
        const uint32_t    count = 3u + ((each * 7u) % 38u);
        const bool        skips = ((each % 3u) == 0u);
        struct dj_scene2d scene;  // filled before they are read
        struct dj_axes2d  axes;

        d_scene2d_init(&scene);
        d_scene2d_set_view(&scene,
                           0.0,
                           0.0,
                           width,
                           300.0);
        d_axes2d_init(&axes,
                      &look,
                      d_rect2d_make(0.0,
                                    0.0,
                                    width,
                                    300.0));
        d_axis2d_names(&axes.x,
                       names,
                       count,
                       skips,
                       &axes);
        d_axis2d_numbers(&axes.y,
                         d_scale2d_linear(0.0,
                                          5.0,
                                          5u,
                                          true),
                         &axes);
        d_axes2d_lay(&axes,
                     10.0,
                     0.0);
        d_axes2d_draw_before(&axes,
                             &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));

        const struct dj_rect2d all = d_scene2d_bounds(&scene);

        // but for a part of a letter
        D_TEST_EXPECT( (all.x0 >= -1.0)           &&
                       (all.x1 <= (width + 3.0))  &&
                       (all.y1 <= 301.0) );
        D_TEST_EXPECT( (axes.x.slanted) ||
                       (d_internal_tests_scene2d_clear(&scene,
                                                       ROLE_TICK)) );
        D_TEST_EXPECT( (axes.plot.x0 >= d_axes2d_left(&axes)) &&
                       (axes.plot.x0 <= fmax(d_axes2d_left(&axes),
                                             width * 0.35)) );
        d_scene2d_release(&scene);
    }

    struct dj_axes2d axes;  // filled before it is read

    d_axes2d_init(&axes,
                  &look,
                  d_rect2d_make(0.0,
                                0.0,
                                400.0,
                                300.0));
    d_axis2d_names(&axes.x,
                   NULL,
                   5u,
                   false,
                   &axes);
    d_axes2d_lay(&axes,
                 0.0,
                 0.0);
    D_TEST_EXPECT( (!axes.x.shown)          &&
                   (axes.plot.y1 == 300.0)  &&
                   (axes.x.scale.count == 5u) );

    // but for the half of the lowest number beside it, where there are numbers
    d_axis2d_numbers(&axes.y,
                     d_scale2d_linear(0.0,
                                      5.0,
                                      5u,
                                      true),
                     &axes);
    d_axes2d_lay(&axes,
                 0.0,
                 0.0);
    D_TEST_EXPECT( (axes.plot.y1 < 300.0) &&
                   (axes.plot.y1 > 290.0) );

    return true;
}

/*
d_tests_scene2d_axes_ends
  - a number at either end is in the room there is, or no farther out of it than
    it may be
  - each stands at its place: it is the plot that gives way, and by no more than
    half of one
*/
bool
d_tests_scene2d_axes_ends(void)
{
    static const double    MOSTS[6] =
        { 9.0, 2026.0, 1600000.0, 1.5e9, 1e12, 0.004 };
    const struct dj_look2d look     = d_internal_tests_scene2d_look();

    for (uint32_t each = 0u; each < 180u; ++each)
    {
        const double      width = 240.0 + (61.0 * (double)(each % 10u));
        const double      most  = MOSTS[each % 6u];
        const double      past  = ((each % 9u) < 3u) ? 16.0 : 0.0;
        struct dj_scene2d scene;  // filled before they are read
        struct dj_axes2d  axes;

        d_scene2d_init(&scene);
        d_scene2d_set_view(&scene,
                           0.0,
                           0.0,
                           width,
                           300.0);
        d_axes2d_init(&axes,
                      &look,
                      d_rect2d_make(0.0,
                                    0.0,
                                    width,
                                    300.0));
        D_TEST_EXPECT(axes.past == 0.0);
        axes.past = past;
        d_axis2d_numbers(&axes.x,
                         d_scale2d_linear(((each % 4u) == 1u) ? -most : 0.0,
                                          most,
                                          8u,
                                          ((each % 2u) == 0u)),
                         &axes);
        d_axis2d_in_full(&axes.x,
                         &axes);
        d_axes2d_lay(&axes,
                     10.0,
                     0.0);
        d_axes2d_draw_before(&axes,
                             &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));

        const struct dj_rect2d all  = d_scene2d_bounds(&scene);
        const double           half = axes.x.widest / 2.0;

        D_TEST_EXPECT( (all.x0 >= -(past + 0.01)) &&
                       (all.x1 <= (width + past + 0.01)) );
        D_TEST_EXPECT( (axes.plot.x0 <= (half + 1.0)) &&
                       (axes.plot.x1 >= (width - half - 1.0)) );

        for (uint32_t at = 0u; at < scene.item_count; ++at)
        {
            const struct dj_scene2d_item* item = &scene.items[at];
            double                        off  = 1e9;

            for (uint32_t tick = 0u;
                 tick < d_scale2d_tick_count(&axes.x.scale);
                 ++tick)
            {
                off =
                    fmin(off,
                         fabs(d_scale2d_place(&axes.x.scale,
                                              d_scale2d_tick(&axes.x.scale,
                                                             tick)) - item->x));
            }

            D_TEST_EXPECT( (item->role != ROLE_TICK) ||
                           (off < 1e-6) );
        }

        d_scene2d_release(&scene);
    }

    return true;
}

/*
d_tests_scene2d_axes_numbers
  - numbers are counted in thousands or millions where the largest is, each
    alike
  - years are in full, and parts of one are in a hundred
  - the words for a thousand are the program's
*/
bool
d_tests_scene2d_axes_numbers(void)
{
    struct dj_axes2d       axes;  // filled before they are read
    char                   text[D_NUMBER_TEXT_MAX];
    const struct dj_look2d look = d_internal_tests_scene2d_look();

    d_axes2d_init(&axes,
                  &look,
                  d_rect2d_make(0.0,
                                0.0,
                                400.0,
                                300.0));
    D_TEST_EXPECT(d_axes2d_left(&axes) == 0.0);
    d_axis2d_numbers(&axes.y,
                     d_scale2d_linear(0.0,
                                      2.5e6,
                                      5u,
                                      true),
                     &axes);
    D_TEST_EXPECT( (d_axis2d_write(&axes.y,
                                   1u,
                                   &axes,
                                   text) == 4u) &&
                   (strcmp(text,
                           "0.5M") == 0) );
    D_TEST_EXPECT( (d_axis2d_write(&axes.y,
                                   0u,
                                   &axes,
                                   text) == 3u) &&
                   (strcmp(text,
                           "0.0") == 0) );
    axes.large.million = " Mio.";
    d_axis2d_numbers(&axes.y,
                     d_scale2d_linear(0.0,
                                      2.5e6,
                                      5u,
                                      true),
                     &axes);
    (void)d_axis2d_write(&axes.y,
                         2u,
                         &axes,
                         text);
    D_TEST_EXPECT(strcmp(text,
                         "1.0 Mio.") == 0);
    D_TEST_EXPECT(d_axes2d_left(&axes) > 10.0);
    d_axis2d_numbers(&axes.x,
                     d_scale2d_linear(12010.0,
                                      12050.0,
                                      4u,
                                      false),
                     &axes);
    d_axis2d_in_full(&axes.x,
                     &axes);
    (void)d_axis2d_write(&axes.x,
                         0u,
                         &axes,
                         text);
    D_TEST_EXPECT(strcmp(text,
                         "12010") == 0);
    d_axis2d_numbers(&axes.y,
                     d_scale2d_linear(0.0,
                                      1.0,
                                      4u,
                                      true),
                     &axes);
    d_axis2d_percent(&axes.y,
                     &axes);
    (void)d_axis2d_write(&axes.y,
                         1u,
                         &axes,
                         text);
    D_TEST_EXPECT(strcmp(text,
                         "20%") == 0);

    return true;
}

/*
d_tests_scene2d_axes_ticks
  - a line and a word are at each part of the way that a program says, on both
    axes, and nowhere else
  - the marks stand where it says, or on no line
  - words that do not fit side by side are left out, and none lie on others
  - an axis given numbers after is one of numbers again
*/
bool
d_tests_scene2d_axes_ticks(void)
{
    static const double      PARTS[4] = { 0.0, 0.1, 0.5, 1.0 };
    static const char* const WORDS[4] =
        { "1 January", "a word that is long", "July", "the end" };
    const struct dj_look2d   look     = d_internal_tests_scene2d_look();

    for (uint32_t each = 0u; each < 2u; ++each)
    {
        struct dj_axes2d  axes;  // filled before they are read
        struct dj_scene2d scene;
        const double      ground = (each == 0u) ? 0.5 : (HUGE_VAL - HUGE_VAL);

        d_axes2d_init(&axes,
                      &look,
                      d_rect2d_make(0.0,
                                    0.0,
                                    400.0,
                                    300.0));
        d_axis2d_ticks(&axes.x,
                       PARTS,
                       WORDS,
                       4u,
                       0.0,
                       &axes);
        d_axis2d_ticks(&axes.y,
                       PARTS,
                       WORDS,
                       4u,
                       ground,
                       &axes);
        axes.x.ruled = true;
        axes.y.ruled = true;
        d_axes2d_lay(&axes,
                     0.0,
                     0.0);
        d_scene2d_init(&scene);
        d_scene2d_set_view(&scene,
                           0.0,
                           0.0,
                           400.0,
                           300.0);
        d_axes2d_draw_behind(&axes,
                             &scene);
        d_axes2d_draw_before(&axes,
                             &scene);
        D_TEST_REQUIRE(d_scene2d_finish(&scene));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      ROLE_GRID) == 8u);
        // the groups of both axes, and the line things stand on
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      ROLE_AXIS) == ((each == 0u) ? 3u : 2u));
        D_TEST_EXPECT(d_scene2d_count(&scene,
                                      ROLE_TICK) == 6u);
        D_TEST_EXPECT(d_internal_tests_scene2d_has(&scene,
                                                   ROLE_TICK,
                                                   "a word that is long"));

        for (uint32_t at = 0u; at < 4u; ++at)
        {
            char         text[D_NUMBER_TEXT_MAX];  // filled before it is read
            const double y     = d_scale2d_place(&axes.y.scale,
                                                 PARTS[at]);
            const double high  = axes.plot.y1 - axes.plot.y0;
            bool         found = false;

            D_TEST_EXPECT(fabs(axes.plot.y1 - (PARTS[at] * high) - y) < 1e-9);
            (void)d_axis2d_write(&axes.y,
                                 at,
                                 &axes,
                                 text);
            D_TEST_EXPECT(strcmp(text,
                                 WORDS[at]) == 0);

            for (uint32_t item = 0u; item < scene.item_count; ++item)
            {
                found = ( (found) ||
                          ( (scene.items[item].role == ROLE_GRID)   &&
                            (fabs(scene.boxes[item].y0 - y) < 1.0)  &&
                            (scene.boxes[item].x1 > (axes.plot.x1 - 1.0)) ) );
            }

            D_TEST_EXPECT(found);
        }

        d_axis2d_numbers(&axes.x,
                         d_scale2d_linear(0.0,
                                          10.0,
                                          5u,
                                          true),
                         &axes);

        char text[D_NUMBER_TEXT_MAX];  // filled before it is read

        (void)d_axis2d_write(&axes.x,
                             1u,
                             &axes,
                             text);
        D_TEST_EXPECT(strcmp(text,
                             "2") == 0);
        d_scene2d_release(&scene);
    }

    return true;
}
