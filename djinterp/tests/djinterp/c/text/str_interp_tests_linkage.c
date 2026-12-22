/*******************************************************************************
* djinterp [text]                                     str_interp_tests_linkage.c
*
*   The str_interp suite, block "linkage", its C half: it calls the C++ half,
* str_interp_tests_linkage.cpp, which reaches the C library from C++. That the
* suite links at all is half the test; the check here is that the text the C++
* unit made is the library's own.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/str_interp_tests_linkage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./str_interp_tests.h"                                  // corresponding header
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../inc/djinterp/c/text/str_interp.h"          // D_STR_INTERP_SUCCESS
#include "../../../../inc/djinterp/c/string_fn.h"                // d_strequals, d_strnlen


/******************************************************************************
 * LINKAGE TESTS
 *****************************************************************************/

/*
d_tests_str_interp_linkage_cpp
  Tests str_interp.h's C linkage, from a C++ unit.
  Tests the following:
  - a C++ unit's calls reach the C library: it interpolates without an error
  - the text is the library's: "Hello, C++!"
*/
bool
d_tests_str_interp_linkage_cpp(
    struct dj_test_suite* _suite
)
{
    char buffer[D_TEST_INTERP_BUFFER_SIZE];  // filled before it is read
    int  result = d_tests_str_interp_cpp_interp(buffer,
                                                sizeof(buffer));

    bool test_made = (result == (int)D_STR_INTERP_SUCCESS);
    bool test_text = ( (test_made) &&
                       (d_strequals(buffer,
                                    d_strnlen(buffer,
                                              sizeof(buffer)),
                                    "Hello, C++!",
                                    11)) );

    // build result tree
    d_test_suite_test(_suite,
                      "the C library called from C++");

    D_TEST_CHECK_MSG(_suite,
                     "made",
                     test_made,
                     "the C++ unit's calls reach the C library");
    D_TEST_CHECK_MSG(_suite,
                     "text",
                     test_text,
                     "the C++ unit interpolates \"Hello, C++!\"");

    return ( (test_made) &&
             (test_text) );
}

/*
d_tests_str_interp_linkage_all
  Runs all linkage tests.
  Tests the following:
  - str_interp.h's C linkage, from C++
*/
bool
d_tests_str_interp_linkage_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Linkage");

    d_tests_str_interp_linkage_cpp(_suite);

    return true;
}
