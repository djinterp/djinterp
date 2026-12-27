/*******************************************************************************
* djinterp [text]                                          number_text_tests.hpp
*
* The C++ face of numbers as a reader is shown them
* (cpp/text/numeric/number_text.hpp), in DTest's C face
* (modules/test/c/test_suite.h), so that it runs from C++11. What the C
* functions write is their own suite's to check
* (tests/djinterp/c/text/numeric/number_text_tests.h).
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/text/numeric/number_text_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (number_text_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_number_text_spec
*/

#ifndef DJINTERP_TESTS_CPP_TEXT_NUMERIC_NUMBER_TEXT_TESTS_HPP
#define DJINTERP_TESTS_CPP_TEXT_NUMERIC_NUMBER_TEXT_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (number_text_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_number_text_texts();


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
tests_number_text_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_number_text_texts,
                    "in full, whole, and in a few letters")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "face",
          "the C struct, asked for a text",
          FACES,
          D_ARRAY_COUNT(FACES) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "number_text",
        "cpp/text/numeric: numbers as a reader is shown them",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_TEXT_NUMERIC_NUMBER_TEXT_TESTS_HPP
