/*******************************************************************************
* djinterp [text]                                            text_lineup_tests.h
*
*   Unit tests for the text_lineup module (text lineup and formatting
* utilities). Tests cover the lightweight dj_text_buffer used for output
* accumulation, the dj_string_array token container, and the core
* d_text_lineup formatting engine with its full set of behavior flags.
* Converted from the standalone tier to DTest's C face on 2026.11.09; the
* entry point is d_tests_text_lineup_run_all.
*
*   The module was restored on 2026.11.09 (the owner's copy of 2025.12.17,
* ported): the template is dj_text_lineup_template, its flags are
* D_TEXT_LINEUP_FLAG_*, and the buffer is the container module's
* dj_text_buffer, read through its data and count. The suite's old section 1
* tested a text buffer API of the 2025 tree that the container module no
* longer has (append, append_s, prepend, write_over); the container's
* text_buffer suites test the buffer, so section 1 is gone and the sections
* keep their numbers, 2 and 3.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_lineup_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.01.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_TEXT_LINEUP_TESTS_H
#define DJINTERP_TESTS_C_TEXT_LINEUP_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../inc/djinterp/c/string_fn.h"                // d_strequals, d_strcontains
#include "../../../../inc/djinterp/c/text/text_lineup.h"         // d_text_lineup


/******************************************************************************
 * TEST CONFIGURATION
 *****************************************************************************/

// D_TEST_LINEUP_BUF_CAPACITY
//   constant: default initial capacity for test text buffers.
#define D_TEST_LINEUP_BUF_CAPACITY      256

// D_TEST_LINEUP_SMALL_CAPACITY
//   constant: small capacity for growth and overflow tests.
#define D_TEST_LINEUP_SMALL_CAPACITY    8

// D_TEST_LINEUP_LINE_WIDTH
//   constant: default line width for lineup formatting tests.
#define D_TEST_LINEUP_LINE_WIDTH        60

// D_TEST_LINEUP_NARROW_WIDTH
//   constant: narrow line width to force multi-line wrapping.
#define D_TEST_LINEUP_NARROW_WIDTH      20

// D_TEST_LINEUP_TOKEN_SHORT
//   constant: short token string used in array and lineup tests.
#define D_TEST_LINEUP_TOKEN_SHORT       "abc"

// D_TEST_LINEUP_TOKEN_LONG
//   constant: longer token string for max-length calculations.
#define D_TEST_LINEUP_TOKEN_LONG        "abcdefgh"

// D_TEST_LINEUP_SEPARATOR
//   constant: separator string used in lineup tests.
#define D_TEST_LINEUP_SEPARATOR         ", "

// D_TEST_LINEUP_PREFIX
//   constant: prefix string for first-line tests.
#define D_TEST_LINEUP_PREFIX            "{ "

// D_TEST_LINEUP_SUFFIX
//   constant: suffix string for last-line tests.
#define D_TEST_LINEUP_SUFFIX            " }"

// D_TEST_LINEUP_LINE_PREFIX
//   constant: per-line prefix used in multi-line tests.
#define D_TEST_LINEUP_LINE_PREFIX       "  "

// D_TEST_LINEUP_LINE_SUFFIX
//   constant: per-line suffix (e.g., trailing backslash).
#define D_TEST_LINEUP_LINE_SUFFIX       " //"

// D_TEST_LINEUP_STRNLEN_MAX
//   constant: upper bound passed to d_strnlen in test assertions.
#define D_TEST_LINEUP_STRNLEN_MAX       4096

/******************************************************************************
 * TEST UTILITY FUNCTIONS
 *****************************************************************************/

/**
 * @brief Tests sets up the test environment for text_lineup tests.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_setup(void);

/**
 * @brief Tests cleans up the test environment.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_teardown(void);

/**
 * @brief A dj_text_buffer for a test, from d_text_buffer_new.
 *
 * @param[in] _capacity  the bytes to start with.
 * @return the buffer, or NULL without memory.
 */
struct dj_text_buffer*
d_tests_text_lineup_make_buffer(
    size_t _capacity
);

/**
 * @brief A dj_string_array holding the strings given.
 *
 * @param[in] _count  how many strings follow, each a const char*.
 * @return the array, or NULL without memory.
 */
struct dj_string_array*
d_tests_text_lineup_make_token_array(
    size_t _count,
    ...
);

/**
 * @brief A lineup template from its fields.
 *
 * @param[in] _tokens           the tokens.
 * @param[in] _separator        between tokens; NULL for none.
 * @param[in] _sep_before       a separator before the first token.
 * @param[in] _sep_after        a separator after the last.
 * @param[in] _line_prefix      before each line after the first; NULL for none.
 * @param[in] _line_suffix      after each line but the last; NULL for none.
 * @param[in] _min_token_width  the least slot width.
 * @param[in] _flags            dj_text_lineup_flag values.
 * @return the template, borrowing what it is given.
 */
struct dj_text_lineup_template
d_tests_text_lineup_make_template(
    struct dj_string_array* _tokens,
    const char*             _separator,
    bool                    _sep_before,
    bool                    _sep_after,
    const char*             _line_prefix,
    const char*             _line_suffix,
    size_t                  _min_token_width,
    uint32_t                _flags
);

/******************************************************************************
 * SECTION II: dj_string_array OPERATIONS
 *****************************************************************************/

// d_string_array_new tests
/**
 * @brief Tests d_string_array_new for correct array allocation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_new(
    struct dj_test_suite* _suite
);

// d_string_array_reserve tests
/**
 * @brief Tests d_string_array_reserve for capacity growth.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_reserve(
    struct dj_test_suite* _suite
);

// d_string_array_append tests
/**
 * @brief Tests d_string_array_append for correct string insertion.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_append(
    struct dj_test_suite* _suite
);

// d_string_array_generate_series tests
/**
 * @brief Tests d_string_array_generate_series for correct token generation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_generate_series(
    struct dj_test_suite* _suite
);

// d_string_array_generate_series_capacity tests
/**
 * @brief Tests d_string_array_generate_series_capacity for extra-capacity
 *        allocation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_generate_series_capacity(
    struct dj_test_suite* _suite
);

// section 2 aggregator
/**
 * @brief Runs all dj_string_array tests (section 2).
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_string_array_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * SECTION III: d_text_lineup
 *****************************************************************************/

// null / invalid input rejection
/**
 * @brief Tests d_text_lineup rejection of invalid arguments.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_null_inputs(
    struct dj_test_suite* _suite
);

// zero line_width (no-wrap) output
/**
 * @brief Tests d_text_lineup with line_width == 0 (no wrapping).
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_no_wrap(
    struct dj_test_suite* _suite
);

// line-wrapping over multiple rows
/**
 * @brief Tests d_text_lineup multi-line wrapping behaviour.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_wrapping(
    struct dj_test_suite* _suite
);

// first-line prefix / last-line suffix
/**
 * @brief Tests d_text_lineup first-line prefix and last-line suffix.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_prefix_suffix(
    struct dj_test_suite* _suite
);

// per-line prefix / per-line suffix
/**
 * @brief Tests d_text_lineup per-line prefix and per-line suffix.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_line_prefix_suffix(
    struct dj_test_suite* _suite
);

// separator_before / separator_after
/**
 * @brief Tests separator placement across all relevant combinations.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_separators(
    struct dj_test_suite* _suite
);

// token alignment flags (left, center, right/default)
/**
 * @brief Tests TOKEN_ALIGN_LEFT, TOKEN_ALIGN_CENTER, and default (right)
 *        alignment.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_token_alignment(
    struct dj_test_suite* _suite
);

// behavior flags (right-align line suffix, suffix after suffix, etc.)
/**
 * @brief Tests the remaining dj_text_lineup_flag values.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_flags(
    struct dj_test_suite* _suite
);

// min_token_width enforcement
/**
 * @brief Tests min_token_width enforcement.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_min_token_width(
    struct dj_test_suite* _suite
);

// indent_prefix / outdent_suffix parameters
/**
 * @brief Tests the _indent_prefix and _outdent_suffix parameters of
 *        d_text_lineup.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_indent_outdent(
    struct dj_test_suite* _suite
);

// section 3 aggregator
/**
 * @brief Runs all d_text_lineup tests (section 3).
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_lineup_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * MASTER TEST RUNNER
 *****************************************************************************/

// master runner for all text_lineup module tests
/**
 * @brief Tests master test runner for all text_lineup module tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_lineup_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_TEXT_LINEUP_TESTS_H
