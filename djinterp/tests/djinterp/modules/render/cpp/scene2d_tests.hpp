/*******************************************************************************
* djinterp [render]                                            scene2d_tests.hpp
*
* The C++ faces of the render module's scenes (modules/render/cpp/render2d.hpp),
* in DTest's C face (modules/test/c/test_suite.h), so that it runs from C++11,
* the module's floor: that each is its C struct and owns what it holds, that
* what is made in C++ is what C makes, and that a program's own names and
* pictures go through. What the C face draws is its own suite's to check
* (tests/djinterp/modules/render/c/scene2d_tests.h).
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/scene2d_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (scene2d_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_scene2d_spec
*/

#ifndef DJINTERP_TESTS_CPP_RENDER_SCENE2D_TESTS_HPP
#define DJINTERP_TESTS_CPP_RENDER_SCENE2D_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (scene2d_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_scene2d_types();
bool
tests_scene2d_points();
bool
tests_scene2d_made();
bool
tests_scene2d_owned();
bool
tests_scene2d_named();
bool
tests_scene2d_drawn();
bool
tests_scene2d_pictures();
bool
tests_scene2d_cells();
bool
tests_scene2d_parts();
bool
tests_scene2d_axes();
bool
tests_scene2d_diagram();
bool
tests_scene2d_charts();
bool
tests_scene2d_ties();
bool
tests_scene2d_nodes();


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
tests_scene2d_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_scene2d_types,
                    "no field of their own, and given up without a copy"),
        D_TEST_CASE(tests_scene2d_points,
                    "points as values"),
        D_TEST_CASE(tests_scene2d_made,
                    "a scene made in C++ and read again"),
        D_TEST_CASE(tests_scene2d_owned,
                    "copied, moved and emptied"),
        D_TEST_CASE(tests_scene2d_named,
                    "a program's own names"),
        D_TEST_CASE(tests_scene2d_drawn,
                    "the same bytes as the same calls to the C face"),
        D_TEST_CASE(tests_scene2d_pictures,
                    "pictures of pixels, and pictures a function draws"),
        D_TEST_CASE(tests_scene2d_cells,
                    "a terminal's cells"),
        D_TEST_CASE(tests_scene2d_parts,
                    "scales, cameras, palettes, labels and widths"),
        D_TEST_CASE(tests_scene2d_axes,
                    "a chart of a few lines"),
        D_TEST_CASE(tests_scene2d_diagram,
                    "a diagram made and drawn in C++ is the one C makes"),
        D_TEST_CASE(tests_scene2d_charts,
                    "charts made in C++ are the ones C makes"),
        D_TEST_CASE(tests_scene2d_ties,
                    "a row under arcs and a table of ties, made in C++"),
        D_TEST_CASE(tests_scene2d_nodes,
                    "nodes with sockets, made in C++")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "faces",
          "each a C struct that owns itself, and says what it does",
          FACES,
          D_ARRAY_COUNT(FACES) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "scene2d",
        "modules/render/cpp: scenes, their targets, and what a picture is "
        "made from",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_RENDER_SCENE2D_TESTS_HPP
