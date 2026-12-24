/*******************************************************************************
* djinterp [re_std]                                      restd_numeric_tests.hpp
*
* re_std numeric test suite header:
*   Declarations for the re_std <numeric> unit test suite, which runs on
* DTest's C face. Each test file holds one block: its tests, bool functions
* that return true, its rows, and the block's provider;
* restd_numeric_tests_spec() makes the module of the blocks, which the
* runner hands to d_test_run_modules.
*
* PORTABILITY
* -----------
*   C++11 minimum, as re_std's midpoint is. A block's constant expressions
* are checked as the file compiles: a header whose function is not one
* fails the build, not a test.
*
*
* requires:  C++11
* path:      /tests/re_std/cpp/numeric/restd_numeric_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RESTD_NUMERIC_TESTS_
#define RESTD_NUMERIC_TESTS_ 1

// djinterp
#include "djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT, specs


// the blocks' providers, one a file
//------------------------------------------------------------------------------

/**
 * @brief The midpoint block: integers at their limits, of each width, signed
 *        and unsigned, and pointers.
 *
 * @return the block, its rows kept for the program's length.
 */
struct dj_test_block_spec
restd_numeric_midpoint_block(void);

/**
 * @brief The suite's module, of each block.
 *
 * @return the module, made on the first call and kept.
 */
const struct dj_test_module_spec*
restd_numeric_tests_spec(void);


#endif  // RESTD_NUMERIC_TESTS_
