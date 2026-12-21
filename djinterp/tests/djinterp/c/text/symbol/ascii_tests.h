/*******************************************************************************
* djinterp [text]                                                  ascii_tests.h
*
* The suite for c/text/symbol/ascii.h, in DTest's C spec form: every class and
* both case conversions against <ctype.h> in the "C" locale, for all 256 byte
* values, which also holds that no byte above 0x7F is in any class or changes
* case.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/symbol/ascii_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.30
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_SYMBOL_ASCII_TESTS_H
#define DJINTERP_TESTS_C_TEXT_SYMBOL_ASCII_TESTS_H 1
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/text/symbol/ascii.h"  // d_ascii_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

/**
 * @brief Tests the classes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_ascii_classes(void);

/**
 * @brief Tests case.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_ascii_case(void);

/**
 * @brief Tests fixed points.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_ascii_fixed(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_ascii_rows
//   constant: the block's rows.
static const struct dj_test_case_spec dj_internal_tests_ascii_rows[] =
{
    D_TEST_CASE(d_tests_ascii_classes,
                "each of the nine classes agrees with <ctype.h> on every byte"),
    D_TEST_CASE(d_tests_ascii_case,
                "to_upper and to_lower agree with toupper and tolower"),
    D_TEST_CASE(d_tests_ascii_fixed,
                "a few fixed points, whatever the reference says")
};

// dj_internal_tests_ascii_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_ascii_blocks[] =
{
    { "ascii",
      "classes and case, against the \"C\" locale",
      dj_internal_tests_ascii_rows,
      sizeof(dj_internal_tests_ascii_rows) /
      sizeof(dj_internal_tests_ascii_rows[0]) }
};

// dj_internal_tests_ascii_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_ascii_module =
{
    "ascii",
    "c/text/symbol: ASCII's classes and case, with no locale",
    dj_internal_tests_ascii_blocks,
    sizeof(dj_internal_tests_ascii_blocks) /
    sizeof(dj_internal_tests_ascii_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_ascii_spec(void)
{
    return &dj_internal_tests_ascii_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_SYMBOL_ASCII_TESTS_H
