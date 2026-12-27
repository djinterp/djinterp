/*******************************************************************************
* djinterp [chart]                                               chart_tests.hpp
*
* The C++ faces of the chart module (modules/chart/cpp/chart.hpp), in DTest's C
* face (modules/test/c/test_suite.h), so that it runs from C++11, the module's
* floor: that each is its C struct and owns what it holds, that a table is made
* of what C++ has, and that a chart told what it is in C++ is the one C draws.
* What the C face draws is its own suite's to check
* (tests/djinterp/modules/chart/c/chart_tests.h).
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/chart/cpp/chart_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (chart_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_chart_spec
*/

#ifndef DJINTERP_TESTS_CPP_CHART_CHART_TESTS_HPP
#define DJINTERP_TESTS_CPP_CHART_CHART_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (chart_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_chart_types();
bool
tests_chart_columns();
bool
tests_chart_owned();
bool
tests_chart_steps();
bool
tests_chart_drawn();
bool
tests_chart_faults();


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
tests_chart_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_chart_types,
                    "no field of their own, and given up without a copy"),
        D_TEST_CASE(tests_chart_columns,
                    "columns of vectors, of members and of a clock's times"),
        D_TEST_CASE(tests_chart_owned,
                    "copied, moved and emptied"),
        D_TEST_CASE(tests_chart_steps,
                    "steps told one after another what they go by"),
        D_TEST_CASE(tests_chart_drawn,
                    "the same scene as the same calls to the C face"),
        D_TEST_CASE(tests_chart_faults,
                    "what is wrong, said by the table and by the chart")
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
        "chart",
        "modules/chart/cpp: charts of any data, told what they are in C++",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_CHART_CHART_TESTS_HPP
