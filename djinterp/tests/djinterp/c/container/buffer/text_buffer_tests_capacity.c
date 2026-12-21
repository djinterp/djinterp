/*******************************************************************************
* djinterp [container]                              text_buffer_tests_capacity.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_capacity.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_ensure_capacity
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_text_buffer_ensure_capacity
  Tests the d_text_buffer_ensure_capacity function.
  Tests the following:
  - NULL buffer returns false
  - requesting less than current capacity succeeds without reallocation
  - requesting more than current capacity grows the buffer
  - data integrity preserved after growth
  - capacity is at least the requested amount
*/
bool
d_tests_text_buffer_ensure_capacity(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    d_test_suite_test(_suite,
                      "text_buffer_ensure_capacity");

    result &= D_TEST_CHECK_MSG(_suite,
                               "ensure_cap_null",
                               d_container_code(d_text_buffer_ensure_capacity(
                                                    NULL,
                                                    100)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    char* got_char = NULL;

    if (buffer)
    {
        size_t old_cap = d_text_buffer_capacity(buffer);

        // test 2: request less than current
        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_less",
                                   d_container_ok(d_text_buffer_ensure_capacity(
                                                      buffer,
                                                      1)),
                                   "Requesting less should succeed");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "ensure_cap_less_unchanged",
                      d_text_buffer_capacity(buffer) == old_cap,
                      "Capacity should not change for smaller request");

        // test 3: request much more than current
        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_grow",
                                   d_container_ok(d_text_buffer_ensure_capacity(
                                                      buffer,
                                                      1024)),
                                   "Growing capacity should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_grow_size",
                                   d_text_buffer_capacity(buffer) >= 1024,
                                   "Capacity should be at least 1024");

        // test 4: data integrity
        result &= D_TEST_CHECK_MSG(_suite,
                                   "ensure_cap_data_intact",
                                   ( (d_text_buffer_length(buffer) == 5) &&
                                     ( (d_container_yes(
                                            d_text_buffer_get_string(
                                                buffer,
                                                &got_char))) &&
                                       (d_strcasecmp(got_char,
                                                     "Hello") == 0) ) ),
                                   "Data should be intact after growth");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_resize_to_fit
  Tests the d_text_buffer_resize_to_fit function.
  Tests the following:
  - NULL buffer returns false
  - buffer with excess capacity is shrunk
  - capacity after shrink is approximately count + 1
  - data integrity preserved after shrink
*/
bool
d_tests_text_buffer_resize_to_fit(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    d_test_suite_test(_suite,
                      "text_buffer_resize_to_fit");

    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_fit_null",
                               d_container_code(d_text_buffer_resize_to_fit(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // create buffer with large initial capacity
    (void)d_text_buffer_new(1024,
                            &buffer);

    char* got_char = NULL;

    if (buffer)
    {
        // add small amount of data
        d_text_buffer_append_string(buffer,
                                    "Hi");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fit_precondition",
                                   d_text_buffer_capacity(buffer) >= 1024,
                                   "Capacity should be >= 1024 before shrink");

        // test 2: shrink to fit
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fit_success",
                                   d_container_ok(d_text_buffer_resize_to_fit(
                                                      buffer)),
                                   "Resize to fit should succeed");

        // test 3: capacity should be reduced
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fit_smaller",
                                   d_text_buffer_capacity(buffer) < 1024,
                                   "Capacity should be smaller after shrink");

        // test 4: data intact
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fit_data",
                                   ( (d_text_buffer_length(buffer) == 2) &&
                                     ( (d_container_yes(
                                            d_text_buffer_get_string(
                                                buffer,
                                                &got_char))) &&
                                       (d_strcasecmp(got_char,
                                                     "Hi") == 0) ) ),
                                   "Data should be intact after shrink");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_reserve
  Tests the d_text_buffer_reserve function.
  Tests the following:
  - NULL buffer returns false
  - zero additional capacity succeeds
  - reserving additional space grows capacity
  - data integrity preserved
*/
bool
d_tests_text_buffer_reserve(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    // test 1: NULL buffer
    d_test_suite_test(_suite,
                      "text_buffer_reserve");

    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_null",
                               d_container_code(d_text_buffer_reserve(NULL,
                                                                      100)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Test",
                                        &buffer);

    char* got_char = NULL;

    if (buffer)
    {
        size_t old_cap = d_text_buffer_capacity(buffer);

        // test 2: zero additional
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_zero",
                                   d_container_ok(d_text_buffer_reserve(buffer,
                                                                        0)),
                                   "Zero additional should succeed");

        // test 3: reserve additional space
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_grow",
                                   d_container_ok(d_text_buffer_reserve(buffer,
                                                                        500)),
                                   "Reserving additional space should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_grow_size",
                                   d_text_buffer_capacity(
                                       buffer) >= (old_cap + 500),
                                   "Capacity should grow by at least 500");

        // test 4: data intact
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_data_intact",
                                   ( (d_text_buffer_length(buffer) == 4) &&
                                     ( (d_container_yes(
                                            d_text_buffer_get_string(
                                                buffer,
                                                &got_char))) &&
                                       (d_strcasecmp(got_char,
                                                     "Test") == 0) ) ),
                                   "Data should be intact after reserve");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_capacity_all
  Aggregation function that runs all capacity management tests.
*/
bool
d_tests_text_buffer_capacity_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "text_buffer_capacity_all");

    return d_tests_text_buffer_ensure_capacity(_suite)  &&
           d_tests_text_buffer_resize_to_fit(_suite)    &&
           d_tests_text_buffer_reserve(_suite);
}
