/*******************************************************************************
* djinterp [container]                             circular_array_tests_search.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/circular_array_tests_search.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./circular_array_tests.h"  // d_tests_circular_array_contains
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  HELPER FUNCTIONS
//==============================================================================

// helper comparator for int values
/**
 * @brief Orders two ints, as a comparator.
 *
 * @param[in] _a  the first int.
 * @param[in] _b  the second int.
 * @return -1, 0 or 1 as *_a is less than, equal to or greater than *_b.
 */
static
int
int_comparator(
    const void* _a,
    const void* _b
)
{
    int a = *(const int*)_a;
    int b = *(const int*)_b;

    return (a > b) - (a < b);
}


//==============================================================================
// 2.  SEARCH FUNCTION TESTS
//==============================================================================

/*
d_tests_circular_array_contains
  Tests the d_circular_array_contains function.
  Tests the following:
  - contains returns true for existing value
  - contains returns false for non-existing value
  - contains on empty array returns false
*/
bool
d_tests_circular_array_contains(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40, 50};

    d_test_suite_test(_suite,
                      "circular_array_contains");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int search_value = 0;

    if (arr)
    {
        // test 1: contains on empty array
        search_value = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_empty",
                                   d_container_code(d_circular_array_contains(
                                                        arr,
                                                        &search_value,
                                                        int_comparator)) ==
                                   D_CONTAINER_STATUS_NO,
                                   "Contains on empty should return false");

        // add elements
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 2: contains returns true for existing value
        search_value = 30;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_found",
                                   d_container_yes(d_circular_array_contains(
                                                       arr,
                                                       &search_value,
                                                       int_comparator)),
                                   "Contains should find existing value");

        // test 3: contains returns false for non-existing
        search_value = 99;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "contains_not_found",
                      d_container_code(
                          d_circular_array_contains(
                              arr,
                              &search_value,
                              int_comparator)) == D_CONTAINER_STATUS_NO,
                      "Contains should not find non-existing value");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    search_value = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "contains_null",
                               d_container_code(d_circular_array_contains(
                                                    NULL,
                                                    &search_value,
                                                    int_comparator)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Contains on NULL should return false");

    return result;
}

/*
d_tests_circular_array_find
  Tests the d_circular_array_find function.
  Tests the following:
  - find returns correct index for existing value
  - find returns -1 for non-existing value
  - find returns first occurrence
*/
bool
d_tests_circular_array_find(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 20, 50};

    d_test_suite_test(_suite,
                      "circular_array_find");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int    search_value = 0;
    size_t at           = 0;

    if (arr)
    {
        // add elements (note: 20 appears twice)
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: find returns correct index
        search_value = 30;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_index",
                                   ( (d_container_yes(d_circular_array_find(
                                                          arr,
                                                          &search_value,
                                                          int_comparator,
                                                          &at))) &&
                                     (at == 2) ),
                                   "Find should return index 2 for value 30");

        // test 2: find returns first occurrence
        search_value = 20;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_first_occurrence",
                      ( (d_container_yes(d_circular_array_find(arr,
                                                               &search_value,
                                                               int_comparator,
                                                               &at))) &&
                        (at == 1) ),
                      "Find should return first occurrence (index 1)");

        // test 3: find returns -1 for non-existing
        search_value = 99;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_not_found",
                                   d_container_code(
                                       d_circular_array_find(
                                           arr,
                                           &search_value,
                                           int_comparator,
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "Find should return -1 for non-existing");

        d_circular_array_free(arr);
    }

    // test 4: find on empty array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        search_value = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_empty",
                                   d_container_code(
                                       d_circular_array_find(
                                           arr,
                                           &search_value,
                                           int_comparator,
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "Find on empty should return -1");

        d_circular_array_free(arr);
    }

    // test 5: NULL array
    search_value = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "find_null",
                               d_container_code(d_circular_array_find(
                                                    NULL,
                                                    &search_value,
                                                    int_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Find on NULL should return -1");

    return result;
}

/*
d_tests_circular_array_find_last
  Tests the d_circular_array_find_last function.
  Tests the following:
  - find_last returns last occurrence index
  - find_last returns -1 for non-existing value
*/
bool
d_tests_circular_array_find_last(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 20, 50};

    d_test_suite_test(_suite,
                      "circular_array_find_last");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int    search_value = 0;
    size_t at           = 0;

    if (arr)
    {
        // add elements (note: 20 appears at index 1 and 3)
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: find_last returns last occurrence
        search_value = 20;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_occurrence",
                      ( (d_container_yes(d_circular_array_find_last(
                                             arr,
                                             &search_value,
                                             int_comparator,
                                             &at))) &&
                        (at == 3) ),
                      "Find last should return last occurrence (index 3)");

        // test 2: find_last returns -1 for non-existing
        search_value = 99;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_not_found",
                      d_container_code(d_circular_array_find_last(
                                           arr,
                                           &search_value,
                                           int_comparator,
                                           &at)) == D_CONTAINER_STATUS_NO,
                      "Find last should return -1 for non-existing");

        // test 3: find_last with single occurrence
        search_value = 10;
        result &=
            D_TEST_CHECK_MSG(
                _suite,
                "find_last_single",
                ( (d_container_yes(d_circular_array_find_last(arr,
                                                              &search_value,
                                                              int_comparator,
                                                              &at))) &&
                  (at == 0) ),
                "Find last with single occurrence should return that index");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    search_value = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "find_last_null",
                               d_container_code(d_circular_array_find_last(
                                                    NULL,
                                                    &search_value,
                                                    int_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Find last on NULL should return -1");

    return result;
}

/*
d_tests_circular_array_count_value
  Tests the d_circular_array_count_value function.
  Tests the following:
  - count_value returns correct count for duplicates
  - count_value returns 0 for non-existing
  - count_value on empty array returns 0
*/
bool
d_tests_circular_array_count_value(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 20, 20};

    d_test_suite_test(_suite,
                      "circular_array_count_value");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int search_value = 0;

    if (arr)
    {
        // add elements (20 appears 3 times)
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: count_value with duplicates
        search_value = 20;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_duplicates",
                                   d_circular_array_count_value(
                                       arr,
                                       &search_value,
                                       int_comparator) == 3,
                                   "Count value should return 3 for value 20");

        // test 2: count_value with single occurrence
        search_value = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_single",
                                   d_circular_array_count_value(
                                       arr,
                                       &search_value,
                                       int_comparator) == 1,
                                   "Count value should return 1 for value 10");

        // test 3: count_value for non-existing
        search_value = 99;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "count_value_not_found",
                      d_circular_array_count_value(arr,
                                                   &search_value,
                                                   int_comparator) == 0,
                      "Count value should return 0 for non-existing");

        d_circular_array_free(arr);
    }

    // test 4: count_value on empty array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        search_value = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_value_empty",
                                   d_circular_array_count_value(
                                       arr,
                                       &search_value,
                                       int_comparator) == 0,
                                   "Count value on empty should return 0");

        d_circular_array_free(arr);
    }

    // test 5: NULL array
    search_value = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "count_value_null",
                               d_circular_array_count_value(
                                   NULL,
                                   &search_value,
                                   int_comparator) == 0,
                               "Count value on NULL should return 0");

    return result;
}

/*
d_tests_circular_array_search_all
  Aggregation function that runs all search tests.
*/
bool
d_tests_circular_array_search_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "circular_array_search_all");

    bool result = true;

    result &= d_tests_circular_array_contains(_suite);
    result &= d_tests_circular_array_find(_suite);
    result &= d_tests_circular_array_find_last(_suite);
    result &= d_tests_circular_array_count_value(_suite);

    return result;
}
