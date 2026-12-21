/*******************************************************************************
* djinterp [container]                                 ptr_vector_tests_search.c
*
*   Unit tests for ptr_vector search functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_search.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_find
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


static int g_search_test_values[] = {10, 20, 30, 20, 50, 20};

/**
 * @brief Orders two ints, as a comparator; a missing operand sorts first.
 *
 * @param[in] _a  the first int; may be NULL.
 * @param[in] _b  the second int; may be NULL.
 * @return -1, 0 or 1 as *_a is less than, equal to or greater than *_b; two
 *         NULL operands are equal.
 */
static
int
int_ptr_comparator(
    const void* _a,
    const void* _b
)
{
    if ( (!_a) &&
         (!_b) ) return 0;
    if (!_a) return -1;
    if (!_b) return 1;
    int val_a = *(const int*)_a;
    int val_b = *(const int*)_b;

    return (val_a > val_b) - (val_a < val_b);
}

/*
d_tests_ptr_vector_find
  Tests d_ptr_vector_find.
  Tests the following:
  - NULL vector should return -1
  - find existing value
*/
bool
d_tests_ptr_vector_find(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_find");

    bool result = true;

    // test 1: NULL vector should return -1
    int search_val = 20;

    size_t at = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "find_null_vector",
                               d_container_code(d_ptr_vector_find(
                                                    NULL,
                                                    &search_val,
                                                    int_ptr_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return -1");

    struct dj_ptr_vector* vec = NULL;

    // test 2: find existing value
    (void)d_ptr_vector_new_from_args(6,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2],
                                     &g_search_test_values[3],
                                     &g_search_test_values[4],
                                     &g_search_test_values[5]);
    if (vec)
    {
        search_val = 20;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_first_occurrence",
                                   ( (d_container_yes(d_ptr_vector_find(
                                                          vec,
                                                          &search_val,
                                                          int_ptr_comparator,
                                                          &at))) &&
                                     (at == 1) ),
                                   "Find 20 should return index 1");

        search_val = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_not_found",
                                   d_container_code(
                                       d_ptr_vector_find(
                                           vec,
                                           &search_val,
                                           int_ptr_comparator,
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "Find non-existent should return -1");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_find_last
  Tests d_ptr_vector_find_last.
  Tests the following:
  - NULL vector should return -1
  - find last occurrence
*/
bool
d_tests_ptr_vector_find_last(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_find_last");

    bool result = true;

    // test 1: NULL vector should return -1
    int search_val = 20;

    size_t at = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "find_last_null_vector",
                               d_container_code(d_ptr_vector_find_last(
                                                    NULL,
                                                    &search_val,
                                                    int_ptr_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return -1");

    struct dj_ptr_vector* vec = NULL;

    // test 2: find last occurrence
    (void)d_ptr_vector_new_from_args(6,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2],
                                     &g_search_test_values[3],
                                     &g_search_test_values[4],
                                     &g_search_test_values[5]);
    if (vec)
    {
        search_val = 20;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_last_occurrence",
                                   ( (d_container_yes(d_ptr_vector_find_last(
                                                          vec,
                                                          &search_val,
                                                          int_ptr_comparator,
                                                          &at))) &&
                                     (at == 5) ),
                                   "Find last 20 should return index 5");

        search_val = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_last_single",
                                   ( (d_container_yes(d_ptr_vector_find_last(
                                                          vec,
                                                          &search_val,
                                                          int_ptr_comparator,
                                                          &at))) &&
                                     (at == 0) ),
                                   "Find last 10 should return index 0");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_find_ptr
  Tests d_ptr_vector_find_ptr.
  Tests the following:
  - NULL vector should return -1
  - find by pointer identity
*/
bool
d_tests_ptr_vector_find_ptr(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_find_ptr");

    bool result    = true;
    int  other_val = 20;

    size_t at = 0;

    // test 1: NULL vector should return -1
    result &= D_TEST_CHECK_MSG(_suite,
                               "find_ptr_null_vector",
                               d_container_code(d_ptr_vector_find_ptr(
                                                    NULL,
                                                    &g_search_test_values[0],
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return -1");

    struct dj_ptr_vector* vec = NULL;

    // test 2: find by pointer identity
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_ptr_found",
                                   ( (d_container_yes(
                                          d_ptr_vector_find_ptr(
                                              vec,
                                              &g_search_test_values[1],
                                              &at))) &&
                                     (at == 1) ),
                                   "Find by ptr should return correct index");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_ptr_not_found",
                      d_container_code(d_ptr_vector_find_ptr(
                                           vec,
                                           &other_val,
                                           &at)) == D_CONTAINER_STATUS_NO,
                      "Different ptr with same value should return -1");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_contains
  Tests d_ptr_vector_contains.
  Tests the following:
  - NULL vector should return false
  - contains tests
*/
bool
d_tests_ptr_vector_contains(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_contains");

    bool result = true;

    // test 1: NULL vector should return false
    int search_val = 20;
    result &= D_TEST_CHECK_MSG(_suite,
                               "contains_null_vector",
                               d_container_code(d_ptr_vector_contains(
                                                    NULL,
                                                    &search_val,
                                                    int_ptr_comparator)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return false");

    struct dj_ptr_vector* vec = NULL;

    // test 2: contains tests
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2]);
    if (vec)
    {
        search_val = 20;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_found",
                                   d_container_yes(d_ptr_vector_contains(
                                                       vec,
                                                       &search_val,
                                                       int_ptr_comparator)),
                                   "Contains existing should return true");

        search_val = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_not_found",
                                   d_container_code(d_ptr_vector_contains(
                                                        vec,
                                                        &search_val,
                                                        int_ptr_comparator)) ==
                                   D_CONTAINER_STATUS_NO,
                                   "Contains non-existent should return false");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_contains_ptr
  Tests d_ptr_vector_contains_ptr.
  Tests the following:
  - contains by pointer identity
*/
bool
d_tests_ptr_vector_contains_ptr(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_contains_ptr");

    bool result    = true;
    int  other_val = 10;

    struct dj_ptr_vector* vec = NULL;

    // test 1: contains by pointer identity
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_ptr_found",
                                   d_container_yes(
                                       d_ptr_vector_contains_ptr(
                                           vec,
                                           &g_search_test_values[0])),
                                   "Contains ptr should return true");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_ptr_not_found",
                                   d_container_code(d_ptr_vector_contains_ptr(
                                                        vec,
                                                        &other_val)) ==
                                   D_CONTAINER_STATUS_NO,
                                   "Different ptr should return false");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_count_value
  Tests d_ptr_vector_count_value.
  Tests the following:
  - NULL vector should return 0
  - count occurrences
*/
bool
d_tests_ptr_vector_count_value(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_count_value");

    bool result = true;

    // test 1: NULL vector should return 0
    int search_val = 20;
    result &= D_TEST_CHECK_MSG(_suite,
                               "count_value_null_vector",
                               d_ptr_vector_count_value(
                                   NULL,
                                   &search_val,
                                   int_ptr_comparator) == 0,
                               "NULL vector should return 0");

    struct dj_ptr_vector* vec = NULL;

    // test 2: count occurrences
    (void)d_ptr_vector_new_from_args(6,
                                     &vec,
                                     &g_search_test_values[0],
                                     &g_search_test_values[1],
                                     &g_search_test_values[2],
                                     &g_search_test_values[3],
                                     &g_search_test_values[4],
                                     &g_search_test_values[5]);
    if (vec)
    {
        search_val = 20;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_multiple",
                                   d_ptr_vector_count_value(
                                       vec,
                                       &search_val,
                                       int_ptr_comparator) == 3,
                                   "Count of 20 should be 3");

        search_val = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_single",
                                   d_ptr_vector_count_value(
                                       vec,
                                       &search_val,
                                       int_ptr_comparator) == 1,
                                   "Count of 10 should be 1");

        search_val = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_none",
                                   d_ptr_vector_count_value(
                                       vec,
                                       &search_val,
                                       int_ptr_comparator) == 0,
                                   "Count of non-existent should be 0");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_search_all
  Aggregation function that runs all pointer vector search tests.
*/
bool
d_tests_ptr_vector_search_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_search_all");

    bool result = true;

    result &= d_tests_ptr_vector_find(_suite);
    result &= d_tests_ptr_vector_find_last(_suite);
    result &= d_tests_ptr_vector_find_ptr(_suite);
    result &= d_tests_ptr_vector_contains(_suite);
    result &= d_tests_ptr_vector_contains_ptr(_suite);
    result &= d_tests_ptr_vector_count_value(_suite);

    return result;
}
