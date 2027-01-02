/*******************************************************************************
* djinterp [container]                               buffer_common_tests_state.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_state.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_clear
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"  // d_buffer_common_clear


/*
d_tests_buffer_common_clear
  Tests the d_buffer_common_clear function.
  Tests the following:
  - NULL count does not crash
  - count is set to zero
*/
bool
d_tests_buffer_common_clear(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "buffer_common_clear");

    bool result = true;

    // test 1: NULL count should not crash
    d_buffer_common_clear(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "clear_null_count",
                               true,
                               "NULL count should not crash");

    // test 2: count set to zero
    size_t count = 42;
    d_buffer_common_clear(&count);
    result &= D_TEST_CHECK_MSG(_suite,
                               "clear_zeroed",
                               count == 0,
                               "Count should be 0 after clear");

    return result;
}

/*
d_tests_buffer_common_is_empty
  Tests the d_buffer_common_is_empty function.
  Tests the following:
  - zero count returns true
  - non-zero count returns false
*/
bool
d_tests_buffer_common_is_empty(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "buffer_common_is_empty");

    bool result = true;

    // test 1: zero count is empty
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_empty_zero",
                               d_container_yes(d_buffer_common_is_empty(0)),
                               "Zero count should return true");

    // test 2: non-zero count is not empty
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_empty_nonzero",
                               d_container_code(d_buffer_common_is_empty(5)) ==
                               D_CONTAINER_STATUS_NO,
                               "Non-zero count should return false");

    return result;
}

/*
d_tests_buffer_common_is_full
  Tests the d_buffer_common_is_full function.
  Tests the following:
  - count < capacity returns false
  - count == capacity returns true
  - count > capacity returns true
*/
bool
d_tests_buffer_common_is_full(
    struct dj_test_suite* _suite
)
{

    d_test_suite_test(_suite,
                      "buffer_common_is_full");

    bool result = true;

    // test 1: count < capacity
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_full_under",
                               d_container_code(d_buffer_common_is_full(3,
                                                                        10)) ==
                               D_CONTAINER_STATUS_NO,
                               "count < capacity should return false");

    // test 2: count == capacity
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_full_equal",
                               d_container_yes(d_buffer_common_is_full(10,
                                                                       10)),
                               "count == capacity should return true");

    // test 3: count > capacity (edge case)
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_full_over",
                               d_container_yes(d_buffer_common_is_full(15,
                                                                       10)),
                               "count > capacity should return true");

    return result;
}

/*
d_tests_buffer_common_utilization
  Tests the d_buffer_common_utilization function.
  Tests the following:
  - zero capacity returns 0.0
  - zero count returns 0.0
  - half-full returns approximately 0.5
  - full returns 1.0
*/
bool
d_tests_buffer_common_utilization(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_utilization");

    bool result = true;

    // test 1: zero capacity
    result &= D_TEST_CHECK_MSG(_suite,
                               "utilization_zero_cap",
                               d_buffer_common_utilization(5,
                                                           0) == 0.0,
                               "Zero capacity should return 0.0");

    // test 2: zero count
    double util = d_buffer_common_utilization(0,
                                              10);
    result &= D_TEST_CHECK_MSG(_suite,
                               "utilization_zero_count",
                               util == 0.0,
                               "Zero count should return 0.0");

    // test 3: half-full
    util   = d_buffer_common_utilization(5,
                                         10);
    result &= D_TEST_CHECK_MSG(_suite,
                               "utilization_half",
                               ( (util > 0.49) &&
                                 (util < 0.51) ),
                               "5/10 should be approximately 0.5");

    // test 4: full
    util   = d_buffer_common_utilization(10,
                                         10);
    result &= D_TEST_CHECK_MSG(_suite,
                               "utilization_full",
                               util == 1.0,
                               "10/10 should return 1.0");

    return result;
}

/*
d_tests_buffer_common_state_all
  Aggregation function that runs all state query tests.
*/
bool
d_tests_buffer_common_state_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_state_all");

    bool result = true;

    result &= d_tests_buffer_common_clear(_suite);
    result &= d_tests_buffer_common_is_empty(_suite);
    result &= d_tests_buffer_common_is_full(_suite);
    result &= d_tests_buffer_common_utilization(_suite);

    return result;
}
