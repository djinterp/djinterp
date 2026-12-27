/*******************************************************************************
* djinterp [render]                                              scene2d_tests.h
*
* The suite for the render module's scenes, in DTest's C face
* (modules/test/c/test_suite.h): items in groups, drawn as pixels, as SVG and in
* a terminal's cells; and what a picture is made from: scales, axes, looks,
* captions, room for labels, cameras, widths of text, and shapes.
*   A scene with something of everything a scene may have (1.1.6) is drawn by
* each, and what is worked out cleverly there is held to what is plain: a
* camera's picture to the whole one's pixels, an item drawn alone to the item in
* its scene, and a document to the names it says it has.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/scene2d_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Shared
         1.  D_TESTS_SCENE2D_TEXT_MOST
         2.  dj_tests_scene2d_text
         3.  d_tests_scene2d_sink
         4.  d_tests_scene2d_occurs
         5.  d_tests_scene2d_paint
         6.  d_tests_scene2d_every
2.  TESTS
    -----
    1.  Making and reading one (scene2d_tests_made.c)
    2.  Drawing one as pixels (scene2d_tests_draw.c)
    3.  Writing one as SVG (scene2d_tests_svg.c)
    4.  Drawing one in a terminal (scene2d_tests_cells.c)
    5.  What a picture is made from (scene2d_tests_parts.c)
    6.  Axes, and the words about a picture (scene2d_tests_axes.c)
    7.  Things and the lines between them (scene2d_tests_diagram.c)
    8.  Nodes with sockets (scene2d_tests_nodes.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_scene2d_spec
*/

#ifndef DJINTERP_TESTS_C_RENDER_SCENE2D_TESTS_H
#define DJINTERP_TESTS_C_RENDER_SCENE2D_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_SCENE2D_TEXT_MOST
//   constant: the most a text below holds.
#define D_TESTS_SCENE2D_TEXT_MOST 262144u

// 1.1.2
// dj_tests_scene2d_text
//   struct: a text a sink fills, terminated.
struct dj_tests_scene2d_text
{
    char   text[D_TESTS_SCENE2D_TEXT_MOST + 1u];
    size_t size;
};

// 1.1.3
/**
 * @brief Empties a text, for a sink to fill.
 *
 * @param[out] _text  the text.
 * @return the sink.
 */
struct dj_pack_sink
d_tests_scene2d_sink(
    struct dj_tests_scene2d_text* _text
);

// 1.1.4
/**
 * @brief How often a text is in another.
 *
 * @param[in] _text  the text.
 * @param[in] _part  what is looked for.
 * @return how often.
 */
size_t
d_tests_scene2d_occurs(
    const char* _text,
    const char* _part
);

// 1.1.5
/**
 * @brief An opaque paint, by its colour's number.
 *
 * @param[in] _rgb  the number.
 * @return the paint, with no token.
 */
struct dj_scene2d_paint
d_tests_scene2d_paint(
    uint32_t _rgb
);

// 1.1.6
/**
 * @brief Makes a scene with something of everything a scene may have: gradients
 *        along a line and out from a point, corners each its own, a hole, clear
 *        groups and clear shapes, a box within a box, both turned, dashes, ends
 *        and joins, a picture of pixels, shadows and words.
 *
 * @param[out] _scene  the scene, finished, for d_scene2d_release.
 * @return true, or false without memory.
 */
bool
d_tests_scene2d_every(
    struct dj_scene2d* _scene
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Making and reading one (scene2d_tests_made.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests items and the groups they are in.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_groups(void);

/**
 * @brief Tests what a scene is called, and its texts.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_words(void);

/**
 * @brief Tests a copy, and a scene made again.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_copy(void);

/**
 * @brief Tests a scene read from its beginning to its end.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_walk(void);

/**
 * @brief Tests what is under a place.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_hit(void);

/**
 * @brief Tests the boxes things are in.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_made_box(void);

// 2.2    Drawing one as pixels (scene2d_tests_draw.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests what is where, and its colour.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_draw_color(void);

/**
 * @brief Tests a part of a scene.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_draw_camera(void);

/**
 * @brief Tests one item of a scene.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_draw_item(void);

/**
 * @brief Tests words, and how wide they are.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_draw_words(void);

/**
 * @brief Tests a file of them.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_draw_file(void);

// 2.3    Writing one as SVG (scene2d_tests_svg.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a document of everything.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_svg_whole(void);

/**
 * @brief Tests what its items say they show.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_svg_names(void);

/**
 * @brief Tests colours a page may change.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_svg_theme(void);

/**
 * @brief Tests each shape in its own element.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_svg_shapes(void);

// 2.4    Drawing one in a terminal (scene2d_tests_cells.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests what is filled.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_filled(void);

/**
 * @brief Tests a box with an outline.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_outline(void);

/**
 * @brief Tests lines.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_lines(void);

/**
 * @brief Tests what is over what.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_over(void);

/**
 * @brief Tests words.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_words(void);

/**
 * @brief Tests two lines of words in one row.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_ways(void);

/**
 * @brief Tests paper over part of a cell.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_part(void);

/**
 * @brief Tests colours, to the nearest a terminal has.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_colors(void);

/**
 * @brief Tests what is written.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_written(void);

/**
 * @brief Tests a text put in cells by hand.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_put(void);

/**
 * @brief Tests a scene of everything, in terminals of every size and kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_every(void);

/**
 * @brief Tests a cell is a place in the scene.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_place(void);

/**
 * @brief Tests what the environment says of a terminal.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_cells_terminal(void);

// 2.5    What a picture is made from (scene2d_tests_parts.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests ends and steps a person would choose.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_scale_linear(void);

/**
 * @brief Tests one number, none, and what has no halves.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_scale_ends(void);

/**
 * @brief Tests powers of ten, and rooms for things.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_scale_kinds(void);

/**
 * @brief Tests how wide a text is.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_text_width(void);

/**
 * @brief Tests the colours of a picture.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_palette(void);

/**
 * @brief Tests colours of one's own.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_palette_own(void);

/**
 * @brief Tests room for words.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_labels(void);

/**
 * @brief Tests a part of a plane in a window.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_camera(void);

/**
 * @brief Tests lines through points, and from one place to another.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_shapes_lines(void);

/**
 * @brief Tests outlines of rings, arrows and points.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_shapes_outlines(void);

/**
 * @brief Tests the symbols that tell points apart.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_shapes_symbols(void);

// 2.6    Axes, and the words about a picture (scene2d_tests_axes.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a picture begun.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_open(void);

/**
 * @brief Tests titles, keys, a range and names.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_captions(void);

/**
 * @brief Tests words beside a thing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_labels_beside(void);

/**
 * @brief Tests axes about a plot.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_lay(void);

/**
 * @brief Tests names under a plot.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_names(void);

/**
 * @brief Tests numbers at the ends of an axis.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_ends(void);

/**
 * @brief Tests what is written along an axis.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_numbers(void);

/**
 * @brief Tests ticks of a program's own.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_axes_ticks(void);

// 2.7    Things and the lines between them (scene2d_tests_diagram.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests every layout, line and shape.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_layouts(void);

/**
 * @brief Tests the way it runs.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_ways(void);

/**
 * @brief Tests a line goes round what stands on it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_round(void);

/**
 * @brief Tests words where nothing is under them.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_words(void);

/**
 * @brief Tests a dot's words, off its own lines.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_dots(void);

/**
 * @brief Tests what a program says of it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_choices(void);

/**
 * @brief Tests a scene of it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_diagram_draw(void);

// 2.8    Nodes with sockets (scene2d_tests_nodes.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests how large nodes are, and where their rows and sockets are.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_measured(void);

/**
 * @brief Tests where links begin and end.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_ends(void);

/**
 * @brief Tests nodes in columns.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_tidied(void);

/**
 * @brief Tests nodes in circles, and between them.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_circles(void);

/**
 * @brief Tests nodes in a graph's layouts.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_arranged(void);

/**
 * @brief Tests graphs of any kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_any(void);

/**
 * @brief Tests the frame about some nodes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_framed(void);

/**
 * @brief Tests what nodes are coloured with.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_looked(void);

/**
 * @brief Tests what is drawn of nodes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_drawn(void);

/**
 * @brief Tests nodes as their names alone.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_pilled(void);

/**
 * @brief Tests the canvas and its grid.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_canvas(void);

/**
 * @brief Tests the picture nodes make.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_scene2d_nodes_seen(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_scene2d_made_rows
//   constant: the made block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_made_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_made_groups,
                "items know their group and where it ends; what is added "
                "after an item leaves it alone"),
    D_TEST_CASE(d_tests_scene2d_made_words,
                "its title, its letters, and texts cut to a width"),
    D_TEST_CASE(d_tests_scene2d_made_copy,
                "a copy has everything of its own; an emptied scene keeps "
                "its memory"),
    D_TEST_CASE(d_tests_scene2d_made_walk,
                "each item in its order, with where it is and how clear it "
                "is"),
    D_TEST_CASE(d_tests_scene2d_made_hit,
                "the frontmost thing a pointer can pick, by its shape and "
                "not its box"),
    D_TEST_CASE(d_tests_scene2d_made_box,
                "the box of all of it, and outlines")
};

// dj_internal_tests_scene2d_draw_rows
//   constant: the draw block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_draw_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_draw_color,
                "colours, clear ones, and what a group holds"),
    D_TEST_CASE(d_tests_scene2d_draw_camera,
                "a camera's picture of a part is that part of the whole one"),
    D_TEST_CASE(d_tests_scene2d_draw_item,
                "an item drawn alone, and where it may be painted"),
    D_TEST_CASE(d_tests_scene2d_draw_words,
                "words as wide as the scene was laid out for, whatever "
                "their letters are"),
    D_TEST_CASE(d_tests_scene2d_draw_file,
                "a PNG file, and scenes that have no picture")
};

// dj_internal_tests_scene2d_svg_rows
//   constant: the svg block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_svg_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_svg_whole,
                "a document whose every reference is there, and whose every "
                "element ends"),
    D_TEST_CASE(d_tests_scene2d_svg_names,
                "what an item shows, by the program's names or by its "
                "number"),
    D_TEST_CASE(d_tests_scene2d_svg_theme,
                "a token as a variable of the page's, with the colour to "
                "fall back on"),
    D_TEST_CASE(d_tests_scene2d_svg_shapes,
                "boxes, circles, lines, paths and words")
};

// dj_internal_tests_scene2d_cells_rows
//   constant: the cells block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_cells_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_cells_filled,
                "boxes to an eighth of a cell, and dots"),
    D_TEST_CASE(d_tests_scene2d_cells_outline,
                "a line about a box, its corners round, and words in it"),
    D_TEST_CASE(d_tests_scene2d_cells_lines,
                "lines along the cells and across them, and curves"),
    D_TEST_CASE(d_tests_scene2d_cells_over,
                "what is drawn later is over what was, and a group holds "
                "what is in it"),
    D_TEST_CASE(d_tests_scene2d_cells_words,
                "words at their anchors, and how they make room for others"),
    D_TEST_CASE(d_tests_scene2d_cells_ways,
                "words in each other's way, each still read"),
    D_TEST_CASE(d_tests_scene2d_cells_part,
                "a little paper hides no line, and two that meet in a cell "
                "share it"),
    D_TEST_CASE(d_tests_scene2d_cells_colors,
                "the nearest of the 256 colours most terminals have, and of "
                "the 16 any has"),
    D_TEST_CASE(d_tests_scene2d_cells_written,
                "what is written for a terminal without colours, with 256, "
                "and with them all"),
    D_TEST_CASE(d_tests_scene2d_cells_put,
                "a grid without a scene, for a program's own words"),
    D_TEST_CASE(d_tests_scene2d_cells_every,
                "a scene of everything, in terminals of every size and "
                "kind, near and far"),
    D_TEST_CASE(d_tests_scene2d_cells_place,
                "what a mouse at a cell is on"),
    D_TEST_CASE(d_tests_scene2d_cells_terminal,
                "colours and characters, by the names every terminal "
                "program goes by")
};

// dj_internal_tests_scene2d_parts_rows
//   constant: the parts block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_parts_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_scale_linear,
                "linear scales over four thousand pairs of numbers, from a "
                "millionth to a million"),
    D_TEST_CASE(d_tests_scene2d_scale_ends,
                "scales over one number, over none, held to a range, and of "
                "whole numbers alone"),
    D_TEST_CASE(d_tests_scene2d_scale_kinds,
                "logarithmic scales, and bands"),
    D_TEST_CASE(d_tests_scene2d_text_width,
                "widths of text, what of one fits, and where one is best "
                "broken"),
    D_TEST_CASE(d_tests_scene2d_palette,
                "colours that go with a paper, light or dark"),
    D_TEST_CASE(d_tests_scene2d_palette_own,
                "amounts between two colours that are given, and the paints "
                "of a look"),
    D_TEST_CASE(d_tests_scene2d_labels,
                "boxes that lie over none before them"),
    D_TEST_CASE(d_tests_scene2d_camera,
                "what a window shows, moved, made larger, and in cells that "
                "are not square"),
    D_TEST_CASE(d_tests_scene2d_shapes_lines,
                "lines that go through every point, and never past them"),
    D_TEST_CASE(d_tests_scene2d_shapes_outlines,
                "parts of a ring, the barbs of an arrow, and a band about "
                "points"),
    D_TEST_CASE(d_tests_scene2d_shapes_symbols,
                "eight symbols, each as large as another")
};

// dj_internal_tests_scene2d_axes_rows
//   constant: the axes block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_axes_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_axes_open,
                "its title, its font and its paper"),
    D_TEST_CASE(d_tests_scene2d_axes_captions,
                "the words over a picture, measured first and then drawn as "
                "high"),
    D_TEST_CASE(d_tests_scene2d_labels_beside,
                "a dot in the middle of a room, at its sides, with a line "
                "through it and with things all about it"),
    D_TEST_CASE(d_tests_scene2d_axes_lay,
                "two axes laid out about a plot, their words in no other's "
                "way"),
    D_TEST_CASE(d_tests_scene2d_axes_names,
                "three to forty names, short and long, none of them to be "
                "left out and some, in pictures of every width, and places "
                "that have no names"),
    D_TEST_CASE(d_tests_scene2d_axes_ends,
                "numbers under a plot, of one digit and of thirteen, in "
                "pictures of every width, with paper about them and without"),
    D_TEST_CASE(d_tests_scene2d_axes_numbers,
                "numbers in thousands, in full, and as parts of a hundred"),
    D_TEST_CASE(d_tests_scene2d_axes_ticks,
                "ticks where a program has them, and its words at each")
};

// dj_internal_tests_scene2d_diagram_rows
//   constant: the diagram block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_diagram_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_diagram_layouts,
                "a diagram laid out in each of the six ways, with each of "
                "the three lines, as boxes and as dots"),
    D_TEST_CASE(d_tests_scene2d_diagram_ways,
                "layers and trees that run each of the four ways"),
    D_TEST_CASE(d_tests_scene2d_diagram_round,
                "a thing half way of a line: on it, near it on either side, "
                "and far"),
    D_TEST_CASE(d_tests_scene2d_diagram_words,
                "two hundred and forty diagrams at random, in every layout, "
                "with words on every line"),
    D_TEST_CASE(d_tests_scene2d_diagram_dots,
                "three lines that end at a dot, turned about it, and dots "
                "with no room for all of their words"),
    D_TEST_CASE(d_tests_scene2d_diagram_choices,
                "sizes, places and choices that are given"),
    D_TEST_CASE(d_tests_scene2d_diagram_draw,
                "a diagram drawn in one call, as boxes and as dots")
};

// dj_internal_tests_scene2d_nodes_rows
//   constant: the nodes block's rows.
static const struct dj_test_case_spec dj_internal_tests_scene2d_nodes_rows[] =
{
    D_TEST_CASE(d_tests_scene2d_nodes_measured,
                "the nodes of a small graph, measured"),
    D_TEST_CASE(d_tests_scene2d_nodes_ends,
                "the links of a small graph, its sockets as they are, all "
                "alike, shut and as pills"),
    D_TEST_CASE(d_tests_scene2d_nodes_tidied,
                "a small graph in columns, some of it placed by hand, on a "
                "grid and on none, and one that goes round about"),
    D_TEST_CASE(d_tests_scene2d_nodes_circles,
                "two circles, and a node between them that feeds much"),
    D_TEST_CASE(d_tests_scene2d_nodes_arranged,
                "a small graph in each of the six ways a graph is laid out, "
                "and in layers by its own options"),
    D_TEST_CASE(d_tests_scene2d_nodes_any,
                "600 graphs of up to twenty nodes, with rows and sockets of "
                "every kind, links round about and to themselves, words "
                "that are longer than their nodes, and sliders that are "
                "more than full"),
    D_TEST_CASE(d_tests_scene2d_nodes_framed,
                "a frame about two nodes of a graph, and one about none"),
    D_TEST_CASE(d_tests_scene2d_nodes_looked,
                "the look of nodes on white, on near black, and on papers "
                "of any colour"),
    D_TEST_CASE(d_tests_scene2d_nodes_drawn,
                "the scene of a small graph, item by item"),
    D_TEST_CASE(d_tests_scene2d_nodes_pilled,
                "a small graph whose nodes are pills"),
    D_TEST_CASE(d_tests_scene2d_nodes_canvas,
                "a canvas with lines, with dots and with nothing on it, "
                "near the middle and far from it"),
    D_TEST_CASE(d_tests_scene2d_nodes_seen,
                "a small graph drawn on pixels, its links straight, one of "
                "them from one colour to another")
};

// dj_internal_tests_scene2d_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_scene2d_blocks[] =
{
    { "made",
      "items, groups, copies, and what a scene answers",
      dj_internal_tests_scene2d_made_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_made_rows) },
    { "draw",
      "where everything is, in its colour",
      dj_internal_tests_scene2d_draw_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_draw_rows) },
    { "svg",
      "a document that holds everything, by its names",
      dj_internal_tests_scene2d_svg_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_svg_rows) },
    { "cells",
      "characters on colours",
      dj_internal_tests_scene2d_cells_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_cells_rows) },
    { "parts",
      "scales, widths, colours, labels, cameras and shapes",
      dj_internal_tests_scene2d_parts_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_parts_rows) },
    { "axes",
      "axes that lay themselves out, titles, keys and names",
      dj_internal_tests_scene2d_axes_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_axes_rows) },
    { "diagram",
      "where they go, how the lines go round them, and where there is room "
      "for words",
      dj_internal_tests_scene2d_diagram_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_diagram_rows) },
    { "nodes",
      "how large they are, where they go, where their links end, and what is "
      "drawn of them",
      dj_internal_tests_scene2d_nodes_rows,
      D_ARRAY_COUNT(dj_internal_tests_scene2d_nodes_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_scene2d_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_scene2d_module =
{
    "scene2d",
    "modules/render/c: scenes, what they are drawn as, and what they are "
    "drawn from",
    dj_internal_tests_scene2d_blocks,
    D_ARRAY_COUNT(dj_internal_tests_scene2d_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_scene2d_spec(void)
{
    return &dj_internal_tests_scene2d_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_RENDER_SCENE2D_TESTS_H
