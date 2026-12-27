/*******************************************************************************
* djinterp [render]                                             render3d_tests.h
*
* The suite for the render module's 3D side in C, in DTest's C face
* (modules/test/c/test_suite.h): meshes and the solids there are, the eye that
* looks at them, a stage drawn by C's own painter, landscapes of numbers, and
* the axes about them.
*   What is made is held to what geometry says of it: how much is in a solid, by
* its faces; which way they look; and what is before what, from both sides.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/render3d_tests.h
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
         1.  D_TESTS_RENDER3D_PI
         2.  d_tests_render3d_near
         3.  d_tests_render3d_inside
2.  TESTS
    -----
    1.  Points in space, and solids (render3d_tests_mesh.c)
    2.  A stage, and the eye that looks at it (render3d_tests_stage.c)
    3.  Landscapes and their axes (render3d_tests_land.c)
    4.  A space of numbers in a picture (render3d_tests_plot.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_render3d_spec
*/

#ifndef DJINTERP_TESTS_C_RENDER_RENDER3D_TESTS_H
#define DJINTERP_TESTS_C_RENDER_RENDER3D_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/modules/render/c/stage3d.h"  // dj_stage3d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_RENDER3D_PI
//   constant: half a turn.
#define D_TESTS_RENDER3D_PI 3.14159265358979323846

// 1.1.2
/**
 * @brief Whether a number is another, but for a part of it.
 *
 * @param[in] _found   the number.
 * @param[in] _wanted  the other.
 * @param[in] _part    how much of the other it may be off.
 * @return true if so.
 */
bool
d_tests_render3d_near(
    double _found,
    double _wanted,
    double _part
);

// 1.1.3
/**
 * @brief How much is in a mesh, by its faces: less than nothing where they look
 *        in, and wrong where one is missing.
 *
 * @param[in] _mesh  the mesh.
 * @return it.
 */
double
d_tests_render3d_inside(
    const struct dj_mesh3d* _mesh
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Points in space, and solids (render3d_tests_mesh.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests points in space.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_mesh_points(void);

/**
 * @brief Tests the solids there are.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_mesh_solids(void);

/**
 * @brief Tests a solid turned, and put somewhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_mesh_placed(void);

/**
 * @brief Tests what is wrong in a mesh.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_mesh_wrong(void);

/**
 * @brief Tests a mesh with no sharp edge, and its shades.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_mesh_smooth(void);

// 2.2    A stage, and the eye that looks at it (render3d_tests_stage.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests an eye that sees all of a box.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_lens(void);

/**
 * @brief Tests what is before what.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_before(void);

/**
 * @brief Tests what is laid over.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_over(void);

/**
 * @brief Tests a shadow, and a line about what is picked.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_floor(void);

/**
 * @brief Tests that a colour is lit as light.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_light(void);

/**
 * @brief Tests a picture of a stage.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_kept(void);

/**
 * @brief Tests where a pointer finds a thing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_stage_outline(void);

// 2.3    Landscapes and their axes (render3d_tests_land.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests numbers as a landscape.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_land_heights(void);

/**
 * @brief Tests what runs along the sides of a space.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_land_axes(void);

// 2.4    A space of numbers in a picture (render3d_tests_plot.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests an axis over numbers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_plot_axis(void);

/**
 * @brief Tests what is farther first.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_plot_order(void);

/**
 * @brief Tests a land with all that is about it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_plot_about(void);

/**
 * @brief Tests dots in a space.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_render3d_plot_dots(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_render3d_mesh_rows
//   constant: the mesh block's rows.
static const struct dj_test_case_spec dj_internal_tests_render3d_mesh_rows[] =
{
    D_TEST_CASE(d_tests_render3d_mesh_points,
                "points and ways in space"),
    D_TEST_CASE(d_tests_render3d_mesh_solids,
                "solids as large as they say, whose faces look out"),
    D_TEST_CASE(d_tests_render3d_mesh_placed,
                "a solid turned and then moved, one with another, and a "
                "copy"),
    D_TEST_CASE(d_tests_render3d_mesh_wrong,
                "faces of points that are not there, points that are "
                "nowhere, and lines through none"),
    D_TEST_CASE(d_tests_render3d_mesh_smooth,
                "the way out at each point, and a shade at each")
};

// dj_internal_tests_render3d_stage_rows
//   constant: the stage block's rows.
static const struct dj_test_case_spec dj_internal_tests_render3d_stage_rows[] =
{
    D_TEST_CASE(d_tests_render3d_stage_lens,
                "a box all in the picture from every side, and as large as "
                "it can be"),
    D_TEST_CASE(d_tests_render3d_stage_before,
                "what is nearer hides what is farther, from either side"),
    D_TEST_CASE(d_tests_render3d_stage_over,
                "a pane lets through as much of what is behind it as it is "
                "clear"),
    D_TEST_CASE(d_tests_render3d_stage_floor,
                "shadows on the floor, and a line about what is picked"),
    D_TEST_CASE(d_tests_render3d_stage_light,
                "a colour is lit as light: white and nearly black say there "
                "is as much on them"),
    D_TEST_CASE(d_tests_render3d_stage_kept,
                "a picture that keeps its stage, in a scene and in a copy "
                "of it"),
    D_TEST_CASE(d_tests_render3d_stage_outline,
                "an outline about what is drawn of a mesh, and nothing far "
                "from it")
};

// dj_internal_tests_render3d_land_rows
//   constant: the land block's rows.
static const struct dj_test_case_spec dj_internal_tests_render3d_land_rows[] =
{
    D_TEST_CASE(d_tests_render3d_land_heights,
                "numbers over a floor, by a scale a person would choose"),
    D_TEST_CASE(d_tests_render3d_land_axes,
                "numbers and names along the sides of a space")
};

// dj_internal_tests_render3d_plot_rows
//   constant: the plot block's rows.
static const struct dj_test_case_spec dj_internal_tests_render3d_plot_rows[] =
{
    D_TEST_CASE(d_tests_render3d_plot_axis,
                "numbers from 12 to 88 and from 1 to 3 along a side of a "
                "space"),
    D_TEST_CASE(d_tests_render3d_plot_order,
                "the places of a land, one of them with no number, and "
                "points in a row, seen from two sides"),
    D_TEST_CASE(d_tests_render3d_plot_about,
                "a land with a title, two keys, its axes, and words over "
                "its places"),
    D_TEST_CASE(d_tests_render3d_plot_dots,
                "four dots by three numbers each, all alike and as large as "
                "there is much of them")
};

// dj_internal_tests_render3d_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_render3d_blocks[] =
{
    { "mesh",
      "solids as large as geometry says, whose faces look out",
      dj_internal_tests_render3d_mesh_rows,
      D_ARRAY_COUNT(dj_internal_tests_render3d_mesh_rows) },
    { "stage",
      "what is nearer before what is farther, and all in view",
      dj_internal_tests_render3d_stage_rows,
      D_ARRAY_COUNT(dj_internal_tests_render3d_stage_rows) },
    { "land",
      "numbers as heights, and what is written about them",
      dj_internal_tests_render3d_land_rows,
      D_ARRAY_COUNT(dj_internal_tests_render3d_land_rows) },
    { "plot",
      "a landscape and dots with all that is about them, each where its "
      "numbers say",
      dj_internal_tests_render3d_plot_rows,
      D_ARRAY_COUNT(dj_internal_tests_render3d_plot_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_render3d_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_render3d_module =
{
    "render3d",
    "modules/render/c: solids, the eye that looks at them, and what is drawn "
    "of them",
    dj_internal_tests_render3d_blocks,
    D_ARRAY_COUNT(dj_internal_tests_render3d_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_render3d_spec(void)
{
    return &dj_internal_tests_render3d_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_RENDER_RENDER3D_TESTS_H
