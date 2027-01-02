/*******************************************************************************
* djinterp [container]                                buffer_common_tests_copy.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_copy.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_copy_to
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"  // d_buffer_common_copy_to


/*
d_tests_buffer_common_copy_to
  Tests the d_buffer_common_copy_to function.
  Tests the following:
  - NULL source rejection
  - NULL destination rejection
  - zero element_size rejection
  - successful full copy
  - destination smaller than source truncates
  - copied_count output is correct
  - NULL copied_count is tolerated
*/
bool
d_tests_buffer_common_copy_to(
    struct dj_test_suite* _suite
)
{
    int source[5] = {10, 20, 30, 40, 50};
    int dest[10]  = {0};

    d_test_suite_test(_suite,
                      "buffer_common_copy_to");

    bool result = true;

    size_t copied = 0;

    // test 1: NULL source should fail
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_null_source",
                         d_container_code(d_buffer_common_copy_to(NULL,
                                                                  5,
                                                                  sizeof(int),
                                                                  dest,
                                                                  10,
                                                                  &copied)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL source should return false");

    // test 2: NULL destination should fail
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_null_dest",
                         d_container_code(d_buffer_common_copy_to(source,
                                                                  5,
                                                                  sizeof(int),
                                                                  NULL,
                                                                  10,
                                                                  &copied)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL destination should return false");

    // test 3: zero element_size should fail
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_zero_size",
                         d_container_code(d_buffer_common_copy_to(source,
                                                                  5,
                                                                  0,
                                                                  dest,
                                                                  10,
                                                                  &copied)) ==
                         D_CONTAINER_STATUS_INVALID_ARGUMENT,
                         "Zero element_size should return false");

    // test 4: successful full copy
    d_memset(dest,
             0,
             sizeof(dest));
    copied = 0;
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_success",
                         d_container_ok(d_buffer_common_copy_to(source,
                                                                5,
                                                                sizeof(int),
                                                                dest,
                                                                10,
                                                                &copied)),
                         "Full copy should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_copied_count",
                               copied == 5,
                               "Copied count should be 5");

    {
        bool correct = ( (dest[0] == 10)  &&
                         (dest[1] == 20)  &&
                         (dest[2] == 30)  &&
                         (dest[3] == 40)  &&
                         (dest[4] == 50) );

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_values",
                                   correct,
                                   "Copied values should match source");
    }

    // test 5: destination smaller truncates
    d_memset(dest,
             0,
             sizeof(dest));
    copied = 0;
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_truncate_success",
                         d_container_ok(d_buffer_common_copy_to(source,
                                                                5,
                                                                sizeof(int),
                                                                dest,
                                                                3,
                                                                &copied)),
                         "Truncated copy should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_truncate_count",
                               copied == 3,
                               "Truncated copied count should be 3");

    {
        bool correct = ( (dest[0] == 10)  &&
                         (dest[1] == 20)  &&
                         (dest[2] == 30) );

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "copy_to_truncate_values",
                      correct,
                      "Truncated values should be first 3 source elements");
    }

    // test 6: NULL copied_count tolerated
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "copy_to_null_copied_count",
                         d_container_ok(d_buffer_common_copy_to(source,
                                                                5,
                                                                sizeof(int),
                                                                dest,
                                                                10,
                                                                NULL)),
                         "NULL copied_count should be tolerated");

    return result;
}

/*
d_tests_buffer_common_copy_range_to
  Tests the d_buffer_common_copy_range_to function.
  Tests the following:
  - NULL source rejection
  - NULL destination rejection
  - zero element_size rejection
  - invalid range (start > end) rejection
  - range exceeding source count rejection
  - successful range copy
  - destination truncation on small capacity
  - NULL copied_count tolerated
*/
bool
d_tests_buffer_common_copy_range_to(
    struct dj_test_suite* _suite
)
{
    int source[5] = {10, 20, 30, 40, 50};
    int dest[10]  = {0};

    d_test_suite_test(_suite,
                      "buffer_common_copy_range_to");

    bool result = true;

    size_t copied = 0;

    // test 1: NULL source should fail
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_null_source",
                  d_container_code(d_buffer_common_copy_range_to(NULL,
                                                                 5,
                                                                 sizeof(int),
                                                                 1,
                                                                 3,
                                                                 dest,
                                                                 10,
                                                                 &copied)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT,
                  "NULL source should return false");

    // test 2: NULL destination should fail
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_null_dest",
                  d_container_code(d_buffer_common_copy_range_to(source,
                                                                 5,
                                                                 sizeof(int),
                                                                 1,
                                                                 3,
                                                                 NULL,
                                                                 10,
                                                                 &copied)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT,
                  "NULL destination should return false");

    // test 3: invalid range (start > end)
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_invalid",
                  d_container_code(d_buffer_common_copy_range_to(source,
                                                                 5,
                                                                 sizeof(int),
                                                                 3,
                                                                 1,
                                                                 dest,
                                                                 10,
                                                                 &copied)) ==
                  D_CONTAINER_STATUS_INDEX_RANGE,
                  "start > end should return false");

    // test 4: range exceeding source
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_exceeds",
                  d_container_code(d_buffer_common_copy_range_to(source,
                                                                 5,
                                                                 sizeof(int),
                                                                 0,
                                                                 100,
                                                                 dest,
                                                                 10,
                                                                 &copied)) ==
                  D_CONTAINER_STATUS_INDEX_RANGE,
                  "Range exceeding source should return false");

    // test 5: successful range copy [1, 4)
    d_memset(dest,
             0,
             sizeof(dest));
    copied = 0;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_success",
                  d_container_ok(d_buffer_common_copy_range_to(source,
                                                               5,
                                                               sizeof(int),
                                                               1,
                                                               4,
                                                               dest,
                                                               10,
                                                               &copied)),
                  "Range copy [1,4) should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_range_copied_count",
                               copied == 3,
                               "Copied count should be 3");

    {
        bool correct = ( (dest[0] == 20)  &&
                         (dest[1] == 30)  &&
                         (dest[2] == 40) );

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_range_values",
                                   correct,
                                   "Copied values should be [20, 30, 40]");
    }

    // test 6: destination truncation
    d_memset(dest,
             0,
             sizeof(dest));
    copied = 0;
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_truncate_success",
                  d_container_ok(d_buffer_common_copy_range_to(source,
                                                               5,
                                                               sizeof(int),
                                                               0,
                                                               5,
                                                               dest,
                                                               2,
                                                               &copied)),
                  "Truncated range copy should succeed");

    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_range_truncate_count",
                               copied == 2,
                               "Truncated count should be 2");

    // test 7: NULL copied_count tolerated
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_range_null_copied_count",
                  d_container_ok(d_buffer_common_copy_range_to(source,
                                                               5,
                                                               sizeof(int),
                                                               1,
                                                               3,
                                                               dest,
                                                               10,
                                                               NULL)),
                  "NULL copied_count should be tolerated");

    return result;
}

/*
d_tests_buffer_common_copy_all
  Aggregation function that runs all copy tests.
*/
bool
d_tests_buffer_common_copy_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_copy_all");

    bool result = true;

    result &= d_tests_buffer_common_copy_to(_suite);
    result &= d_tests_buffer_common_copy_range_to(_suite);

    return result;
}
