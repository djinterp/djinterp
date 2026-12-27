/*******************************************************************************
* djinterp [render]                                        scene2d_tests_parts.c
*
* The scenes' suite, block "parts": what a picture is made from before it is a
* scene: scales, widths of text, palettes, room for labels, cameras, and shapes.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_parts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <math.h>     // cos, fabs, floor, fmax, fmin, log10, pow, sin
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strlen
// tested
#include "../../../../../inc/djinterp/modules/render/c/camera2d.h"  // d_camera2d_*
#include "../../../../../inc/djinterp/modules/render/c/labels2d.h"  // d_labels2d_*
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_*
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_*
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_*
#include "../../../../../inc/djinterp/modules/render/c/scale2d.h"  // d_scale2d_*
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_*
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// PI
//   constant: half a turn.
#define PI 3.14159265358979323846

/**
 * @brief Whether two numbers are near each other.
 *
 * @param[in] _a       one.
 * @param[in] _b       the other.
 * @param[in] _within  how far apart they may be.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_close(
    double _a,
    double _b,
    double _within
)
{
    return fabs(_a - _b) <= _within;
}

/**
 * @brief The next of a run of numbers, the same on every machine.
 *
 * @param[in,out] _state  the run's state; not 0.
 * @return the number, from 0 to below 1.
 */
static
double
d_internal_tests_scene2d_chance(
    uint64_t* _state
)
{
    *_state ^= *_state << 13;
    *_state ^= *_state >> 7;
    *_state ^= *_state << 17;

    return (double)(*_state >> 11) / 9007199254740992.0;
}

/**
 * @brief Whether a linear scale is as a person would have it: around its
 *        numbers, by steps of 1, 2 or 5.
 *
 * @param[in] _scale  the scale.
 * @param[in] _least  the least of its numbers.
 * @param[in] _most   the most.
 * @param[in] _zero   whether it was to have 0 in it.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_fair(
    const struct dj_scale2d* _scale,
    double                   _least,
    double                   _most,
    bool                     _zero
)
{
    const double hair  = _scale->step * 1e-6;
    const double digit = _scale->step / pow(10.0,
                                            floor(log10(_scale->step) + 1e-9));

    return ( (_scale->from <= (_least + hair))  &&
             (_scale->to >= (_most - hair))     &&
             ( (!_zero) ||
               ( (_scale->from <= 0.0) &&
                 (_scale->to >= 0.0) ) )        &&
             ( (fabs(digit - 1.0) < 1e-6)  ||
               (fabs(digit - 2.0) < 1e-6)  ||
               (fabs(digit - 5.0) < 1e-6) ) );
}

/*
d_tests_scene2d_scale_linear
  - a scale goes round its numbers, and round 0 where it is to, by steps of 1, 2
    or 5 of a power of ten
  - every tick is a whole number of steps, in the scale, and there are neither
    one nor very many
  - a place is the value it is of, there and back
*/
bool
d_tests_scene2d_scale_linear(void)
{
    uint64_t state  = 7u;
    bool     holds  = true;
    bool     stands = true;
    bool     back   = true;

    for (uint32_t each = 0u; each < 4000u; ++each)
    {
        const double      size  = pow(
            10.0,
            (d_internal_tests_scene2d_chance(&state) * 12.0) - 6.0);
        const double      a     =
            ((d_internal_tests_scene2d_chance(&state) * 2.0) - 1.0) * size;
        const double      b     =
            ((d_internal_tests_scene2d_chance(&state) * 2.0) - 1.0) * size;
        const bool        zero  = ((each % 3u) == 0u);
        struct dj_scale2d scale = d_scale2d_linear(fmin(a,
                                                        b),
                                                   fmax(a,
                                                        b),
                                                   2u + (each % 9u),
                                                   zero);
        const double      hair  = scale.step * 1e-6;
        const uint32_t    count = d_scale2d_tick_count(&scale);

        scale.start = 400.0;
        scale.end   = 10.0;
        holds       = ( (holds) &&
                        (d_internal_tests_scene2d_fair(&scale,
                                                       fmin(a,
                                                            b),
                                                       fmax(a,
                                                            b),
                                                       zero)) );
        back        =
            ( (back) &&
              (fabs(d_scale2d_value(&scale,
                                    d_scale2d_place(&scale,
                                                    a)) - a) <=
               (size * 1e-9)) );
        stands      = ( (stands)       &&
                        (count >= 2u)  &&
                        (count <= 60u) );

        for (uint32_t at = 0u; at < count; ++at)
        {
            const double tick = d_scale2d_tick(&scale,
                                               at);

            stands =
                ( (stands)                       &&
                  (tick >= (scale.from - hair))  &&
                  (tick <= (scale.to + hair))    &&
                  (fabs(tick -
                        (floor((tick / scale.step) + 0.5) * scale.step)) <=
                   hair) );
        }
    }

    D_TEST_EXPECT(holds);
    D_TEST_EXPECT(stands);
    D_TEST_EXPECT(back);

    return true;
}

/*
d_tests_scene2d_scale_ends
  - one number stands in the middle of a little room, and 0 at the foot where
    the scale has 0 in it
  - none, or what is no number, is 0 to 1
  - a scale held to a range has its ticks where they were
  - one held to a range its step is nothing beside has no more ticks than there
    may be
  - whole numbers: a step of one where it was less, and nothing changed where it
    was more
*/
bool
d_tests_scene2d_scale_ends(void)
{
    struct dj_scale2d scale = d_scale2d_linear(5.0,
                                               5.0,
                                               4u,
                                               false);

    D_TEST_EXPECT( (scale.from < 5.0) &&
                   (scale.to > 5.0) );
    D_TEST_EXPECT(d_scale2d_linear(0.0,
                                   0.0,
                                   4u,
                                   true).from == 0.0);
    scale = d_scale2d_linear(1.0,
                             -1.0,
                             4u,
                             false);
    D_TEST_EXPECT( (scale.from == 0.0) &&
                   (scale.to == 1.0) );
    scale = d_scale2d_linear(nan(""),
                             3.0,
                             4u,
                             false);
    D_TEST_EXPECT( (scale.from == 0.0) &&
                   (scale.to == 1.0) );
    scale = d_scale2d_linear(0.0,
                             10.0,
                             5u,
                             false);
    d_scale2d_hold(&scale,
                   3.0,
                   9.0);
    D_TEST_EXPECT( (scale.from == 3.0)  &&
                   (scale.to == 9.0)    &&
                   (scale.step == 2.0) );
    D_TEST_EXPECT( (d_scale2d_tick_count(&scale) == 3u) &&
                   (d_scale2d_tick(&scale,
                                   0u) == 4.0) );
    d_scale2d_hold(&scale,
                   9.0,
                   3.0);
    D_TEST_EXPECT(scale.from == 3.0);
    d_scale2d_hold(&scale,
                   0.0,
                   1e12);
    D_TEST_EXPECT(d_scale2d_tick_count(&scale) == D_SCALE2D_TICKS_MOST);
    scale = d_scale2d_linear(-1.7e308,
                             1.7e308,
                             4u,
                             false);
    D_TEST_EXPECT( (scale.from == 0.0) &&
                   (scale.to == 1.0) );
    scale = d_scale2d_linear(0.0,
                             3.0,
                             10u,
                             true);
    D_TEST_EXPECT( (scale.step < 1.0) &&
                   (scale.precision > 0) );
    d_scale2d_whole(&scale);
    D_TEST_EXPECT( (scale.step == 1.0)     &&
                   (scale.precision == 0)  &&
                   (scale.to == 3.0)       &&
                   (d_scale2d_tick_count(&scale) == 4u) );
    scale = d_scale2d_linear(0.0,
                             137.0,
                             5u,
                             true);

    const double step = scale.step;

    d_scale2d_whole(&scale);
    D_TEST_EXPECT( (scale.step == step)  &&
                   (step > 1.0)          &&
                   (scale.to >= 137.0) );

    return true;
}

/*
d_tests_scene2d_scale_kinds
  - from a power of ten to one, each as far from the next, and no more than nine
    named
  - nothing at or below 0 is on one
  - each thing of a band has a room as wide as the next, and is in its middle; a
    place past an end is the last thing's
*/
bool
d_tests_scene2d_scale_kinds(void)
{
    struct dj_scale2d scale = d_scale2d_log(3.0,
                                            4000.0);

    scale.end = 400.0;
    D_TEST_EXPECT( (scale.from == 1.0) &&
                   (d_internal_tests_scene2d_close(scale.to,
                                                   10000.0,
                                                   1e-6)) );
    D_TEST_EXPECT(d_scale2d_tick_count(&scale) == 5u);
    D_TEST_EXPECT(d_internal_tests_scene2d_close(d_scale2d_tick(&scale,
                                                                3u),
                                                 1000.0,
                                                 1e-9));
    D_TEST_EXPECT(d_internal_tests_scene2d_close(d_scale2d_place(&scale,
                                                                 100.0),
                                                 200.0,
                                                 1e-6));
    D_TEST_EXPECT(d_internal_tests_scene2d_close(d_scale2d_value(&scale,
                                                                 100.0),
                                                 10.0,
                                                 1e-9));
    D_TEST_EXPECT(d_scale2d_place(&scale,
                                  -3.0) == 0.0);
    D_TEST_EXPECT(d_scale2d_log(-1.0,
                                5.0).from == 1.0);
    scale = d_scale2d_log(1e-9,
                          1e12);
    D_TEST_EXPECT( (d_scale2d_tick_count(&scale) >= 2u) &&
                   (d_scale2d_tick_count(&scale) <= 9u) );
    scale       = d_scale2d_band(4u);
    scale.start = 100.0;
    scale.end   = 180.0;
    D_TEST_EXPECT( (d_scale2d_room(&scale) == 20.0) &&
                   (d_scale2d_tick_count(&scale) == 4u) );
    D_TEST_EXPECT( (d_scale2d_place(&scale,
                                    0.0) == 110.0) &&
                   (d_scale2d_place(&scale,
                                    3.0) == 170.0) );
    D_TEST_EXPECT( (d_scale2d_value(&scale,
                                    101.0) == 0.0)  &&
                   (d_scale2d_value(&scale,
                                    139.0) == 1.0)  &&
                   (d_scale2d_value(&scale,
                                    500.0) == 3.0) );

    return true;
}

/*
d_tests_scene2d_text_width
  - a text is as wide as its characters together, and as large as its em; bold
    is wider
  - a text that fits is whole; one that does not is cut between characters, with
    room for an ellipsis
  - a text is broken at the space that makes its longer line the shortest, and
    is whole where it has none
*/
bool
d_tests_scene2d_text_width(void)
{
    static const char* const WORDS = "d\xC3\xA9j\xC3\xA0 vu and more";
    const size_t             size  = strlen(WORDS);
    const double             wide  = d_text2d_width(WORDS,
                                                    size,
                                                    10.0,
                                                    400);
    bool                     cut   = false;
    double                   width = 0.0;

    D_TEST_EXPECT( (wide > 40.0)   &&
                   (wide < 140.0)  &&
                   (d_text2d_width(NULL,
                                   0u,
                                   10.0,
                                   400) == 0.0) );
    D_TEST_EXPECT(d_internal_tests_scene2d_close(d_text2d_width(WORDS,
                                                                size,
                                                                20.0,
                                                                400),
                                                 2.0 * wide,
                                                 1e-9));
    D_TEST_EXPECT(d_text2d_width(WORDS,
                                 size,
                                 10.0,
                                 700) > wide);
    D_TEST_EXPECT(d_text2d_width("W",
                                 1u,
                                 10.0,
                                 400) > d_text2d_width("i",
                                                       1u,
                                                       10.0,
                                                       400));
    D_TEST_EXPECT( (d_text2d_fit(WORDS,
                                 size,
                                 10.0,
                                 wide + 0.001,
                                 400,
                                 &cut) == size) &&
                   (!cut) );

    const double dots = d_text2d_width(D_TEXT2D_ELLIPSIS,
                                       3u,
                                       10.0,
                                       400);

    for (double room = 0.0; room < wide; room += 1.0)
    {
        const size_t fits = d_text2d_fit(WORDS,
                                         size,
                                         10.0,
                                         room,
                                         400,
                                         &cut);

        D_TEST_REQUIRE( (cut) &&
                        (fits < size) );
        D_TEST_REQUIRE( (((unsigned char)WORDS[fits] & 0xC0u) != 0x80u) &&
                        ( (fits == 0u) ||
                          ((d_text2d_width(WORDS,
                                           fits,
                                           10.0,
                                           400) + dots) <= (room + 1e-9)) ) );
    }

    D_TEST_EXPECT(d_text2d_break("one two three",
                                 13u,
                                 10.0,
                                 400,
                                 &width) == 7u);
    D_TEST_EXPECT(d_internal_tests_scene2d_close(width,
                                                 d_text2d_width("one two",
                                                                7u,
                                                                10.0,
                                                                400),
                                                 1e-9));
    D_TEST_EXPECT(d_text2d_break("undivided",
                                 9u,
                                 10.0,
                                 400,
                                 &width) == 9u);
    D_TEST_EXPECT(d_internal_tests_scene2d_close(width,
                                                 d_text2d_width("undivided",
                                                                9u,
                                                                10.0,
                                                                400),
                                                 1e-9));

    return true;
}

/*
d_tests_scene2d_palette
  - a palette knows whether its paper is dark, and its ink is read on it
  - the hues of its series are told from each other and from the paper, and what
    comes after them is one grey
  - an amount is nearer the paper for less, and an amount below something is not
    one above it
*/
bool
d_tests_scene2d_palette(void)
{
    static const uint32_t PAPERS[3] = { 0xFFFFFFu, 0xF6F3EDu, 0x1F1F1Fu };

    for (uint32_t each = 0u; each < 3u; ++each)
    {
        const struct dj_color_rgba_u8 paper   =
            d_color_rgba_u8_from_rgb_hex(PAPERS[each]);
        const struct dj_palette2d     palette = d_palette2d_of_paper(paper);
        double                        last    = -1.0;
        double                        nearest = 1000.0;

        D_TEST_EXPECT(palette.dark == (each == 2u));
        D_TEST_EXPECT(d_color_rgba_u8_contrast(palette.ink,
                                               paper) > 7.0);
        D_TEST_EXPECT(d_color_rgba_u8_contrast(palette.quiet,
                                               paper) > 3.0);

        for (uint32_t at = 0u; at < D_PALETTE2D_SERIES; ++at)
        {
            nearest = fmin(nearest,
                           d_color_rgba_u8_distance(palette.series[at],
                                                    paper) / 2.0);

            for (uint32_t other = 0u; other < at; ++other)
            {
                nearest = fmin(nearest,
                               d_color_rgba_u8_distance(palette.series[at],
                                                        palette.series[other]));
            }
        }

        D_TEST_EXPECT(nearest > 10.0);
        D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_series(&palette,
                                                               2u),
                                            palette.series[2]));
        D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_series(&palette,
                                                               99u),
                                            palette.other));

        for (uint32_t at = 0u; at <= 10u; ++at)
        {
            const double far = d_color_rgba_u8_contrast(d_palette2d_ramp(
                                                            &palette,
                                                            0.1 * (double)at),
                                                        paper);

            D_TEST_EXPECT(far > last);
            last = far;
        }

        D_TEST_EXPECT(d_color_rgba_u8_distance(d_palette2d_diverging(&palette,
                                                                     -1.0),
                                               d_palette2d_diverging(&palette,
                                                                     1.0)) >
                      40.0);
        D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_diverging(&palette,
                                                                  0.0),
                                            palette.middle));
    }

    D_TEST_EXPECT(d_color_rgba_u8_contrast(
        d_palette2d_ink_on(d_color_rgba_u8_from_rgb_hex(0x204080u)),
        d_color_rgba_u8_from_rgb_hex(0x204080u)) > 4.5);
    D_TEST_EXPECT(d_color_rgba_u8_contrast(
        d_palette2d_ink_on(d_color_rgba_u8_from_rgb_hex(0xE0D080u)),
        d_color_rgba_u8_from_rgb_hex(0xE0D080u)) > 4.5);

    return true;
}

/*
d_tests_scene2d_palette_own
  - an amount goes from the little to the much that are given, each more nearer
    the much
  - a look has a paint for each of a series, and one for all that come after
*/
bool
d_tests_scene2d_palette_own(void)
{
    const struct dj_color_rgba_u8 white   =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);
    struct dj_palette2d           palette = d_palette2d_of_paper(white);
    double                        last    = 1000.0;

    palette.ramped = true;
    palette.little = d_color_rgba_u8_from_rgb_hex(0xF0E8E0u);
    palette.much   = d_color_rgba_u8_from_rgb_hex(0x603010u);
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_ramp(&palette,
                                                         0.0),
                                        palette.little));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_ramp(&palette,
                                                         1.0),
                                        palette.much));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_palette2d_ramp(&palette,
                                                         7.0),
                                        palette.much));

    for (uint32_t at = 0u; at <= 10u; ++at)
    {
        const double far = d_color_rgba_u8_distance(d_palette2d_ramp(
                                                        &palette,
                                                        0.1 * (double)at),
                                                    palette.much);

        D_TEST_EXPECT(far < last);
        last = far;
    }

    const struct dj_look2d look = d_look2d_of(&palette);

    for (uint32_t at = 0u; at < D_PALETTE2D_SERIES; ++at)
    {
        D_TEST_EXPECT(d_color_rgba_u8_equal(d_look2d_series(&look,
                                                            at).color,
                                            palette.series[at]));
    }

    D_TEST_EXPECT(d_color_rgba_u8_equal(
                      d_look2d_series(&look,
                                      D_PALETTE2D_SERIES).color,
                      palette.other));
    D_TEST_EXPECT(d_color_rgba_u8_equal(d_look2d_series(&look,
                                                        4000u).color,
                                        look.other.color));

    return true;
}

/*
d_tests_scene2d_labels
  - a box is free that lies over none taken, as far from each as is asked, and
    in the box they are kept in
  - boxes that touch do not lie over each other
  - of many boxes tried, no two that were taken lie over each other
*/
bool
d_tests_scene2d_labels(void)
{
    struct dj_labels2d labels;  // filled before it is read
    struct dj_rect2d   taken[300];
    uint32_t           count = 0u;
    uint64_t           state = 11u;
    bool               apart = true;

    d_labels2d_init(&labels,
                    d_rect2d_make(0.0,
                                  0.0,
                                  100.0,
                                  100.0));
    D_TEST_EXPECT(d_labels2d_try(&labels,
                                 d_rect2d_make(10.0,
                                               10.0,
                                               20.0,
                                               10.0),
                                 0.0));
    D_TEST_EXPECT(!d_labels2d_try(&labels,
                                  d_rect2d_make(25.0,
                                                15.0,
                                                20.0,
                                                10.0),
                                  0.0));
    D_TEST_EXPECT(d_labels2d_is_free(&labels,
                                     d_rect2d_make(30.0,
                                                   10.0,
                                                   20.0,
                                                   10.0),
                                     0.0));
    D_TEST_EXPECT(!d_labels2d_is_free(&labels,
                                      d_rect2d_make(31.0,
                                                    10.0,
                                                    20.0,
                                                    10.0),
                                      2.0));
    D_TEST_EXPECT(!d_labels2d_is_free(&labels,
                                      d_rect2d_make(90.0,
                                                    50.0,
                                                    20.0,
                                                    10.0),
                                      0.0));

    // one that is taken by hand may be anywhere
    D_TEST_EXPECT(d_labels2d_take(&labels,
                                  d_rect2d_make(90.0,
                                                50.0,
                                                20.0,
                                                10.0)));
    D_TEST_EXPECT(!d_labels2d_is_free(&labels,
                                      d_rect2d_make(85.0,
                                                    52.0,
                                                    10.0,
                                                    5.0),
                                      0.0));
    d_labels2d_clear(&labels);
    D_TEST_EXPECT(d_labels2d_is_free(&labels,
                                     d_rect2d_make(25.0,
                                                   15.0,
                                                   20.0,
                                                   10.0),
                                     0.0));
    labels.within = d_rect2d_none();

    for (uint32_t each = 0u; each < 300u; ++each)
    {
        const double           x   =
            d_internal_tests_scene2d_chance(&state) * 400.0;
        const double           y   =
            d_internal_tests_scene2d_chance(&state) * 400.0;
        const struct dj_rect2d box = d_rect2d_make(x,
                                                   y,
                                                   40.0,
                                                   12.0);

        if (d_labels2d_try(&labels,
                           box,
                           1.0))
        {
            taken[count++] = box;
        }
    }

    for (uint32_t at = 0u; at < count; ++at)
    {
        for (uint32_t other = 0u; other < at; ++other)
        {
            apart = ( (apart) &&
                      ( (taken[at].x1 + 1.0 <= taken[other].x0)  ||
                        (taken[other].x1 + 1.0 <= taken[at].x0)  ||
                        (taken[at].y1 + 1.0 <= taken[other].y0)  ||
                        (taken[other].y1 + 1.0 <= taken[at].y0) ) );
        }
    }

    D_TEST_EXPECT( (count > 50u)            &&
                   (count == labels.count)  &&
                   (apart) );
    d_labels2d_release(&labels);
    D_TEST_EXPECT( (labels.taken == NULL) &&
                   (labels.count == 0u) );

    return true;
}

/*
d_tests_scene2d_camera
  - a box is in the window's middle, as large as fits
  - what is zoomed about a point stays under it, and what is moved goes as far
    as asked
  - a transform does what the camera does
  - in cells twice as high as wide a square is twice as many across as down
*/
bool
d_tests_scene2d_camera(void)
{
    const struct dj_rect2d box    = d_rect2d_make(-50.0,
                                                  0.0,
                                                  200.0,
                                                  100.0);
    struct dj_camera2d     camera = d_camera2d_fit(box,
                                                   400.0,
                                                   400.0);
    struct dj_point2d      at     = d_camera2d_to_window(&camera,
                                                         50.0,
                                                         50.0);

    D_TEST_EXPECT( (d_internal_tests_scene2d_close(at.x,
                                                   200.0,
                                                   1e-9)) &&
                   (d_internal_tests_scene2d_close(at.y,
                                                   200.0,
                                                   1e-9)) );
    D_TEST_EXPECT( (camera.scale_x == camera.scale_y)  &&
                   (camera.scale_x <= 2.0)             &&
                   (camera.scale_x > 1.5) );

    const struct dj_point2d under = d_camera2d_from_window(&camera,
                                                           120.0,
                                                           260.0);

    d_camera2d_zoom(&camera,
                    3.0,
                    120.0,
                    260.0);
    at = d_camera2d_to_window(&camera,
                              under.x,
                              under.y);
    D_TEST_EXPECT( (d_internal_tests_scene2d_close(at.x,
                                                   120.0,
                                                   1e-6)) &&
                   (d_internal_tests_scene2d_close(at.y,
                                                   260.0,
                                                   1e-6)) );
    d_camera2d_pan(&camera,
                   5.0,
                   -7.0);
    at = d_camera2d_to_window(&camera,
                              under.x,
                              under.y);
    D_TEST_EXPECT( (d_internal_tests_scene2d_close(at.x,
                                                   125.0,
                                                   1e-6)) &&
                   (d_internal_tests_scene2d_close(at.y,
                                                   253.0,
                                                   1e-6)) );

    const struct dj_affine2d by    = d_camera2d_transform(&camera);
    const struct dj_point2d  there = d_affine2d_apply(&by,
                                                      under.x,
                                                      under.y);

    D_TEST_EXPECT( (d_internal_tests_scene2d_close(at.x,
                                                   there.x,
                                                   1e-9)) &&
                   (d_internal_tests_scene2d_close(at.y,
                                                   there.y,
                                                   1e-9)) );

    const struct dj_camera2d cells = d_camera2d_fit_cells(box,
                                                          80.0,
                                                          40.0,
                                                          2.0);
    const struct dj_point2d  first = d_camera2d_to_window(&cells,
                                                          -50.0,
                                                          0.0);
    const struct dj_point2d  last  = d_camera2d_to_window(&cells,
                                                          150.0,
                                                          100.0);

    D_TEST_EXPECT(d_internal_tests_scene2d_close(last.x - first.x,
                                                 80.0,
                                                 1.0));
    D_TEST_EXPECT(d_internal_tests_scene2d_close(
                      (last.x - first.x) / (last.y - first.y),
                      4.0,
                      1e-6));

    return true;
}

/*
d_tests_scene2d_shapes_lines
  - a line of each kind goes through every point; a smooth one is never above
    the higher of two nor below the lower
  - a flow leaves and arrives along its way
  - an elbow is level and upright, but for its corners
*/
bool
d_tests_scene2d_shapes_lines(void)
{
    static const struct dj_point2d POINTS[6] =
        { { 0.0, 5.0 }, { 10.0, 5.0 }, { 20.0, 40.0 }, { 30.0, 41.0 },
          { 45.0, 2.0 }, { 50.0, 2.0 } };
    struct dj_path2d               path;

    for (uint32_t kind = 0u; kind < 3u; ++kind)
    {
        bool within = true;

        d_path2d_init(&path);
        d_path2d_move_to(&path,
                         POINTS[0].x,
                         POINTS[0].y);
        d_path2d_add_course(&path,
                            POINTS,
                            6u,
                            (enum dj_path2d_course)kind);

        for (uint32_t at = 0u; at < 6u; ++at)
        {
            D_TEST_EXPECT(d_path2d_distance(&path,
                                            POINTS[at].x,
                                            POINTS[at].y,
                                            0.001) < 0.01);
        }

        // each piece in the box of its two points
        const struct dj_rect2d box    = d_path2d_bounds(&path);
        const double           length = d_path2d_length(&path,
                                                        0.001);

        for (uint32_t at = 0u; at <= 200u; ++at)
        {
            struct dj_point2d place;  // filled before it is read
            uint32_t          piece = 0u;

            D_TEST_REQUIRE(d_path2d_point_at(&path,
                                             length * (double)at / 200.0,
                                             0.001,
                                             &place,
                                             NULL));

            while ( (piece < 4u) &&
                    (POINTS[piece + 1u].x < place.x) )
            {
                ++piece;
            }

            within = ( (within)                                          &&
                       (place.y >= (fmin(POINTS[piece].y,
                                         POINTS[piece + 1u].y) - 0.05))  &&
                       (place.y <= (fmax(POINTS[piece].y,
                                         POINTS[piece + 1u].y) + 0.05)) );
        }

        D_TEST_EXPECT( (within)          &&
                       (box.y0 >= 1.99)  &&
                       (box.y1 <= 41.01) );
        d_path2d_release(&path);
    }

    static const struct dj_point2d A     = { 0.0, 0.0 };
    static const struct dj_point2d B     = { 100.0, 60.0 };
    static const struct dj_point2d RIGHT = { 1.0, 0.0 };
    struct dj_point2d              place;  // filled before it is read
    double                         way   = 1.0;

    d_path2d_init(&path);
    d_path2d_move_to(&path,
                     A.x,
                     A.y);
    d_path2d_add_flow(&path,
                      A,
                      B,
                      RIGHT,
                      0.5,
                      10.0);
    D_TEST_EXPECT( (d_path2d_point_at(&path,
                                      0.0,
                                      1e-5,
                                      &place,
                                      &way)) &&
                   (fabs(way) < 0.01) );
    D_TEST_EXPECT( (d_path2d_point_at(&path,
                                      d_path2d_length(&path,
                                                      1e-5),
                                      1e-5,
                                      &place,
                                      &way)) &&
                   (fabs(way) < 0.01) );
    D_TEST_EXPECT( (d_internal_tests_scene2d_close(place.x,
                                                   100.0,
                                                   0.01)) &&
                   (d_internal_tests_scene2d_close(place.y,
                                                   60.0,
                                                   0.01)) );
    d_path2d_clear(&path);
    d_path2d_move_to(&path,
                     A.x,
                     A.y);
    d_path2d_add_elbow(&path,
                       A,
                       B,
                       true,
                       6.0);
    D_TEST_EXPECT(d_path2d_distance(&path,
                                    20.0,
                                    0.0,
                                    0.01) < 0.01);
    D_TEST_EXPECT(d_path2d_distance(&path,
                                    50.0,
                                    30.0,
                                    0.01) < 0.01);
    D_TEST_EXPECT(d_path2d_distance(&path,
                                    80.0,
                                    60.0,
                                    0.01) < 0.01);
    D_TEST_EXPECT(d_path2d_distance(&path,
                                    50.0,
                                    0.0,
                                    0.01) > 1.0);
    d_path2d_release(&path);

    return true;
}

/*
d_tests_scene2d_shapes_outlines
  - a part of a ring encloses what is between its angles and its radii, and
    nothing else
  - parts beside each other are as far apart as asked
  - barbs are as long as asked and point back from the tip
  - a band about points encloses every one, and has none in it that is not
    needed
*/
bool
d_tests_scene2d_shapes_outlines(void)
{
    struct dj_path2d path;

    d_path2d_init(&path);
    d_path2d_add_sector(&path,
                        50.0,
                        50.0,
                        40.0,
                        20.0,
                        0.0,
                        PI / 2.0,
                        0.0);

    for (uint32_t at = 0u; at < 400u; ++at)
    {
        const double x      = 2.5 + (5.0 * (double)(at % 20u));
        const double y      = 2.5 + (5.0 * (double)(at / 20u));
        const double far    =
            sqrt(((x - 50.0) * (x - 50.0)) + ((y - 50.0) * (y - 50.0)));
        const bool   inside = ( (x > 50.0)    &&
                                (y > 50.0)    &&
                                (far > 20.0)  &&
                                (far < 40.0) );

        // what is on the line itself is either
        if ( (fabs(far - 20.0) > 0.1) &&
             (fabs(far - 40.0) > 0.1) )
        {
            D_TEST_EXPECT(d_path2d_contains(&path,
                                            x,
                                            y,
                                            D_PATH2D_NONZERO,
                                            0.01) == inside);
        }
    }

    d_path2d_clear(&path);
    d_path2d_add_sector(&path,
                        0.0,
                        0.0,
                        40.0,
                        20.0,
                        0.0,
                        1.0,
                        4.0);
    D_TEST_EXPECT(!d_path2d_contains(&path,
                                     30.0,
                                     1.5,
                                     D_PATH2D_NONZERO,
                                     0.01));
    D_TEST_EXPECT(d_path2d_contains(&path,
                                    30.0,
                                    2.5,
                                    D_PATH2D_NONZERO,
                                    0.01));

    static const struct dj_point2d TIP = { 10.0, 10.0 };
    static const struct dj_point2d WAY = { 3.0, 0.0 };

    d_path2d_clear(&path);
    d_path2d_add_barbs(&path,
                       TIP,
                       WAY,
                       5.0,
                       0.5);

    struct dj_rect2d box = d_path2d_bounds(&path);

    D_TEST_EXPECT(d_internal_tests_scene2d_close(d_path2d_length(&path,
                                                                 0.01),
                                                 10.0,
                                                 1e-6));
    D_TEST_EXPECT( (d_internal_tests_scene2d_close(box.x1,
                                                   10.0,
                                                   1e-9)) &&
                   (d_internal_tests_scene2d_close(box.x0,
                                                   10.0 - (5.0 * cos(0.5)),
                                                   1e-9)) );
    D_TEST_EXPECT(d_internal_tests_scene2d_close(box.y1 - box.y0,
                                                 10.0 * sin(0.5),
                                                 1e-9));

    struct dj_point2d points[60];
    uint64_t          state = 5u;

    for (uint32_t at = 0u; at < 60u; ++at)
    {
        points[at].x = floor(d_internal_tests_scene2d_chance(&state) * 100.0);
        points[at].y = floor(d_internal_tests_scene2d_chance(&state) * 100.0);
    }

    d_path2d_clear(&path);
    D_TEST_EXPECT(d_path2d_add_hull(&path,
                                    points,
                                    60u));
    box = d_path2d_bounds(&path);

    for (uint32_t at = 0u; at < 60u; ++at)
    {
        D_TEST_EXPECT( (d_path2d_contains(&path,
                                          points[at].x,
                                          points[at].y,
                                          D_PATH2D_NONZERO,
                                          0.01)) ||
                       (d_path2d_distance(&path,
                                          points[at].x,
                                          points[at].y,
                                          0.01) < 1e-6) );
    }

    // it turns one way only
    double way = 0.0;
    bool   one = true;

    for (size_t at = 0u; at < path.point_count; ++at)
    {
        const struct dj_point2d a    = path.points[at];
        const struct dj_point2d b    =
            path.points[(at + 1u) % path.point_count];
        const struct dj_point2d c    =
            path.points[(at + 2u) % path.point_count];
        const double            turn =
            ((b.x - a.x) * (c.y - b.y)) - ((b.y - a.y) * (c.x - b.x));

        way = (way == 0.0) ? turn : way;
        one = ( (one) &&
                ((turn * way) >= 0.0) );
    }

    D_TEST_EXPECT( (one) &&
                   (path.point_count >= 3u) );
    d_path2d_release(&path);

    return true;
}

/**
 * @brief The area of a path of straight lines.
 *
 * @param[in] _path  the path, of one part.
 * @return it.
 */
static
double
d_internal_tests_scene2d_area(
    const struct dj_path2d* _path
)
{
    double area = 0.0;

    for (size_t at = 0u; at < _path->point_count; ++at)
    {
        const struct dj_point2d a = _path->points[at];
        const struct dj_point2d b =
            _path->points[(at + 1u) % _path->point_count];

        area += ((a.x * b.y) - (b.x * a.y)) / 2.0;
    }

    return fabs(area);
}

/*
d_tests_scene2d_shapes_symbols
  - each is about its point, and as large by its area as a circle of its radius
  - no two are the same
  - one past the last is the first again
*/
bool
d_tests_scene2d_shapes_symbols(void)
{
    struct dj_path2d path;  // begun before it is read
    struct dj_rect2d boxes[D_PATH2D_SYMBOLS + 1u];

    d_path2d_init(&path);

    for (uint32_t symbol = 0u; symbol <= D_PATH2D_SYMBOLS; ++symbol)
    {
        struct dj_path2d flat;  // begun before it is read

        d_path2d_init(&flat);
        d_path2d_clear(&path);
        d_path2d_add_symbol(&path,
                            symbol,
                            50.0,
                            30.0,
                            10.0);
        D_TEST_REQUIRE(d_path2d_flatten(&path,
                                        0.001,
                                        &flat));
        D_TEST_EXPECT(d_internal_tests_scene2d_close(
                          d_internal_tests_scene2d_area(&flat),
                          PI * 100.0,
                          0.5));
        D_TEST_EXPECT(d_path2d_contains(&path,
                                        50.0,
                                        30.0,
                                        D_PATH2D_NONZERO,
                                        0.01));
        boxes[symbol] = d_path2d_bounds(&path);
        D_TEST_EXPECT( (boxes[symbol].x0 > 30.0)  &&
                       (boxes[symbol].x1 < 70.0)  &&
                       (boxes[symbol].y0 > 10.0)  &&
                       (boxes[symbol].y1 < 50.0) );

        for (uint32_t other = 0u; ( (symbol < D_PATH2D_SYMBOLS) &&
                                    (other < symbol) ); ++other)
        {
            D_TEST_EXPECT( (fabs(boxes[symbol].y0 - boxes[other].y0) > 0.01) ||
                           (fabs(boxes[symbol].y1 - boxes[other].y1) > 0.01) );
        }

        d_path2d_release(&flat);
    }

    D_TEST_EXPECT(boxes[D_PATH2D_SYMBOLS].x0 == boxes[0].x0);
    d_path2d_release(&path);

    return true;
}
