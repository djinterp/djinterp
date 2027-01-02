/*******************************************************************************
* djinterp [render]                                        scene2d_tests_cells.c
*
* The scenes' suite, block "cells": scenes drawn in a terminal's cells, and what
* is written for a terminal of each kind.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests_cells.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./scene2d_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <stdlib.h>   // free
#include <string.h>   // strcmp, strlen, strncmp, strstr
// tested
#include "../../../../../inc/djinterp/modules/render/c/scene2d_cells.h"  // d_scene2d_draw_cells
// djinterp
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup, d_setenv, d_unsetenv
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// ACROSS, DOWN
//   constants: how large a cell is in the scenes here.
#define ACROSS 8.0
#define DOWN   16.0

// RED, BLUE, INK, PAPER
//   constants: the colours of the scenes here.
#define RED   0xFF0000u
#define BLUE  0x0000FFu
#define INK   0xEEEEEEu
#define PAPER 0x101010u

/**
 * @brief Begins an empty scene of forty cells by ten.
 *
 * @param[out] _scene  the scene.
 */
static
void
d_internal_tests_scene2d_begin(
    struct dj_scene2d* _scene
)
{
    d_scene2d_init(_scene);
    d_scene2d_set_view(_scene,
                       0.0,
                       0.0,
                       ACROSS * 40.0,
                       DOWN * 10.0);
    _scene->background = d_tests_scene2d_paint(PAPER);

    return;
}

/**
 * @brief Adds a word whose letters are as wide as a cell, more or less.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _column  where it is, in cells.
 * @param[in]     _row     which row.
 * @param[in]     _text    the word.
 * @param[in]     _anchor  which end of it is there.
 * @return the item.
 */
static
struct dj_scene2d_item*
d_internal_tests_scene2d_word(
    struct dj_scene2d*     _scene,
    double                 _column,
    double                 _row,
    const char*            _text,
    enum dj_scene2d_anchor _anchor
)
{
    struct dj_scene2d_item* const word = d_scene2d_text(_scene,
                                                        _column * ACROSS,
                                                        (_row * DOWN) + 12.0,
                                                        _text,
                                                        strlen(_text),
                                                        13.0,
                                                        400,
                                                        _anchor);

    word->fill = d_tests_scene2d_paint(INK);

    return word;
}

/**
 * @brief Ends a scene, draws it forty cells wide, and frees it.
 *
 * @param[in,out] _scene  the scene.
 * @param[in,out] _out    the cells.
 * @return true if it was drawn.
 */
static
bool
d_internal_tests_scene2d_cells(
    struct dj_scene2d* _scene,
    struct dj_cells2d* _out
)
{
    struct dj_cells2d_options options;  // filled before it is read
    bool                      drawn = false;

    d_cells2d_options_init(&options);
    options.columns = 40u;
    drawn           = ( (d_scene2d_finish(_scene)) &&
                        (d_scene2d_draw_cells(_out,
                                              _scene,
                                              &options)) );
    d_scene2d_release(_scene);

    return drawn;
}

/**
 * @brief Whether the characters from a cell on are those of a text.
 *
 * @param[in] _cells   the cells.
 * @param[in] _column  where it begins.
 * @param[in] _row     which row.
 * @param[in] _text    the text, of ASCII.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_says(
    const struct dj_cells2d* _cells,
    uint32_t                 _column,
    uint32_t                 _row,
    const char*              _text
)
{
    bool same = true;

    for (uint32_t at = 0u; at < strlen(_text); ++at)
    {
        const uint32_t code = d_cells2d_at(_cells,
                                           _column + at,
                                           _row)->code;

        same =
            ( (same) &&
              (((code == 0u) ? (uint32_t)' ' : code) == (uint32_t)_text[at]) );
    }

    return same;
}

/**
 * @brief Whether a colour is one by its number.
 *
 * @param[in] _color  the colour.
 * @param[in] _rgb    the number.
 * @return true if so.
 */
static
bool
d_internal_tests_scene2d_color(
    struct dj_color_rgba_u8 _color,
    uint32_t                _rgb
)
{
    return d_color_rgba_u8_equal(_color,
                                 d_color_rgba_u8_from_rgb_hex(_rgb));
}

/*
d_tests_scene2d_cells_filled
  - a cell more than half covered is of the colour of what covers it
  - a box that begins within a cell shows as much of it as there is, by eighths
  - what is no larger than a cell is a mark: a disc, a ring or a square
*/
bool
d_tests_scene2d_cells_filled(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);

    // ten cells by two; then one that begins ten sixteenths down a cell
    d_scene2d_rect(&scene,
                   80.0,
                   32.0,
                   80.0,
                   32.0,
                   4.0)->fill  = d_tests_scene2d_paint(RED);
    d_scene2d_rect(&scene,
                   200.0,
                   42.0,
                   32.0,
                   22.0,
                   0.0)->fill = d_tests_scene2d_paint(BLUE);
    d_scene2d_circle(&scene,
                     20.0,
                     24.0,
                     4.0)->fill            = d_tests_scene2d_paint(RED);
    d_scene2d_circle(&scene,
                     36.0,
                     24.0,
                     4.0)->stroke          = d_scene2d_stroke_of(
                                                 d_tests_scene2d_paint(RED),
                                                 1.0);
    d_scene2d_rect(&scene,
                   48.0,
                   18.0,
                   12.0,
                   12.0,
                   2.0)->fill  = d_tests_scene2d_paint(BLUE);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT( (cells.columns == 40u) &&
                   (cells.rows == 10u) );
    D_TEST_EXPECT(d_internal_tests_scene2d_color(cells.paper,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              10u,
                                                              2u)->paper,
                                                 RED));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              19u,
                                                              3u)->paper,
                                                 RED));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              20u,
                                                              3u)->paper,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              9u,
                                                              2u)->paper,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              10u,
                                                              4u)->paper,
                                                 PAPER));
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                10u,
                                2u)->flags & D_CELLS2D_PAINTED) != 0u);
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                9u,
                                2u)->flags & D_CELLS2D_PAINTED) == 0u);

    // three eighths of a cell, from its foot
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               25u,
                               2u)->code == 0x2583u);
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              25u,
                                                              2u)->ink,
                                                 BLUE));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              25u,
                                                              2u)->paper,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              28u,
                                                              3u)->paper,
                                                 BLUE));

    // a circle and a square that are no larger than a cell
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               2u,
                               1u)->code == 0x25CFu);
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              2u,
                                                              1u)->ink,
                                                 RED));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               4u,
                               1u)->code == 0x25CBu);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               6u,
                               1u)->code == 0x25A0u);
    d_cells2d_release(&cells);
    D_TEST_EXPECT(cells.items == NULL);

    return true;
}

/*
d_tests_scene2d_cells_outline
  - the line is of the characters for lines, a corner to each corner
  - words in the box are on its colour
  - a box too low for a line about it has one at each end
*/
bool
d_tests_scene2d_cells_outline(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    struct dj_scene2d_item* box = NULL;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    box         = d_scene2d_rect(&scene,
                                 80.0,
                                 16.0,
                                 80.0,
                                 64.0,
                                 6.0);
    box->fill   = d_tests_scene2d_paint(BLUE);
    box->stroke = d_scene2d_stroke_of(d_tests_scene2d_paint(RED),
                                      1.0);
    d_internal_tests_scene2d_word(&scene,
                                  12.0,
                                  2.0,
                                  "Hello",
                                  D_SCENE2D_ANCHOR_START);
    box         = d_scene2d_rect(&scene,
                                 200.0,
                                 18.0,
                                 64.0,
                                 24.0,
                                 0.0);
    box->stroke = d_scene2d_stroke_of(d_tests_scene2d_paint(RED),
                                      1.0);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               10u,
                               1u)->code == 0x256Du);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               19u,
                               1u)->code == 0x256Eu);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               10u,
                               4u)->code == 0x2570u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               19u,
                               4u)->code == 0x256Fu);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               15u,
                               1u)->code == 0x2500u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               10u,
                               2u)->code == 0x2502u);
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                11u,
                                                2u,
                                                " Hello "));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              12u,
                                                              2u)->paper,
                                                 BLUE));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              12u,
                                                              2u)->ink,
                                                 INK));
    D_TEST_EXPECT( (d_cells2d_at(&cells,
                                 25u,
                                 1u)->code == 0x258Cu) &&
                   (d_cells2d_at(&cells,
                                 32u,
                                 1u)->code == 0x2590u) );
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_lines
  - two lines of a colour that meet are joined, and one of another colour goes
    over
  - a curve is of dots, eight to a cell
  - a line on the edge of two rows is in one of them, though its points are on
    either side of it by what a sum rounds
*/
bool
d_tests_scene2d_cells_lines(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    struct dj_path2d curve;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    d_scene2d_line(&scene,
                   0.0,
                   40.0,
                   320.0,
                   40.0)->stroke   = d_scene2d_stroke_of(
                                         d_tests_scene2d_paint(RED),
                                         1.0);
    d_scene2d_line(&scene,
                   100.0,
                   0.0,
                   100.0,
                   160.0)->stroke = d_scene2d_stroke_of(
                                        d_tests_scene2d_paint(RED),
                                        1.0);
    d_scene2d_line(&scene,
                   180.0,
                   0.0,
                   180.0,
                   160.0)->stroke = d_scene2d_stroke_of(
                                        d_tests_scene2d_paint(BLUE),
                                        1.0);
    d_path2d_init(&curve);
    d_path2d_move_to(&curve,
                     200.0,
                     60.0);
    d_path2d_cubic_to(&curve,
                      240.0,
                      60.0,
                      240.0,
                      140.0,
                      300.0,
                      140.0);
    d_scene2d_path(&scene,
                   &curve)->stroke = d_scene2d_stroke_of(
                                         d_tests_scene2d_paint(BLUE),
                                         1.5);
    d_path2d_clear(&curve);
    d_path2d_move_to(&curve,
                     8.0,
                     144.0);

    for (uint32_t at = 2u; at < 12u; ++at)
    {
        d_path2d_line_to(&curve,
                         8.0 * (double)at,
                         144.0 + (((at % 2u) == 0u) ? -1e-12 : 1e-12));
    }

    d_scene2d_path(&scene,
                   &curve)->stroke = d_scene2d_stroke_of(
                                         d_tests_scene2d_paint(BLUE),
                                         1.0);
    d_path2d_release(&curve);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));

    for (uint32_t at = 2u; at < 11u; ++at)
    {
        D_TEST_EXPECT( (d_cells2d_at(&cells,
                                     at,
                                     9u)->code == 0x2500u) &&
                       (d_cells2d_at(&cells,
                                     at,
                                     8u)->code == 0u) );
    }

    D_TEST_EXPECT(d_cells2d_at(&cells,
                               5u,
                               2u)->code == 0x2500u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               12u,
                               5u)->code == 0x2502u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               12u,
                               2u)->code == 0x253Cu);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               22u,
                               2u)->code == 0x2502u);
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              22u,
                                                              2u)->ink,
                                                 BLUE));

    const uint32_t code = d_cells2d_at(&cells,
                                       25u,
                                       3u)->code;

    D_TEST_EXPECT( (code > 0x2800u) &&
                   (code <= 0x28FFu) );
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              25u,
                                                              3u)->ink,
                                                 BLUE));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_over
  - a box hides the words and the lines under it, and words go over both
  - nothing in a group is drawn past what it is held to
*/
bool
d_tests_scene2d_cells_over(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  2.0,
                                  "under",
                                  D_SCENE2D_ANCHOR_START);
    d_scene2d_line(&scene,
                   0.0,
                   72.0,
                   320.0,
                   72.0)->stroke    = d_scene2d_stroke_of(
                                          d_tests_scene2d_paint(RED),
                                          1.0);
    d_scene2d_rect(&scene,
                   0.0,
                   32.0,
                   160.0,
                   48.0,
                   0.0)->fill = d_tests_scene2d_paint(BLUE);
    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  3.0,
                                  "over",
                                  D_SCENE2D_ANCHOR_START);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                2u,
                                                "     "));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                3u,
                                                "over"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                4u,
                                                "     "));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               30u,
                               4u)->code == 0x2500u);
    d_internal_tests_scene2d_begin(&scene);
    d_scene2d_clip(d_scene2d_begin(&scene,
                                   0u,
                                   80.0,
                                   32.0),
                   40.0,
                   32.0,
                   0.0);
    d_scene2d_rect(&scene,
                   -80.0,
                   -80.0,
                   400.0,
                   400.0,
                   0.0)->fill = d_tests_scene2d_paint(RED);
    d_scene2d_end(&scene);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              10u,
                                                              2u)->paper,
                                                 RED));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              14u,
                                                              3u)->paper,
                                                 RED));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              15u,
                                                              3u)->paper,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              10u,
                                                              1u)->paper,
                                                 PAPER));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_words
  - a word stands at whichever end its anchor is, a space each side of it
  - letters half as wide as a cell take more room than they have: the next word
    goes along, or this one is cut with an ellipsis
  - a character two cells wide has both
  - words, a mark and a box farther off than any number of cells are not drawn,
    and what is on the paper is
*/
bool
d_tests_scene2d_cells_words(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    static const double NARROW[6][2] =
        { { 2.0, 4.0 }, { 12.0, 4.0 }, { 26.0, 5.0 }, { 32.0, 5.0 },
          { 2.0, 6.0 }, { 8.0, 6.0 } };
    static const double OFF[4]       = { 1e300, -1e300, 1e12, -1e12 };

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  0.0,
                                  "start",
                                  D_SCENE2D_ANCHOR_START);
    d_internal_tests_scene2d_word(&scene,
                                  20.0,
                                  1.0,
                                  "end",
                                  D_SCENE2D_ANCHOR_END);
    d_internal_tests_scene2d_word(&scene,
                                  20.0,
                                  2.0,
                                  "half",
                                  D_SCENE2D_ANCHOR_MIDDLE);

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        struct dj_scene2d_item* const word = d_internal_tests_scene2d_word(
            &scene,
            NARROW[at][0],
            NARROW[at][1],
            ((at % 2u) == 0u) ? "Roughness" : "0.500",
            D_SCENE2D_ANCHOR_START);

        word->em     = 6.5;
        word->weight = (at == 1u) ? 700 : 400;
    }

    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  7.0,
                                  "a\xE6\xBC\xA2" "b",
                                  D_SCENE2D_ANCHOR_START);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                1u,
                                                0u,
                                                " start "));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                17u,
                                                1u,
                                                "end"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                18u,
                                                2u,
                                                "half"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                4u,
                                                "Roughness 0.500"));
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                12u,
                                4u)->flags & D_CELLS2D_BOLD) != 0u);
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                2u,
                                4u)->flags & D_CELLS2D_BOLD) == 0u);

    // cut before the next; where there is room after the next, that goes along
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                26u,
                                                5u,
                                                "Roug"));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               30u,
                               5u)->code == 0x2026u);
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                31u,
                                                5u,
                                                " 0.500"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                6u,
                                                "Roughness 0.500"));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               3u,
                               7u)->code == 0x6F22u);
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                3u,
                                7u)->flags & D_CELLS2D_WIDE) != 0u);
    D_TEST_EXPECT((d_cells2d_at(&cells,
                                4u,
                                7u)->flags & D_CELLS2D_AFTER) != 0u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               5u,
                               7u)->code == (uint32_t)'b');

    d_internal_tests_scene2d_begin(&scene);

    for (uint32_t at = 0u; at < 12u; ++at)
    {
        d_internal_tests_scene2d_word(&scene,
                                      OFF[at % 4u],
                                      3.0,
                                      "off",
                                      (enum dj_scene2d_anchor)(at / 4u));
        d_scene2d_circle(&scene,
                         OFF[at % 4u],
                         50.0,
                         4.0)->fill = d_tests_scene2d_paint(RED);
        d_scene2d_rect(&scene,
                       OFF[at % 4u],
                       50.0,
                       80.0,
                       40.0,
                       0.0)->fill = d_tests_scene2d_paint(RED);
    }

    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  3.0,
                                  "here",
                                  D_SCENE2D_ANCHOR_START);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                0u,
                                                3u,
                                                "  here                        "
                                                "          "));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_ways
  - a number is whole, and its name has what that leaves
  - the lower of two lines goes a row down, with all that stand on it
  - the upper goes up where the lower has other paper under it
*/
bool
d_tests_scene2d_cells_ways(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    d_internal_tests_scene2d_word(&scene,
                                  2.0,
                                  0.0,
                                  "Roughness",
                                  D_SCENE2D_ANCHOR_START)->em = 9.0;
    d_internal_tests_scene2d_word(&scene,
                                  12.0,
                                  0.0,
                                  "0.500",
                                  D_SCENE2D_ANCHOR_END)->em = 6.5;
    d_internal_tests_scene2d_word(&scene,
                                  5.0,
                                  2.0,
                                  "450",
                                  D_SCENE2D_ANCHOR_END);
    d_internal_tests_scene2d_word(&scene,
                                  5.0,
                                  2.3,
                                  "300",
                                  D_SCENE2D_ANCHOR_MIDDLE);
    d_internal_tests_scene2d_word(&scene,
                                  12.0,
                                  2.3,
                                  "400",
                                  D_SCENE2D_ANCHOR_MIDDLE);
    d_scene2d_rect(&scene,
                   0.0,
                   112.0,
                   320.0,
                   16.0,
                   0.0)->fill = d_tests_scene2d_paint(BLUE);
    d_internal_tests_scene2d_word(&scene,
                                  5.0,
                                  6.0,
                                  "750",
                                  D_SCENE2D_ANCHOR_END);
    d_internal_tests_scene2d_word(&scene,
                                  5.0,
                                  6.3,
                                  "600",
                                  D_SCENE2D_ANCHOR_MIDDLE);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                0u,
                                                "Rou"));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               5u,
                               0u)->code == 0x2026u);
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                6u,
                                                0u,
                                                " 0.500 "));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                2u,
                                                "450   "));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                3u,
                                                "  300    400"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                5u,
                                                "750"));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                2u,
                                                6u,
                                                "  600"));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_part
  - a line stays where less than half of its cell is papered over
  - of two boxes that meet in a cell each has its part, and what neither covers
    is as it was
*/
bool
d_tests_scene2d_cells_part(void)
{
    struct dj_scene2d scene;  // filled before it is read
    struct dj_cells2d cells;

    d_cells2d_init(&cells);
    d_internal_tests_scene2d_begin(&scene);
    d_scene2d_line(&scene,
                   0.0,
                   72.0,
                   320.0,
                   72.0)->stroke = d_scene2d_stroke_of(
                                       d_tests_scene2d_paint(RED),
                                       1.0);

    // two sixteenths of the line's row; then more than half of it
    d_scene2d_rect(&scene,
                   80.0,
                   50.0,
                   80.0,
                   16.0,
                   0.0)->fill  = d_tests_scene2d_paint(PAPER);
    d_scene2d_rect(&scene,
                   200.0,
                   56.0,
                   80.0,
                   20.0,
                   0.0)->fill = d_tests_scene2d_paint(PAPER);
    d_scene2d_rect(&scene,
                   84.8,
                   128.0,
                   84.0,
                   4.0,
                   0.0)->fill  = d_tests_scene2d_paint(RED);
    d_scene2d_rect(&scene,
                   169.6,
                   128.0,
                   80.0,
                   4.0,
                   0.0)->fill = d_tests_scene2d_paint(BLUE);
    D_TEST_REQUIRE(d_internal_tests_scene2d_cells(&scene,
                                                  &cells));
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               8u,
                               4u)->code == 0x2500u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               12u,
                               4u)->code == 0x2500u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               30u,
                               4u)->code != 0x2500u);
    D_TEST_EXPECT(d_cells2d_at(&cells,
                               38u,
                               4u)->code == 0x2500u);
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              20u,
                                                              8u)->paper,
                                                 RED));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              21u,
                                                              8u)->paper,
                                                 BLUE));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              20u,
                                                              8u)->ink,
                                                 PAPER));
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              21u,
                                                              8u)->ink,
                                                 PAPER));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_colors
  - each is the nearest by its distance, of all there are
*/
bool
d_tests_scene2d_cells_colors(void)
{
    // a colour, and its number of 256 and of 16
    static const uint32_t COLORS[8][3] =
        { { 0xFF0000u, 196u, 9u }, { 0x000000u, 16u, 0u },
          { 0xFFFFFFu, 231u, 15u }, { 0x808080u, 244u, 8u },
          { 0x5F87AFu, 67u, 8u }, { 0x121212u, 233u, 0u },
          { 0xE4E4E4u, 254u, 7u }, { 0xFE0202u, 196u, 9u } };

    for (uint32_t at = 0u; at < 8u; ++at)
    {
        const struct dj_color_rgba_u8 color =
            d_color_rgba_u8_from_rgb_hex(COLORS[at][0]);

        D_TEST_EXPECT(d_cells2d_color_256(color) == COLORS[at][1]);
        D_TEST_EXPECT(d_cells2d_color_16(color) == COLORS[at][2]);
    }

    return true;
}

/*
d_tests_scene2d_cells_written
  - with only what ASCII has, a cell is a byte, and what is filled is a pattern;
    a cell alone says as much
  - colours are said where they change, and ended with each row
  - without the scene's own colour, the terminal's shows
*/
bool
d_tests_scene2d_cells_written(void)
{
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_cells2d                   cells;
    struct dj_cells2d_options           how;

    d_cells2d_init(&cells);
    d_cells2d_options_init(&how);
    d_internal_tests_scene2d_begin(&scene);
    d_scene2d_set_view(&scene,
                       0.0,
                       0.0,
                       ACROSS * 8.0,
                       DOWN * 2.0);
    d_scene2d_rect(&scene,
                   0.0,
                   16.0,
                   24.0,
                   16.0,
                   0.0)->fill = d_tests_scene2d_paint(INK);
    d_internal_tests_scene2d_word(&scene,
                                  1.0,
                                  0.0,
                                  "Hi",
                                  D_SCENE2D_ANCHOR_START);
    d_scene2d_line(&scene,
                   32.0,
                   24.0,
                   63.0,
                   24.0)->stroke = d_scene2d_stroke_of(
                                       d_tests_scene2d_paint(INK),
                                       1.0);
    how.columns                                            = 8u;
    how.colors                                             = D_CELLS2D_MONO;
    how.ascii                                              = true;
    D_TEST_EXPECT(!d_scene2d_draw_cells(&cells,
                                        &scene,
                                        &how));
    D_TEST_EXPECT(d_scene2d_finish(&scene));
    D_TEST_REQUIRE(d_scene2d_draw_cells(&cells,
                                        &scene,
                                        &how));
    D_TEST_EXPECT(d_cells2d_write(&cells,
                                  &how,
                                  d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strcmp(text.text,
                         " Hi     \n### ----\n") == 0);
    D_TEST_EXPECT( (d_cells2d_plain(&cells,
                                    d_cells2d_at(&cells,
                                                 1u,
                                                 0u),
                                    true) == (uint32_t)'H')  &&
                   (d_cells2d_plain(&cells,
                                    d_cells2d_at(&cells,
                                                 0u,
                                                 1u),
                                    true) == (uint32_t)'#')  &&
                   (d_cells2d_plain(&cells,
                                    d_cells2d_at(&cells,
                                                 0u,
                                                 1u),
                                    false) == 0x2588u)       &&
                   (d_cells2d_plain(&cells,
                                    d_cells2d_at(&cells,
                                                 7u,
                                                 0u),
                                    true) == (uint32_t)' ') );
    how.colors = D_CELLS2D_256;
    D_TEST_EXPECT(d_cells2d_write(&cells,
                                  &how,
                                  d_tests_scene2d_sink(&text)));

    // the paper, then the word in its ink on it, and an end to each row
    D_TEST_EXPECT(strncmp(text.text,
                          "\x1b[0;38;5;233;48;5;233m ",
                          23u) == 0);
    D_TEST_EXPECT(strstr(text.text,
                         "\x1b[0;38;5;255;48;5;233mHi") != NULL);
    D_TEST_EXPECT(d_tests_scene2d_occurs(text.text,
                                         "\x1b[0m\n") == 2u);
    how.colors     = D_CELLS2D_FULL;
    how.background = false;
    D_TEST_EXPECT(d_cells2d_write(&cells,
                                  &how,
                                  d_tests_scene2d_sink(&text)));
    D_TEST_EXPECT(strstr(text.text,
                         "\x1b[0;38;2;238;238;238mHi") != NULL);
    D_TEST_EXPECT(strstr(text.text,
                         "48;2;238;238;238m") != NULL);
    D_TEST_EXPECT(strstr(text.text,
                         "48;2;16;16;16") == NULL);

    // a line about what the keys are on
    d_cells2d_outline(&cells,
                      d_rect2d_make(16.0,
                                    16.0,
                                    8.0,
                                    8.0),
                      d_color_rgba_u8_from_rgb_hex(RED),
                      false);
    D_TEST_EXPECT( (d_cells2d_at(&cells,
                                 1u,
                                 0u)->code == 0x250Fu) &&
                   (d_cells2d_at(&cells,
                                 1u,
                                 1u)->code == 0x2503u) );
    d_cells2d_release(&cells);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_cells_put
  - a grid is as large as asked, each cell empty on the paper
  - a text goes in from any column, what is out of sight left out, and says
    where it ended
*/
bool
d_tests_scene2d_cells_put(void)
{
    struct dj_cells2d             cells;  // filled before it is read
    const struct dj_color_rgba_u8 ink = d_color_rgba_u8_from_rgb_hex(INK);

    d_cells2d_init(&cells);
    D_TEST_REQUIRE(d_cells2d_open(&cells,
                                  6u,
                                  2u,
                                  d_color_rgba_u8_from_rgb_hex(PAPER)));
    D_TEST_EXPECT( (cells.columns == 6u)  &&
                   (cells.rows == 2u)     &&
                   (d_cells2d_at(&cells,
                                 5u,
                                 1u)->code == 0u) );
    D_TEST_EXPECT(d_internal_tests_scene2d_color(d_cells2d_at(&cells,
                                                              5u,
                                                              1u)->paper,
                                                 PAPER));
    D_TEST_EXPECT(d_cells2d_put_text(&cells,
                                     4,
                                     0,
                                     "abcd",
                                     4u,
                                     ink,
                                     D_CELLS2D_BOLD) == 6);
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                0u,
                                                0u,
                                                "    ab"));
    D_TEST_EXPECT( (d_cells2d_at(&cells,
                                 4u,
                                 0u)->flags & D_CELLS2D_BOLD) != 0u );
    D_TEST_EXPECT(d_cells2d_put_text(&cells,
                                     -2,
                                     1,
                                     "abcd",
                                     4u,
                                     ink,
                                     0u) == 2);
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                0u,
                                                1u,
                                                "cd    "));

    // a row that is not there
    D_TEST_EXPECT(d_cells2d_put_text(&cells,
                                     0,
                                     7,
                                     "abcd",
                                     4u,
                                     ink,
                                     0u) == 4);
    D_TEST_EXPECT(d_cells2d_open(&cells,
                                 3u,
                                 1u,
                                 d_color_rgba_u8_from_rgb_hex(PAPER)));
    D_TEST_EXPECT(d_internal_tests_scene2d_says(&cells,
                                                0u,
                                                0u,
                                                "   "));
    d_cells2d_release(&cells);

    return true;
}

/*
d_tests_scene2d_cells_every
  - whatever the size, the colours and the characters, it is drawn and written,
    and the grid is as wide as asked
  - a camera that is very near, or very far, shows what it shows
  - with only what ASCII has, no byte is above it
*/
bool
d_tests_scene2d_cells_every(void)
{
    static const uint32_t               SIZES[5][2] =
        { { 1u, 1u }, { 3u, 2u }, { 80u, 24u }, { 33u, 0u }, { 190u, 60u } };
    static struct dj_tests_scene2d_text text;
    struct dj_scene2d                   scene;  // filled before they are read
    struct dj_cells2d                   cells;
    struct dj_cells2d_options           how;
    bool                                whole       = true;

    D_TEST_REQUIRE(d_tests_scene2d_every(&scene));
    d_cells2d_init(&cells);

    for (uint32_t at = 0u; at < 40u; ++at)
    {
        d_cells2d_options_init(&how);
        how.columns    = SIZES[at % 5u][0];
        how.rows       = SIZES[at % 5u][1];
        how.colors     = (enum dj_cells2d_colors)((at / 5u) % 4u);
        how.ascii      = ((at / 20u) == 1u);
        how.background = ((at % 3u) != 0u);
        whole          = ( (whole)                                         &&
                           (d_scene2d_draw_cells(&cells,
                                                 &scene,
                                                 &how))                    &&
                           (d_cells2d_write(&cells,
                                            &how,
                                            d_tests_scene2d_sink(&text)))  &&
                           (cells.columns == how.columns) );
        whole          = ( (whole) &&
                           (d_tests_scene2d_occurs(text.text,
                                                   "\n") == cells.rows) );

        for (size_t each = 0u; ( (how.ascii) &&
                                 (each < text.size) ); ++each)
        {
            whole = ( (whole) &&
                      ((unsigned char)text.text[each] < 0x80u) );
        }

        // very near, and to one side
        struct dj_camera2d camera = cells.camera;

        d_camera2d_zoom(&camera,
                        (at % 2u == 0u) ? 900.0 : 0.002,
                        (double)(at % 7u),
                        (double)(at % 5u));
        how.camera = &camera;
        whole      = ( (whole) &&
                       (d_scene2d_draw_cells(&cells,
                                             &scene,
                                             &how)) );
    }

    D_TEST_EXPECT(whole);
    d_cells2d_release(&cells);
    d_scene2d_release(&scene);

    return true;
}

/*
d_tests_scene2d_cells_place
  - the grid keeps the camera it was drawn with, so a cell is found in the scene
    again
*/
bool
d_tests_scene2d_cells_place(void)
{
    struct dj_scene2d         scene;  // filled before they are read
    struct dj_cells2d         cells;
    struct dj_cells2d_options how;

    d_cells2d_init(&cells);
    d_cells2d_options_init(&how);
    how.columns = 40u;
    d_internal_tests_scene2d_begin(&scene);

    struct dj_scene2d_item* const box = d_scene2d_rect(&scene,
                                                       80.0,
                                                       32.0,
                                                       80.0,
                                                       32.0,
                                                       0.0);

    box->fill = d_tests_scene2d_paint(RED);
    box->ref  = 1u;
    box->hit  = true;
    D_TEST_EXPECT( (d_scene2d_finish(&scene)) &&
                   (d_scene2d_draw_cells(&cells,
                                         &scene,
                                         &how)) );

    const struct dj_point2d in  = d_camera2d_from_window(&cells.camera,
                                                         15.5,
                                                         2.5);
    const struct dj_point2d out = d_camera2d_from_window(&cells.camera,
                                                         25.5,
                                                         2.5);

    D_TEST_EXPECT(d_scene2d_hit(&scene,
                                in.x,
                                in.y) == &scene.items[1]);
    D_TEST_EXPECT(d_scene2d_hit(&scene,
                                out.x,
                                out.y) == NULL);
    d_cells2d_release(&cells);
    d_scene2d_release(&scene);

    return true;
}

/**
 * @brief Sets a variable of the environment, or takes it away.
 *
 * @param[in] _name   its name.
 * @param[in] _value  its value; NULL for none.
 */
static
void
d_internal_tests_scene2d_environment(
    const char* _name,
    const char* _value
)
{
    if (_value)
    {
        (void)d_setenv(_name,
                       _value);
    }
    else
    {
        (void)d_unsetenv(_name);
    }

    return;
}

/*
d_tests_scene2d_cells_terminal
  - the characters are those of the locale: LC_ALL before LC_CTYPE before LANG
  - the colours are all where COLORTERM says so, 256 where TERM does, and none
    where NO_COLOR or a dumb terminal asks for none
  - the environment is left as it was found
*/
bool
d_tests_scene2d_cells_terminal(void)
{
    static const char* const NAMES[6] =
        { "LC_ALL", "LC_CTYPE", "LANG", "COLORTERM", "TERM", "NO_COLOR" };
    static const char* const VALUES[6][6] =
    {
        { NULL, NULL, "en_US.UTF-8", "truecolor", "xterm-256color", NULL },
        { "C", "en_US.UTF-8", "en_US.UTF-8", NULL, "xterm-256color", NULL },
        { NULL, "fr_FR.utf8", "C", NULL, "xterm", NULL },
        { NULL, NULL, NULL, "24bit", "dumb", NULL },
        { NULL, NULL, "en_US.UTF-8", "truecolor", "xterm", "1" },
        { "", "", "de_DE.UTF-8", NULL, NULL, NULL }
    };
    static const enum dj_cells2d_colors COLORS[6] =
        { D_CELLS2D_FULL, D_CELLS2D_256, D_CELLS2D_16, D_CELLS2D_MONO,
          D_CELLS2D_MONO, D_CELLS2D_16 };
    static const bool                   ASCII[6] =
        { false, true, false, true, false, false };
    char*                               was[6] =
        { NULL, NULL, NULL, NULL, NULL, NULL };

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        (void)d_getenv_dup(NAMES[at],
                           &was[at]);
    }

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        struct dj_cells2d_options options;  // filled before it is read

        for (uint32_t at = 0u; at < 6u; ++at)
        {
            d_internal_tests_scene2d_environment(NAMES[at],
                                                 VALUES[each][at]);
        }

        d_cells2d_options_init(&options);
        d_cells2d_options_of_terminal(&options);
        D_TEST_EXPECT(options.colors == COLORS[each]);
        D_TEST_EXPECT(options.ascii == ASCII[each]);
    }

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        d_internal_tests_scene2d_environment(NAMES[at],
                                             was[at]);
        free(was[at]);
    }

    return true;
}
