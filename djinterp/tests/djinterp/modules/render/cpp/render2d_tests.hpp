/*******************************************************************************
* djinterp [render]                                           render2d_tests.hpp
*
* The C++ faces of the render module's 2D side
* (modules/render/cpp/render2d.hpp), in DTest's C face
* (modules/test/c/test_suite.h), so that it runs from C++11, the module's floor:
* that each is its C struct and frees, copies and moves it, and that what it
* draws is what the C face draws. What the C face draws is its own suite's to
* check (tests/djinterp/modules/render/c/render2d_tests.h).
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render2d_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (render2d_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_render2d_spec
*/

#ifndef DJINTERP_TESTS_CPP_RENDER_RENDER2D_TESTS_HPP
#define DJINTERP_TESTS_CPP_RENDER_RENDER2D_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (render2d_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_render2d_types();
bool
tests_render2d_affine();
bool
tests_render2d_paths();
bool
tests_render2d_data();
bool
tests_render2d_surfaces();
bool
tests_render2d_masks();
bool
tests_render2d_drawing();
bool
tests_render2d_letters();
bool
tests_render2d_files();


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
tests_render2d_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_render2d_types,
                    "no field of its own, and given where the C one is "
                    "asked for"),
        D_TEST_CASE(tests_render2d_affine,
                    "products, inverses, points and boxes, as the C face "
                    "has them"),
        D_TEST_CASE(tests_render2d_paths,
                    "drawn in one expression, copied, moved, exchanged, "
                    "and lost once"),
        D_TEST_CASE(tests_render2d_data,
                    "read, written and read again; what is measured is "
                    "the C face's"),
        D_TEST_CASE(tests_render2d_surfaces,
                    "copied, moved, and to an image and back to the byte"),
        D_TEST_CASE(tests_render2d_masks,
                    "copied, met and blurred, and a shadow painted "
                    "through one"),
        D_TEST_CASE(tests_render2d_drawing,
                    "the same bytes as the same calls to the C face"),
        D_TEST_CASE(tests_render2d_letters,
                    "the module's own, and a file that is none"),
        D_TEST_CASE(tests_render2d_files,
                    "the bytes the C face gives a sink, and none for no "
                    "pixels")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "faces",
          "each a C struct that owns itself, and draws as it does",
          FACES,
          D_ARRAY_COUNT(FACES) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "render2d",
        "modules/render/cpp: render2d.hpp's paths, surfaces and letters",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_RENDER_RENDER2D_TESTS_HPP
