/*******************************************************************************
* djinterp [text]                                             float_text_tests.h
*
* The suite for c/text/float_text.h, in DTest's C spec form: the point printf
* writes, whole texts read as each type with '.' whatever the locale, and the
* shortest text that reads back. A locale whose point is a comma is tried where
* the system has one, and its checks are left out where it has none.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/float_text_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.24
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Reading
    2.  Writing
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_FLOAT_TEXT_TESTS_H
#define DJINTERP_TESTS_C_TEXT_FLOAT_TEXT_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Reading
//------------------------------------------------------------------------------
/**
 * @brief Tests finding the decimal point.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_point(void);

/**
 * @brief Tests reading the forms strto* reads.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_read(void);

/**
 * @brief Tests what is not a whole number.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_read_refused(void);

/**
 * @brief Tests numbers past a type's range.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_range(void);

/**
 * @brief Tests reading and writing under a comma's locale.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_locale(void);

// 1.2    Writing
//------------------------------------------------------------------------------
/**
 * @brief Tests the shortest text.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_shortest(void);

/**
 * @brief Tests each type.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_types(void);

/**
 * @brief Tests a fixed precision.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_precision(void);

/**
 * @brief Tests the shortest text against the slow search.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_fewest(void);

/**
 * @brief Tests a count of decimals.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_fixed(void);

/**
 * @brief Tests the fixed writer against printf.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_fixed_same(void);

/**
 * @brief Tests NaN and the infinities.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_float_text_special(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_float_text_read_rows
//   constant: the reading block's rows.
static const struct dj_test_case_spec
dj_internal_tests_float_text_read_rows[] =
{
    D_TEST_CASE(d_tests_float_text_point,
                "'.' in the C locale, a comma where a locale has one"),
    D_TEST_CASE(d_tests_float_text_read,
                "decimal, hexadecimal, inf and nan; spaces before; a text not "
                "terminated"),
    D_TEST_CASE(d_tests_float_text_read_refused,
                "empty, trailing bytes, a NUL, a comma; a long text through "
                "the heap"),
    D_TEST_CASE(d_tests_float_text_range,
                "out of range for a float but not a double; past every type"),
    D_TEST_CASE(d_tests_float_text_locale,
                "'.' read and written, the locale's comma refused")
};

// dj_internal_tests_float_text_write_rows
//   constant: the writing block's rows.
static const struct dj_test_case_spec
dj_internal_tests_float_text_write_rows[] =
{
    D_TEST_CASE(d_tests_float_text_shortest,
                "0.1, a third, 100, 1e21, the least subnormal, as few digits "
                "as read back"),
    D_TEST_CASE(d_tests_float_text_types,
                "a float, a double and a long double each read back as "
                "themselves"),
    D_TEST_CASE(d_tests_float_text_precision,
                "%.<n>g's digits, and an exponent of two digits"),
    D_TEST_CASE(d_tests_float_text_fewest,
                "no fewer digits read back, over a spread of values, "
                "subnormals too"),
    D_TEST_CASE(d_tests_float_text_fixed,
                "decimals kept or trimmed, a zero's sign, the ends of the "
                "range, no room"),
    D_TEST_CASE(d_tests_float_text_fixed_same,
                "%.<n>f's text to the byte, ties and near ties among them"),
    D_TEST_CASE(d_tests_float_text_special,
                "nan, -nan, inf and -inf on every runtime")
};

// dj_internal_tests_float_text_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_float_text_blocks[] =
{
    { "read",
      "whole texts read as each type",
      dj_internal_tests_float_text_read_rows,
      D_ARRAY_COUNT(dj_internal_tests_float_text_read_rows) },
    { "write",
      "the shortest text that reads back, and fixed precisions",
      dj_internal_tests_float_text_write_rows,
      D_ARRAY_COUNT(dj_internal_tests_float_text_write_rows) }
};

// dj_internal_tests_float_text_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_float_text_module =
{
    "float_text",
    "c/text/float_text.h: floating-point text in C's spelling",
    dj_internal_tests_float_text_blocks,
    D_ARRAY_COUNT(dj_internal_tests_float_text_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_float_text_spec(void)
{
    return &dj_internal_tests_float_text_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_FLOAT_TEXT_TESTS_H
