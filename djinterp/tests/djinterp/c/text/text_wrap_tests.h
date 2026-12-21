/*******************************************************************************
* djinterp [text]                                              text_wrap_tests.h
*
* The suite for c/text/text_wrap.h, in DTest's C spec form: words read as `>>`
* reads them, a line wrapped to a width with its indent, and a text indented a
* line at a time.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_wrap_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Wrapping
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_TEXT_WRAP_TESTS_H
#define DJINTERP_TESTS_C_TEXT_TEXT_WRAP_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/text_wrap.h"  // d_text_wrap_words
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Wrapping
//------------------------------------------------------------------------------
/**
 * @brief Tests reading words.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_wrap_words(void);

/**
 * @brief Tests wrapping to a width.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_wrap_wrap(void);

/**
 * @brief Tests indenting a text.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_wrap_indent(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_text_wrap_wrap_rows
//   constant: the wrapping block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_wrap_wrap_rows[] =
{
    D_TEST_CASE(d_tests_text_wrap_words,
                "the C locale's six spaces between them; none left"),
    D_TEST_CASE(d_tests_text_wrap_wrap,
                "words rejoined by single spaces, a line feed and the indent "
                "before one that would not fit, a long word alone"),
    D_TEST_CASE(d_tests_text_wrap_indent,
                "each line holding a byte indented, empty lines left alone, "
                "the last line without a feed")
};

// dj_internal_tests_text_wrap_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_text_wrap_blocks[] =
{
    { "wrap",
      "words, wrapped lines and indents",
      dj_internal_tests_text_wrap_wrap_rows,
      D_ARRAY_COUNT(dj_internal_tests_text_wrap_wrap_rows) }
};

// dj_internal_tests_text_wrap_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_text_wrap_module =
{
    "text_wrap",
    "c/text/text_wrap.h: plain text wrapped and indented",
    dj_internal_tests_text_wrap_blocks,
    D_ARRAY_COUNT(dj_internal_tests_text_wrap_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_text_wrap_spec(void)
{
    return &dj_internal_tests_text_wrap_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_TEXT_WRAP_TESTS_H
