/*******************************************************************************
* djinterp [text]                                           command_line_tests.h
*
* The suite for c/text/command_line.h, in DTest's C spec form: each set of
* rules' splitting, its quoting, and random words of every byte quoted and
* split back whole by the same rules.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/command_line_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Splitting
    2.  Quoting
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_COMMAND_LINE_TESTS_H
#define DJINTERP_TESTS_C_TEXT_COMMAND_LINE_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/command_line.h"  // d_command_line_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Splitting
//------------------------------------------------------------------------------
/**
 * @brief Tests a POSIX shell's words.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_posix(void);

/**
 * @brief Tests the C runtime's arguments.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_windows(void);

/**
 * @brief Tests GNU's arguments.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_gnu(void);

/**
 * @brief Tests a refusal and bad arguments.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_refusal(void);

// 1.2    Quoting
//------------------------------------------------------------------------------
/**
 * @brief Tests each set of rules' quoting.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_quote(void);

/**
 * @brief Tests random words quoted and split back.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_command_line_round_trip(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_command_line_split_rows
//   constant: the splitting block's rows.
static const struct dj_test_case_spec
dj_internal_tests_command_line_split_rows[] =
{
    D_TEST_CASE(d_tests_command_line_posix,
                "quotes, escapes, empty quotes, a joined line, and unclosed "
                "quotes"),
    D_TEST_CASE(d_tests_command_line_windows,
                "backslash runs before quotes, doubled quotes, a program's "
                "name, line breaks"),
    D_TEST_CASE(d_tests_command_line_gnu,
                "both quotes, a backslash inside them, and whitespace alone"),
    D_TEST_CASE(d_tests_command_line_refusal,
                "a caller that refuses stops the split; a bad style or NULL "
                "text")
};

// dj_internal_tests_command_line_quote_rows
//   constant: the quoting block's rows.
static const struct dj_test_case_spec
dj_internal_tests_command_line_quote_rows[] =
{
    D_TEST_CASE(d_tests_command_line_quote,
                "as it is where safe, quoted otherwise, and quoted always "
                "where asked"),
    D_TEST_CASE(d_tests_command_line_round_trip,
                "every byte but NUL, by each set of rules, comes back as one "
                "word")
};

// dj_internal_tests_command_line_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_command_line_blocks[] =
{
    { "split",
      "each set of rules' words",
      dj_internal_tests_command_line_split_rows,
      D_ARRAY_COUNT(dj_internal_tests_command_line_split_rows) },
    { "quote",
      "words written to come back whole",
      dj_internal_tests_command_line_quote_rows,
      D_ARRAY_COUNT(dj_internal_tests_command_line_quote_rows) }
};

// dj_internal_tests_command_line_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_command_line_module =
{
    "command_line",
    "c/text/command_line.h: command lines split and quoted",
    dj_internal_tests_command_line_blocks,
    D_ARRAY_COUNT(dj_internal_tests_command_line_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_command_line_spec(void)
{
    return &dj_internal_tests_command_line_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_COMMAND_LINE_TESTS_H
