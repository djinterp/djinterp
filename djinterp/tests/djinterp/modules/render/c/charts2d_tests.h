/*******************************************************************************
* djinterp [render]                                             charts2d_tests.h
*
* The suite for the render module's charts, in DTest's C face
* (modules/test/c/test_suite.h): the numbers and what is about them, bars,
* lines, dots, the parts of a whole, heat maps, and things that are tied to each
* other as arcs or as a table.
*   What is drawn is held to the numbers it is drawn of, by the scales its axes
* have: a bar is as long as its number, a line goes through every one of its
* own, and a cell is as dark as there is much.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/charts2d_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Shared
         1.  dj_tests_charts2d_role
         2.  D_TESTS_CHARTS2D_RUNS
         3.  D_TESTS_CHARTS2D_PLACES
         4.  dj_tests_charts2d_sales
         5.  d_tests_charts2d_look
         6.  d_tests_charts2d_open
         7.  d_tests_charts2d_close
         8.  d_tests_charts2d_is_right
         9.  d_tests_charts2d_mark
         10. d_tests_charts2d_says
         11. d_tests_charts2d_near
         12. d_tests_charts2d_next
2.  TESTS
    -----
    1.  What a chart is of (charts2d_tests_data.c)
    2.  What stands among the axes (charts2d_tests_marks.c)
    3.  What is tied to what (charts2d_tests_ties.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_charts2d_spec
*/

#ifndef DJINTERP_TESTS_C_RENDER_CHARTS2D_TESTS_H
#define DJINTERP_TESTS_C_RENDER_CHARTS2D_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/modules/render/c/chart2d.h"  // dj_chart2d
#include "../../../../../inc/djinterp/modules/render/c/chart2d_options.h"  // dj_chart2d_options
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // dj_look2d
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_charts2d_role
//   enum: what the parts of a chart are called here.
enum dj_tests_charts2d_role
{
    D_TESTS_CHARTS2D_ROLE_LABEL  = 101,
    D_TESTS_CHARTS2D_ROLE_TICK   = 102,
    D_TESTS_CHARTS2D_ROLE_RULE   = 103,
    D_TESTS_CHARTS2D_ROLE_KEY    = 104,
    D_TESTS_CHARTS2D_ROLE_SERIES = 105,
    D_TESTS_CHARTS2D_ROLE_MARK   = 106,
    D_TESTS_CHARTS2D_ROLE_POINT  = 107,
    D_TESTS_CHARTS2D_ROLE_UNDER  = 108,
    D_TESTS_CHARTS2D_ROLE_ROOM   = 109,
    D_TESTS_CHARTS2D_ROLE_TREND  = 110,
    D_TESTS_CHARTS2D_ROLE_TOTAL  = 111,
    D_TESTS_CHARTS2D_ROLE_NODE   = 112,
    D_TESTS_CHARTS2D_ROLE_LINK   = 113
};

// 1.1.2
// D_TESTS_CHARTS2D_RUNS
//   constant: how many runs the chart below has.
#define D_TESTS_CHARTS2D_RUNS 3u

// 1.1.3
// D_TESTS_CHARTS2D_PLACES
//   constant: how many places each of them has a number for.
#define D_TESTS_CHARTS2D_PLACES 4u

// 1.1.4
// dj_tests_charts2d_sales
//   struct: a chart of three runs over four months, and all it is of. Its first
// run is 201, and its mark at the first month 301; the next run's are 202 and
// 311.
struct dj_tests_charts2d_sales
{
    double                much[D_TESTS_CHARTS2D_RUNS][D_TESTS_CHARTS2D_PLACES];
    uint32_t              refs[D_TESTS_CHARTS2D_RUNS][D_TESTS_CHARTS2D_PLACES];
    struct dj_chart2d_run runs[D_TESTS_CHARTS2D_RUNS];
    struct dj_chart2d     chart;
    struct dj_scene2d     scene;
};

// 1.1.5
/**
 * @brief A look on white paper, every part of a chart with a role.
 *
 * @return it.
 */
struct dj_look2d
d_tests_charts2d_look(void);

// 1.1.6
/**
 * @brief Makes the chart, and a scene for it.
 *
 * @param[out] _sales    the chart, 640 by 360, which d_tests_charts2d_close
 *                       frees.
 * @param[in]  _options  what is chosen; may be NULL.
 */
void
d_tests_charts2d_open(
    struct dj_tests_charts2d_sales*  _sales,
    const struct dj_chart2d_options* _options
);

// 1.1.7
/**
 * @brief Frees the chart and its scene.
 *
 * @param[in,out] _sales  the chart.
 */
void
d_tests_charts2d_close(
    struct dj_tests_charts2d_sales* _sales
);

// 1.1.8
/**
 * @brief Whether a scene is whole, all it draws within 640 by 360 and every
 *        place in it a number. What it holds is measured first.
 *
 * @param[in,out] _scene  the scene.
 * @return true if so.
 */
bool
d_tests_charts2d_is_right(
    struct dj_scene2d* _scene
);

// 1.1.9
/**
 * @brief The first mark in the group a thing has in a scene.
 *
 * @param[in] _scene  the scene.
 * @param[in] _ref    what the group is called.
 * @return the item; NULL where there is no such group, or no mark in it.
 */
const struct dj_scene2d_item*
d_tests_charts2d_mark(
    const struct dj_scene2d* _scene,
    uint32_t                 _ref
);

// 1.1.10
/**
 * @brief Whether a text is written anywhere in a scene.
 *
 * @param[in] _scene  the scene.
 * @param[in] _text   the text, all of it.
 * @return true if so.
 */
bool
d_tests_charts2d_says(
    const struct dj_scene2d* _scene,
    const char*              _text
);

// 1.1.11
/**
 * @brief Whether two numbers are within a millionth of each other.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return true if so.
 */
bool
d_tests_charts2d_near(
    double _a,
    double _b
);

// 1.1.12
/**
 * @brief The next of a run of numbers, the same on every machine.
 *
 * @param[in,out] _state  the run's state.
 * @param[in]     _below  what the number is below.
 * @return the number.
 */
uint32_t
d_tests_charts2d_next(
    uint32_t* _state,
    uint32_t  _below
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    What a chart is of (charts2d_tests_data.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests where runs begin and end.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_stand(void);

/**
 * @brief Tests how far its numbers go, and their order.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_reach(void);

/**
 * @brief Tests what its numbers are written as.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_words(void);

/**
 * @brief Tests how far its scale goes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_scale(void);

/**
 * @brief Tests every number in one bin.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_bins(void);

/**
 * @brief Tests what a bin is called.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_bin_names(void);

/**
 * @brief Tests ends that are chosen, and no numbers there.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_ends(void);

/**
 * @brief Tests a chart of nothing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_data_nothing(void);

// 2.2    What stands among the axes (charts2d_tests_marks.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests as long as their numbers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_bars(void);

/**
 * @brief Tests bars that say their numbers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_bars_said(void);

/**
 * @brief Tests a histogram.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_bins(void);

/**
 * @brief Tests a line through every number.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_lines(void);

/**
 * @brief Tests what is under a line.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_areas(void);

/**
 * @brief Tests a dot where its two numbers are.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_dots(void);

/**
 * @brief Tests the parts are the whole.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_parts(void);

/**
 * @brief Tests as dark as there is much.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_heat(void);

/**
 * @brief Tests every choice there is, at random.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_marks_any(void);

// 2.3    What is tied to what (charts2d_tests_ties.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a row and its arcs.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_ties_arcs(void);

/**
 * @brief Tests a cell where there is a tie.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_ties_matrix(void);

/**
 * @brief Tests many things, and too many.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_charts2d_ties_large(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_charts2d_data_rows
//   constant: the data block's rows.
static const struct dj_test_case_spec dj_internal_tests_charts2d_data_rows[] =
{
    D_TEST_CASE(d_tests_charts2d_data_stand,
                "three runs over four months, each from nothing, one on "
                "another, and as parts of a whole; then with one below "
                "nothing and one missing"),
    D_TEST_CASE(d_tests_charts2d_data_reach,
                "the same runs, a number missing, with rules above them and "
                "below; then their places by what is there and by name"),
    D_TEST_CASE(d_tests_charts2d_data_words,
                "a number as an axis has it, as a run has it, as a part of "
                "a whole, and as a rule"),
    D_TEST_CASE(d_tests_charts2d_data_scale,
                "numbers from 112 to 188 by themselves, with nothing on the "
                "scale, with ends that are chosen, by powers of ten, and "
                "whole"),
    D_TEST_CASE(d_tests_charts2d_data_bins,
                "four thousand numbers at random over spans at random, in "
                "as many bins as they are worth and in as many as are asked "
                "for"),
    D_TEST_CASE(d_tests_charts2d_data_bin_names,
                "bins of ten and of a quarter, with a unit"),
    D_TEST_CASE(d_tests_charts2d_data_ends,
                "a chart whose scale is chosen before it has a number, and "
                "one whose numbers are all past the end that is chosen, "
                "from thousandths to billions"),
    D_TEST_CASE(d_tests_charts2d_data_nothing,
                "no runs and no places; a title and no more; and a chart "
                "that is freed twice")
};

// dj_internal_tests_charts2d_marks_rows
//   constant: the marks block's rows.
static const struct dj_test_case_spec dj_internal_tests_charts2d_marks_rows[] =
{
    D_TEST_CASE(d_tests_charts2d_marks_bars,
                "three runs over four months as bars, up and to the right, "
                "side by side, one on another and as parts"),
    D_TEST_CASE(d_tests_charts2d_marks_bars_said,
                "a single run up and to the right, with a number below "
                "nothing and one missing, and with names too long to stand "
                "under it"),
    D_TEST_CASE(d_tests_charts2d_marks_bins,
                "twenty numbers in bins, as bars that stand on them"),
    D_TEST_CASE(d_tests_charts2d_marks_lines,
                "three runs as lines, straight, smooth and in steps, over "
                "names and over numbers that are not evenly apart"),
    D_TEST_CASE(d_tests_charts2d_marks_areas,
                "three runs as areas, each from nothing, one on another, "
                "and as parts of a whole"),
    D_TEST_CASE(d_tests_charts2d_marks_dots,
                "eight dots of two runs that lie on a line, some with a "
                "number missing, one picked, as large as there is much of "
                "them"),
    D_TEST_CASE(d_tests_charts2d_marks_parts,
                "six numbers, one of them nothing, as a ring, a pie and a "
                "bar, with as many parts as there are and with three"),
    D_TEST_CASE(d_tests_charts2d_marks_heat,
                "three runs over four months as cells, one of them missing; "
                "then numbers on both sides of nothing"),
    D_TEST_CASE(d_tests_charts2d_marks_any,
                "three thousand charts, of no runs and of nine, of no "
                "places and of sixty, with numbers missing, none, very "
                "large and very small, every choice at random")
};

// dj_internal_tests_charts2d_ties_rows
//   constant: the ties block's rows.
static const struct dj_test_case_spec dj_internal_tests_charts2d_ties_rows[] =
{
    D_TEST_CASE(d_tests_charts2d_ties_arcs,
                "five things and four lines, down and across, with arrows "
                "and without, in the order they are given in and in another"),
    D_TEST_CASE(d_tests_charts2d_ties_matrix,
                "four things of two groups and five ties, two of them "
                "between the same two, one way and both ways, apart and not"),
    D_TEST_CASE(d_tests_charts2d_ties_large,
                "a row and a table of nothing; ties that say no weight; a "
                "hundred things; and more than a table may have")
};

// dj_internal_tests_charts2d_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_charts2d_blocks[] =
{
    { "data",
      "where its numbers begin and end, their order, what they are written "
      "as, and bins",
      dj_internal_tests_charts2d_data_rows,
      D_ARRAY_COUNT(dj_internal_tests_charts2d_data_rows) },
    { "marks",
      "bars, lines, dots, the parts of a whole and heat maps, each where its "
      "numbers say",
      dj_internal_tests_charts2d_marks_rows,
      D_ARRAY_COUNT(dj_internal_tests_charts2d_marks_rows) },
    { "ties",
      "arcs over a row, as far as what they join is apart, and a table with a "
      "cell for each two",
      dj_internal_tests_charts2d_ties_rows,
      D_ARRAY_COUNT(dj_internal_tests_charts2d_ties_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_charts2d_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_charts2d_module =
{
    "charts2d",
    "modules/render/c: charts of a program's own numbers, and what is tied to "
    "what",
    dj_internal_tests_charts2d_blocks,
    D_ARRAY_COUNT(dj_internal_tests_charts2d_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_charts2d_spec(void)
{
    return &dj_internal_tests_charts2d_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_RENDER_CHARTS2D_TESTS_H
