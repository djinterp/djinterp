/*******************************************************************************
* djinterp [text]                                             str_interp_tests.h
*
*   Unit tests for the string interpolation module (string_interp.h).
*   Tests cover context lifecycle, specifier management, interpolation
* functions, convenience wrappers, and utility functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/str_interp_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.26
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_TEXT_STR_INTERP_TESTS_H
#define DJINTERP_TESTS_C_TEXT_STR_INTERP_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/******************************************************************************
 * TEST CONFIGURATION
 *****************************************************************************/

// D_TEST_INTERP_BUFFER_SIZE
//   constant: standard buffer size for interpolation tests.
#define D_TEST_INTERP_BUFFER_SIZE      512

// D_TEST_INTERP_SMALL_BUFFER
//   constant: deliberately small buffer for overflow tests.
#define D_TEST_INTERP_SMALL_BUFFER     8

/******************************************************************************
 * TEST UTILITY FUNCTIONS
 *****************************************************************************/

/**
 * @brief Tests sets up test environment for string interpolation tests.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_setup(void);

/**
 * @brief Tests cleans up test environment.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_teardown(void);

/******************************************************************************
 * CONTEXT MANAGEMENT TESTS
 *****************************************************************************/

/**
 * @brief Tests d_str_interp_context_new for context creation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_context_new(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_context_free for context destruction.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_context_free(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_context_clear for clearing specifiers.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_context_clear(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all context management tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_context_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * SPECIFIER MANAGEMENT TESTS
 *****************************************************************************/

/**
 * @brief Tests d_str_interp_add_specifier for adding specifiers.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_add_specifier(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_add_specifier_n for explicit-length add.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_add_specifier_n(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_remove_specifier for removing specifiers.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_remove_specifier(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_update_specifier for updating specifier values.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_update_specifier(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_get_specifier for retrieving specifier values.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_get_specifier(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_has_specifier for existence checking.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_has_specifier(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all specifier management tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_specifier_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * INTERPOLATION FUNCTION TESTS
 *****************************************************************************/

/**
 * @brief Tests d_str_interp for buffer-based interpolation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_interp(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_alloc for allocating interpolation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_alloc(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_str_interp_length for length calculation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_length(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all interpolation function tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_interp_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * CONVENIENCE FUNCTION TESTS
 *****************************************************************************/

/**
 * @brief Tests d_str_interp_quick for single-call interpolation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_quick(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all convenience function tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_convenience_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * UTILITY FUNCTION TESTS
 *****************************************************************************/

/**
 * @brief Tests d_str_interp_error_string for error code descriptions.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_error_string(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all utility function tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_utility_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * LINKAGE TESTS
 *****************************************************************************/

/**
 * @brief The linkage block's C++ half, defined in
 *        str_interp_tests_linkage.cpp: interpolates "Hello, %who!" with %who
 *        given "C++", calling the C library from a C++ unit.
 *
 * @param[out] _buffer  the text's destination.
 * @param[in]  _size    the buffer's size in bytes.
 * @return the call's error code, as an int.
 */
D_EXTERN_C
int
d_tests_str_interp_cpp_interp(
    char*  _buffer,
    size_t _size
);

/**
 * @brief Tests str_interp.h's C linkage, from a C++ unit.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_linkage_cpp(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all linkage tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_linkage_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * MASTER TEST RUNNER
 *****************************************************************************/

/**
 * @brief Tests master test runner for all str_interp module tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_str_interp_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_TEXT_STR_INTERP_TESTS_H
