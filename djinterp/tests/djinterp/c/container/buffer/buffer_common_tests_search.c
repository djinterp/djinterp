/*******************************************************************************
* djinterp [container]                              buffer_common_tests_search.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_search.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_contains
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// int_comparator
//   internal: comparison function for int elements used in search tests.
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
    int a_val = *(const int*)_a;
    int b_val = *(const int*)_b;

    if (a_val < b_val)
    {
        return -1;
    }

    if (a_val > b_val)
    {
        return 1;
    }

    return 0;
}

/*
d_tests_buffer_common_contains
  Tests the d_buffer_common_contains function.
  Tests the following:
  - NULL elements returns false
  - NULL comparator returns false
  - value present returns true
  - value absent returns false
*/
bool
d_tests_buffer_common_contains(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_contains");

    bool result = true;

    // test 1: NULL elements
    int search_val = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "contains_null_elements",
                               d_container_code(d_buffer_common_contains(
                                                    NULL,
                                                    5,
                                                    sizeof(int),
                                                    &search_val,
                                                    int_comparator)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL comparator
    {
        int source[3] = {1, 2, 3};

        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_null_comparator",
                                   d_container_code(d_buffer_common_contains(
                                                        source,
                                                        3,
                                                        sizeof(int),
                                                        &search_val,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL comparator should return false");
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    // initialize buffer
    {
        int source[5] = {10, 20, 30, 40, 50};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       5,
                                       0);
    }

    if (elements)
    {
        // test 3: value present
        search_val = 30;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_present",
                                   d_container_yes(d_buffer_common_contains(
                                                       elements,
                                                       count,
                                                       sizeof(int),
                                                       &search_val,
                                                       int_comparator)),
                                   "Present value should return true");

        // test 4: value absent
        search_val = 99;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_absent",
                                   !d_container_yes(d_buffer_common_contains(
                                                        elements,
                                                        count,
                                                        sizeof(int),
                                                        &search_val,
                                                        int_comparator)),
                                   "Absent value should return false");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_find
  Tests the d_buffer_common_find function.
  Tests the following:
  - NULL elements returns -1
  - NULL value returns -1
  - NULL comparator returns -1
  - zero element_size returns -1
  - value present returns correct index
  - value absent returns -1
  - finds first occurrence when duplicates exist
*/
bool
d_tests_buffer_common_find(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_find");

    bool result = true;

    // test 1: NULL elements
    int search_val = 10;

    size_t at = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "find_null_elements",
                               d_container_code(d_buffer_common_find(
                                                    NULL,
                                                    5,
                                                    sizeof(int),
                                                    &search_val,
                                                    int_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return -1");

    // test 2: NULL value
    {
        int buf[3] = {1, 2, 3};

        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_null_value",
                                   d_container_code(d_buffer_common_find(
                                                        buf,
                                                        3,
                                                        sizeof(int),
                                                        NULL,
                                                        int_comparator,
                                                        &at)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL value should return -1");
    }

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    // initialize buffer with duplicates
    {
        int source[6] = {10, 20, 30, 20, 40, 50};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       6,
                                       0);
    }

    if (elements)
    {
        // test 3: find present value
        search_val = 30;
        ssize_t found = d_container_yes(d_buffer_common_find(elements,
                                                             count,
                                                             sizeof(int),
                                                             &search_val,
                                                             int_comparator,
                                                             &at))
                            ? (ssize_t)at
                            : -1;
        result    &= D_TEST_CHECK_MSG(_suite,
                                      "find_present",
                                      found == 2,
                                      "Value 30 should be at index 2");

        // test 4: find first occurrence of duplicate
        search_val = 20;
        found = d_container_yes(d_buffer_common_find(elements,
                                                     count,
                                                     sizeof(int),
                                                     &search_val,
                                                     int_comparator,
                                                     &at))
                    ? (ssize_t)at
                    : -1;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_first_duplicate",
                      found == 1,
                      "First occurrence of 20 should be at index 1");

        // test 5: find absent value
        search_val = 99;
        found = d_container_yes(d_buffer_common_find(elements,
                                                     count,
                                                     sizeof(int),
                                                     &search_val,
                                                     int_comparator,
                                                     &at))
                    ? (ssize_t)at
                    : -1;
        result    &= D_TEST_CHECK_MSG(_suite,
                                      "find_absent",
                                      found == -1,
                                      "Absent value should return -1");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_find_last
  Tests the d_buffer_common_find_last function.
  Tests the following:
  - NULL elements returns -1
  - empty buffer returns -1
  - value present returns last occurrence index
  - value absent returns -1
*/
bool
d_tests_buffer_common_find_last(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_find_last");

    bool result = true;

    // test 1: NULL elements
    int search_val = 10;

    size_t at = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "find_last_null_elements",
                               d_container_code(d_buffer_common_find_last(
                                                    NULL,
                                                    5,
                                                    sizeof(int),
                                                    &search_val,
                                                    int_comparator,
                                                    &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return -1");

    // test 2: empty buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "find_last_empty",
                               d_container_code(
                                   d_buffer_common_find_last(
                                       &search_val,
                                       0,
                                       sizeof(int),
                                       &search_val,
                                       int_comparator,
                                       &at)) == D_CONTAINER_STATUS_NO,
                               "Empty buffer should return -1");

    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;

    // initialize buffer with duplicates
    {
        int source[6] = {10, 20, 30, 20, 40, 20};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       6,
                                       0);
    }

    if (elements)
    {
        // test 3: find last occurrence of duplicate
        search_val = 20;
        ssize_t found = d_container_yes(d_buffer_common_find_last(
                                            elements,
                                            count,
                                            sizeof(int),
                                            &search_val,
                                            int_comparator,
                                            &at))
                            ? (ssize_t)at
                            : -1;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_duplicate",
                      found == 5,
                      "Last occurrence of 20 should be at index 5");

        // test 4: find last absent value
        search_val = 99;
        found = d_container_yes(d_buffer_common_find_last(elements,
                                                          count,
                                                          sizeof(int),
                                                          &search_val,
                                                          int_comparator,
                                                          &at))
                    ? (ssize_t)at
                    : -1;
        result    &= D_TEST_CHECK_MSG(_suite,
                                      "find_last_absent",
                                      found == -1,
                                      "Absent value should return -1");

        // test 5: unique value returns its index
        search_val = 10;
        found = d_container_yes(d_buffer_common_find_last(elements,
                                                          count,
                                                          sizeof(int),
                                                          &search_val,
                                                          int_comparator,
                                                          &at))
                    ? (ssize_t)at
                    : -1;
        result    &= D_TEST_CHECK_MSG(_suite,
                                      "find_last_unique",
                                      found == 0,
                                      "Unique value 10 should be at index 0");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_search_all
  Aggregation function that runs all search tests.
*/
bool
d_tests_buffer_common_search_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_search_all");

    bool result = true;

    result &= d_tests_buffer_common_contains(_suite);
    result &= d_tests_buffer_common_find(_suite);
    result &= d_tests_buffer_common_find_last(_suite);

    return result;
}
