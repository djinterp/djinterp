/*******************************************************************************
* djinterp [render]                                             render2d_tests.h
*
* The suite for the render module's 2D side, in DTest's C face
* (modules/test/c/test_suite.h): transforms and paths, the outlines pens leave,
* path data, what is drawn on a surface, masks and paints, letters, and PNG
* files.
*   What a function works out cleverly is worked out here plainly: a pixel's
* cover by asking at points in it, a curve's length by its closed form, a stroke
* by the distance from its path, and a PNG file by reading it back with nothing
* of the writer's.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render2d_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Shared
         1.  d_tests_render2d_next
         2.  d_tests_render2d_near
         3.  d_tests_render2d_path
         4.  d_tests_render2d_random
2.  TESTS
    -----
    1.  Paths (render2d_tests_path.c)
    2.  Pens (render2d_tests_pen.c)
    3.  Pixels (render2d_tests_pixels.c)
    4.  Letters (render2d_tests_letters.c)
    5.  Files (render2d_tests_files.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_render2d_spec
*/

#ifndef DJINTERP_TESTS_C_RENDER_RENDER2D_TESTS_H
#define DJINTERP_TESTS_C_RENDER_RENDER2D_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"   // points
#include "../../../../../inc/djinterp/modules/render/c/font2d.h"     // letters
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"     // paths
#include "../../../../../inc/djinterp/modules/render/c/png.h"        // files
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"   // pixels
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // paints
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief The next of a run of numbers, the same on every machine.
 *
 * @param[in,out] _state  the run's state; not 0.
 * @param[in]     _below  what the number is below; not 0.
 * @return the number.
 */
uint32_t
d_tests_render2d_next(
    uint64_t* _state,
    uint32_t  _below
);

// 1.1.2
/**
 * @brief Whether two numbers are no farther apart than a third.
 *
 * @param[in] _a       one number.
 * @param[in] _b       the other.
 * @param[in] _within  how far apart they may be.
 * @return true if so; false where either is NaN.
 */
bool
d_tests_render2d_near(
    double _a,
    double _b,
    double _within
);

// 1.1.3
/**
 * @brief Makes a path from SVG path data.
 *
 * @param[out] _path  the path; the caller releases it.
 * @param[in]  _data  the data, terminated.
 * @return true if the data was read whole.
 */
bool
d_tests_render2d_path(
    struct dj_path2d* _path,
    const char*       _data
);

// 1.1.4
/**
 * @brief Draws a path of lines and curves that crosses itself, of one part or
 *        a few, within a box.
 *
 * @param[in,out] _state  the run it is drawn from.
 * @param[in]     _size   the box's side; its near corner is (0, 0).
 * @param[out]    _path   the path; the caller releases it.
 */
void
d_tests_render2d_random(
    uint64_t*         _state,
    double            _size,
    struct dj_path2d* _path
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Paths (render2d_tests_path.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests transforms.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_affine(void);

/**
 * @brief Tests the shapes a path is drawn by.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_shapes(void);

/**
 * @brief Tests a path with nothing begun, and one closed twice.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_begin(void);

/**
 * @brief Tests a path's bounds.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_bounds(void);

/**
 * @brief Tests a path's length and the places along it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_length(void);

/**
 * @brief Tests what a path encloses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_contains(void);

/**
 * @brief Tests reading path data.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_read(void);

/**
 * @brief Tests writing path data.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_path_write(void);

// 2.2    Pens (render2d_tests_pen.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the shape a round pen leaves.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pen_distance(void);

/**
 * @brief Tests caps and joins.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pen_corners(void);

/**
 * @brief Tests a path of one place.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pen_dots(void);

/**
 * @brief Tests dashes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pen_dashes(void);

// 2.3    Pixels (render2d_tests_pixels.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests how much of a pixel is covered.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_cover(void);

/**
 * @brief Tests the two rules in pixels.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_rules(void);

/**
 * @brief Tests clips.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_clip(void);

/**
 * @brief Tests one colour over another.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_over(void);

/**
 * @brief Tests gradients.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_gradient(void);

/**
 * @brief Tests a surface as paint.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_surface(void);

/**
 * @brief Tests masks blurred.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_blur(void);

/**
 * @brief Tests odd places.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_pixels_odd(void);

// 2.4    Letters (render2d_tests_letters.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the module's own letters.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_letters_builtin(void);

/**
 * @brief Tests lines of text.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_letters_width(void);

/**
 * @brief Tests a TrueType file.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_letters_file(void);

/**
 * @brief Tests a damaged file.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_letters_damaged(void);

// 2.5    Files (render2d_tests_files.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a PNG file read back.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_files_read_back(void);

/**
 * @brief Tests small and wide files.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_files_sizes(void);

/**
 * @brief Tests what is refused.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render2d_files_refused(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_render2d_path_rows
//   constant: the path block's rows.
static const struct dj_test_case_spec dj_internal_tests_render2d_path_rows[] =
{
    D_TEST_CASE(d_tests_render2d_path_affine,
                "one after another, undone, and flat ones refused"),
    D_TEST_CASE(d_tests_render2d_path_shapes,
                "rectangles, ellipses, arcs and rounded corners: area, "
                "bounds and direction"),
    D_TEST_CASE(d_tests_render2d_path_begin,
                "where a line, a curve and a close with nothing before them "
                "go"),
    D_TEST_CASE(d_tests_render2d_path_bounds,
                "no box is smaller, and none a hair larger, than the path "
                "walked finely"),
    D_TEST_CASE(d_tests_render2d_path_length,
                "circles by their closed form; a place and a tangent half "
                "way round"),
    D_TEST_CASE(d_tests_render2d_path_contains,
                "the two rules over a star, and a winding counted plainly"),
    D_TEST_CASE(d_tests_render2d_path_read,
                "every command, both cases, numbers run together, errors "
                "where they are"),
    D_TEST_CASE(d_tests_render2d_path_write,
                "read back as the path written; cut to the room, its length "
                "whole")
};

// dj_internal_tests_render2d_pen_rows
//   constant: the pen block's rows.
static const struct dj_test_case_spec dj_internal_tests_render2d_pen_rows[] =
{
    D_TEST_CASE(d_tests_render2d_pen_distance,
                "every place is in the shape exactly where it is within "
                "half a width of the path"),
    D_TEST_CASE(d_tests_render2d_pen_corners,
                "butt, square and round ends; mitres to their limit, "
                "bevels, a turn back"),
    D_TEST_CASE(d_tests_render2d_pen_dots,
                "a dot, a square, or nothing, by the cap"),
    D_TEST_CASE(d_tests_render2d_pen_dashes,
                "lengths, offsets either way, odd counts, dots, closed "
                "parts, and too many to draw")
};

// dj_internal_tests_render2d_pixels_rows
//   constant: the pixels block's rows.
static const struct dj_test_case_spec dj_internal_tests_render2d_pixels_rows[] =
{
    D_TEST_CASE(d_tests_render2d_pixels_cover,
                "exact for boxes; within a part in a hundred of 4096 points "
                "asked, for any path"),
    D_TEST_CASE(d_tests_render2d_pixels_rules,
                "a path twice round is no darker, and even-odd leaves its "
                "middle"),
    D_TEST_CASE(d_tests_render2d_pixels_clip,
                "a box, a mask, both, and shapes wholly to each side"),
    D_TEST_CASE(d_tests_render2d_pixels_over,
                "opaque, clear and between, against the sum done in doubles"),
    D_TEST_CASE(d_tests_render2d_pixels_gradient,
                "along a line and out from a point, padded, repeated and "
                "reflected; no stops"),
    D_TEST_CASE(d_tests_render2d_pixels_surface,
                "copied to the byte in place, enlarged, turned, and faded"),
    D_TEST_CASE(d_tests_render2d_pixels_blur,
                "what is covered is kept in sum, and spreads by the "
                "deviation asked"),
    D_TEST_CASE(d_tests_render2d_pixels_odd,
                "NaN, infinities, places past any surface, and a transform "
                "that flattens")
};

// dj_internal_tests_render2d_letters_rows
//   constant: the letters block's rows.
static const struct dj_test_case_spec
dj_internal_tests_render2d_letters_rows[] =
{
    D_TEST_CASE(d_tests_render2d_letters_builtin,
                "every one draws within its line; accents; a box for one "
                "there is none of"),
    D_TEST_CASE(d_tests_render2d_letters_width,
                "widths add up, letters lie where they say, UTF-8 that is "
                "broken is walked over"),
    D_TEST_CASE(d_tests_render2d_letters_file,
                "a font made here: widths, a curve, a glyph of glyphs, "
                "kerning, both maps"),
    D_TEST_CASE(d_tests_render2d_letters_damaged,
                "cut short anywhere, and with any byte changed: no read "
                "outside it")
};

// dj_internal_tests_render2d_files_rows
//   constant: the files block's rows.
static const struct dj_test_case_spec dj_internal_tests_render2d_files_rows[] =
{
    D_TEST_CASE(d_tests_render2d_files_read_back,
                "every pixel, opaque or not, and the chunks' sums"),
    D_TEST_CASE(d_tests_render2d_files_sizes,
                "one pixel, one row, one column, noise, and one colour"),
    D_TEST_CASE(d_tests_render2d_files_refused,
                "an empty surface, and a sink that takes less")
};

// dj_internal_tests_render2d_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_render2d_blocks[] =
{
    { "path",
      "transforms, shapes, measures and path data",
      dj_internal_tests_render2d_path_rows,
      D_ARRAY_COUNT(dj_internal_tests_render2d_path_rows) },
    { "pen",
      "outlines and dashes",
      dj_internal_tests_render2d_pen_rows,
      D_ARRAY_COUNT(dj_internal_tests_render2d_pen_rows) },
    { "pixels",
      "cover, clips, paints and masks",
      dj_internal_tests_render2d_pixels_rows,
      D_ARRAY_COUNT(dj_internal_tests_render2d_pixels_rows) },
    { "letters",
      "the module's own letters, and a file's",
      dj_internal_tests_render2d_letters_rows,
      D_ARRAY_COUNT(dj_internal_tests_render2d_letters_rows) },
    { "files",
      "PNG",
      dj_internal_tests_render2d_files_rows,
      D_ARRAY_COUNT(dj_internal_tests_render2d_files_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_render2d_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_render2d_module =
{
    "render2d",
    "modules/render/c: paths, pixels, letters and PNG files",
    dj_internal_tests_render2d_blocks,
    D_ARRAY_COUNT(dj_internal_tests_render2d_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_render2d_spec(void)
{
    return &dj_internal_tests_render2d_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_RENDER_RENDER2D_TESTS_H
