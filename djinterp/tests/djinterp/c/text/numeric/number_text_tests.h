/*******************************************************************************
* djinterp [text]                                            number_text_tests.h
*
* The suite for c/text/numeric/number_text.h, in DTest's C face: decimals and
* their marks, thousands, powers of ten, units, whole numbers to the ends of
* their type, and large numbers in a few letters.
*   What is expected is written out, as a reader would have it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_text_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Showing a number (number_text_tests_show.c)
2.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_number_text_spec
*/

#ifndef DJINTERP_TESTS_C_TEXT_NUMERIC_NUMBER_TEXT_TESTS_H
#define DJINTERP_TESTS_C_TEXT_NUMERIC_NUMBER_TEXT_TESTS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/text/numeric/number_text.h"  // d_number_text_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Showing a number (number_text_tests_show.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests decimals, and zeros that say nothing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_decimals(void);

/**
 * @brief Tests the marks and the unit.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_marks(void);

/**
 * @brief Tests a power of ten.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_powers(void);

/**
 * @brief Tests whole numbers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_whole(void);

/**
 * @brief Tests a number in a few letters.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_short(void);

/**
 * @brief Tests numbers that stand in a row.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_number_text_row(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 2.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_number_text_show_rows
//   constant: the show block's rows.
static const struct dj_test_case_spec
dj_internal_tests_number_text_show_rows[] =
{
    D_TEST_CASE(d_tests_number_text_decimals,
                "decimals: as many as asked, or as many as say something"),
    D_TEST_CASE(d_tests_number_text_marks,
                "marks: before the decimals, between thousands, and a unit"),
    D_TEST_CASE(d_tests_number_text_powers,
                "powers of ten, where a number is very large or very small"),
    D_TEST_CASE(d_tests_number_text_whole,
                "whole numbers, to the ends of their type"),
    D_TEST_CASE(d_tests_number_text_short,
                "large numbers in a few letters"),
    D_TEST_CASE(d_tests_number_text_row,
                "numbers in a row, all of them in one way")
};

// dj_internal_tests_number_text_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_number_text_blocks[] =
{
    { "show",
      "a number in full",
      dj_internal_tests_number_text_show_rows,
      D_ARRAY_COUNT(dj_internal_tests_number_text_show_rows) }
};

// 2.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_number_text_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_number_text_module =
{
    "number_text",
    "c/text/numeric/number_text.h: numbers as a reader is shown them",
    dj_internal_tests_number_text_blocks,
    D_ARRAY_COUNT(dj_internal_tests_number_text_blocks)
};

// 2.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_number_text_spec(void)
{
    return &dj_internal_tests_number_text_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_NUMERIC_NUMBER_TEXT_TESTS_H
