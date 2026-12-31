/*******************************************************************************
* djinterp [text]                                          text_template_tests.h
*
*   Unit tests for the text template module (text_template.h).
*   Tests cover template lifecycle, marker configuration, binding management,
* rendering (including nested template expansion), key wrapping utility,
* and utility functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_template_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_TEXT_TEMPLATE_TESTS_H
#define DJINTERP_TESTS_C_TEXT_TEMPLATE_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/******************************************************************************
 * TEST CONFIGURATION
 *****************************************************************************/

// D_TEST_TMPL_BUFFER_SIZE
//   constant: standard buffer size for template tests.
#define D_TEST_TMPL_BUFFER_SIZE      512

// D_TEST_TMPL_SMALL_BUFFER
//   constant: deliberately small buffer for overflow tests.
#define D_TEST_TMPL_SMALL_BUFFER     8

/******************************************************************************
 * TEST UTILITY FUNCTIONS
 *****************************************************************************/

/**
 * @brief Tests sets up test environment for text template tests.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_setup(void);

/**
 * @brief Tests cleans up test environment.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_teardown(void);

/******************************************************************************
 * TEMPLATE LIFECYCLE TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_new for default template creation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_new(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_new_with_markers for custom-marker creation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_new_with_markers(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_free for template destruction.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_free(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_clear for clearing bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_clear(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all template lifecycle tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_lifecycle_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * MARKER CONFIGURATION TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_set_markers for changing markers post-creation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_set_markers(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_get_prefix for prefix retrieval.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_get_prefix(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_get_suffix for suffix retrieval.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_get_suffix(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all marker configuration tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_marker_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * BINDING MANAGEMENT TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_bind_string for adding string bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_bind_string(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_bind_string_n for explicit-length binding.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_bind_string_n(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_bind_template for nested template bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_bind_template(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_bind_function for function callback bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_bind_function(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_bind_list for list iteration bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_bind_list(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_unbind for removing bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_unbind(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_update_string for updating binding values.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_update_string(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests binding a key that is already bound, by each bind function and
 *        by d_text_template_update_string.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_rebind(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_has_binding for existence checking.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_has_binding(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_binding_count for querying binding count.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_binding_count(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all binding management tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_binding_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * RENDERING TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_render for buffer-based rendering.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_render_alloc for allocating render.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_alloc(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_render_length for output length calculation.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_length(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests rendering with nested template bindings.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_nested(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests the format a template has where another one holds it.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_format(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests texts longer than the template once measured them.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_long(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all rendering tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_render_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * KEY WRAPPING TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_wrap_keys for buffer-based key wrapping.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_wrap_keys(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_text_template_wrap_keys_alloc for allocating key wrapping.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_wrap_keys_alloc(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all key wrapping tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_wrap_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * UTILITY FUNCTION TESTS
 *****************************************************************************/

/**
 * @brief Tests d_text_template_error_string for error code descriptions.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_error_string(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all utility function tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_utility_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * LINKAGE TESTS
 *****************************************************************************/

/**
 * @brief The linkage block's C++ half, defined in
 *        text_template_tests_linkage.cpp: renders "Hello, {name}!" with name
 *        bound to "C++", calling the C library from a C++ unit.
 *
 * @param[out] _buffer  the text's destination.
 * @param[in]  _size    the buffer's size in bytes.
 * @return the call's error code, as an int.
 */
D_EXTERN_C
int
d_tests_text_template_cpp_render(
    char*  _buffer,
    size_t _size
);

/**
 * @brief Tests text_template.h's C linkage, from a C++ unit.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_linkage_cpp(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs all linkage tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_linkage_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * MASTER TEST RUNNER
 *****************************************************************************/

/**
 * @brief Tests master test runner for all DTextTemplate module tests.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check passed, else false.
 */
bool
d_tests_text_template_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_TEXT_TEMPLATE_TESTS_H
