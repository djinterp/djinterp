/*******************************************************************************
* djinterp [render]                                            stage3d_tests.hpp
*
* The C++ faces of the render module's 3D side that C has
* (modules/render/cpp/stage3d.hpp and those it stands on), in DTest's C face
* (modules/test/c/test_suite.h), so that it runs from C++11; and a stage's two
* painters, C's own and the 3D renderer, which are to show the same things in
* the same places. What C's own draws is its suite's to check
* (tests/djinterp/modules/render/c/render3d_tests.h).
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/stage3d_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (stage3d_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_stage3d_spec
*/

#ifndef DJINTERP_TESTS_CPP_RENDER_STAGE3D_TESTS_HPP
#define DJINTERP_TESTS_CPP_RENDER_STAGE3D_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (stage3d_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_stage3d_types();
bool
tests_stage3d_meshes();
bool
tests_stage3d_painters();
bool
tests_stage3d_light();
bool
tests_stage3d_alike();
bool
tests_stage3d_kept();
bool
tests_stage3d_land();
bool
tests_stage3d_plot();
bool
tests_stage3d_lens();


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
inline
const struct dj_test_module_spec*
tests_stage3d_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_stage3d_types,
                    "no field of their own, and given up without a copy"),
        D_TEST_CASE(tests_stage3d_meshes,
                    "points and solids as values"),
        D_TEST_CASE(tests_stage3d_painters,
                    "a stage by either painter"),
        D_TEST_CASE(tests_stage3d_light,
                    "a color is lit as light, by either painter"),
        D_TEST_CASE(tests_stage3d_alike,
                    "two painters, one picture"),
        D_TEST_CASE(tests_stage3d_kept,
                    "a picture that keeps its stage"),
        D_TEST_CASE(tests_stage3d_land,
                    "a landscape in its axes"),
        D_TEST_CASE(tests_stage3d_plot,
                    "a space in a picture, made in C++"),
        D_TEST_CASE(tests_stage3d_lens,
                    "an eye that sees all of a box")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "faces",
          "each a C struct, or a hold on one; and the painters",
          FACES,
          D_ARRAY_COUNT(FACES) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "stage3d",
        "modules/render/cpp: solids, stages and their two painters",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_RENDER_STAGE3D_TESTS_HPP
