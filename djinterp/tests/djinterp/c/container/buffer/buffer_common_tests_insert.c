/*******************************************************************************
* djinterp [container]                              buffer_common_tests_insert.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_insert.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_append_element
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_buffer_common_append_element
  Tests the d_buffer_common_append_element function.
  Tests the following:
  - NULL elements rejection
  - NULL count rejection
  - NULL value rejection
  - zero element_size rejection
  - full buffer rejection
  - successful append to empty buffer
  - successful append to non-empty buffer
*/
bool
d_tests_buffer_common_append_element(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_append_element");

    bool result = true;

    // test 1: NULL elements should fail
    int value = 42;

    size_t count = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "append_elem_null_elements",
                               d_container_code(d_buffer_common_append_element(
                                                    NULL,
                                                    &count,
                                                    10,
                                                    sizeof(int),
                                                    &value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL count should fail
    {
        int buf[10] = {0};

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elem_null_count",
                                   d_container_code(
                                       d_buffer_common_append_element(
                                           buf,
                                           NULL,
                                           10,
                                           sizeof(int),
                                           &value)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL count should return false");
    }

    // initialize test buffer
    count    = 0;
    size_t capacity = 0;

    void* elements = NULL;

    d_buffer_common_init_sized(&elements,
                               &count,
                               &capacity,
                               sizeof(int),
                               4);

    if (elements)
    {
        // test 3: successful append to empty buffer
        value  = 100;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_elem_success",
                      d_container_ok(d_buffer_common_append_element(elements,
                                                                    &count,
                                                                    capacity,
                                                                    sizeof(int),
                                                                    &value)),
                      "Append to empty should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elem_result",
                                   ( (count == 1) &&
                                     (((int*)elements)[0] == 100) ),
                                   "Count=1, element[0]=100");

        // test 4: append to non-empty buffer
        value  = 200;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_elem_nonempty",
                      d_container_ok(d_buffer_common_append_element(elements,
                                                                    &count,
                                                                    capacity,
                                                                    sizeof(int),
                                                                    &value)),
                      "Append to non-empty should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elem_nonempty_result",
                                   ( (count == 2) &&
                                     (((int*)elements)[1] == 200) ),
                                   "Count=2, element[1]=200");

        // fill to capacity
        value = 300;
        d_buffer_common_append_element(elements,
                                       &count,
                                       capacity,
                                       sizeof(int),
                                       &value);
        value = 400;
        d_buffer_common_append_element(elements,
                                       &count,
                                       capacity,
                                       sizeof(int),
                                       &value);

        // test 5: full buffer rejection
        value  = 500;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elem_full",
                                   d_container_code(
                                       d_buffer_common_append_element(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           &value)) == D_CONTAINER_STATUS_FULL,
                                   "Full buffer should return false");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_append_data
  Tests the d_buffer_common_append_data function.
  Tests the following:
  - NULL elements rejection
  - NULL data rejection
  - exceeding capacity rejection
  - successful append of multiple elements
  - data integrity after append
*/
bool
d_tests_buffer_common_append_data(
    struct dj_test_suite* _suite
)
{
    int data[3] = {40, 50, 60};

    d_test_suite_test(_suite,
                      "buffer_common_append_data");

    bool result = true;

    // test 1: NULL elements should fail
    size_t count = 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_data_null_elements",
                               d_container_code(
                                   d_buffer_common_append_data(
                                       NULL,
                                       &count,
                                       10,
                                       sizeof(int),
                                       data,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL data should fail
    {
        int buf[10] = {0};
        count = 0;

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_data_null_data",
                                   d_container_code(d_buffer_common_append_data(
                                                        buf,
                                                        &count,
                                                        10,
                                                        sizeof(int),
                                                        NULL,
                                                        3)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data should return false");

        // NULL data with a count of 0 is the empty list: nothing changes
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_data_null_zero",
                      ( (d_container_yes(d_buffer_common_append_data(
                                             buf,
                                             &count,
                                             10,
                                             sizeof(int),
                                             NULL,
                                             0))) &&
                        (count == 0) ),
                      "NULL data with a count of 0 should append nothing");
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "prepend_data_null_zero",
                      ( (d_container_yes(d_buffer_common_prepend_data(
                                             buf,
                                             &count,
                                             10,
                                             sizeof(int),
                                             NULL,
                                             0))) &&
                        (count == 0) ),
                      "NULL data with a count of 0 should prepend nothing");
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_data_null_zero",
                      ( (d_container_yes(d_buffer_common_insert_data(
                                             buf,
                                             &count,
                                             10,
                                             sizeof(int),
                                             NULL,
                                             0,
                                             0))) &&
                        (count == 0) ),
                      "NULL data with a count of 0 should insert nothing");
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_data_null_data",
                                   d_container_code(
                                       d_buffer_common_prepend_data(buf,
                                                                    &count,
                                                                    10,
                                                                    sizeof(int),
                                                                    NULL,
                                                                    3)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data with a count should fail");
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_data_null_data",
                                   d_container_code(d_buffer_common_insert_data(
                                                        buf,
                                                        &count,
                                                        10,
                                                        sizeof(int),
                                                        NULL,
                                                        3,
                                                        0)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data with a count should fail");
    }

    void*  elements = NULL;
    size_t capacity = 0;

    // initialize buffer with some data
    {
        int source[2] = {10, 20};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       2,
                                       10);
    }

    if (elements)
    {
        // test 3: successful append
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_data_success",
                                   d_container_ok(d_buffer_common_append_data(
                                                      elements,
                                                      &count,
                                                      capacity,
                                                      sizeof(int),
                                                      data,
                                                      3)),
                                   "Append data should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_data_count",
                                   count == 5,
                                   "Count should be 5");

        // test 4: data integrity
        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 40)  &&
                             (arr[3] == 50)  &&
                             (arr[4] == 60) );

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "append_data_values",
                          correct,
                          "Elements should be [10, 20, 40, 50, 60]");
        }

        // test 5: no room for all of them (room for 7): FULL, and nothing
        // written
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_data_full",
                                   ( (d_container_code(
                                          d_buffer_common_append_data(
                                              elements,
                                              &count,
                                              capacity,
                                              sizeof(int),
                                              data,
                                              (capacity - count) +
                                              1)) == D_CONTAINER_STATUS_FULL) &&
                                     (count == 5) ),
                                   "No room should be FULL, changing nothing");

        // test 6: a count whose sum with the count wraps is no room too,
        // not a sum that fits
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_data_wrapping_count",
                                   ( (d_container_code(
                                          d_buffer_common_append_data(
                                              elements,
                                              &count,
                                              capacity,
                                              sizeof(int),
                                              data,
                                              SIZE_MAX -
                                              2)) == D_CONTAINER_STATUS_FULL) &&
                                     (count == 5) ),
                                   "A count that wraps should be FULL");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_data_wrapping_count",
                                   d_container_code(
                                       d_buffer_common_prepend_data(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           data,
                                           SIZE_MAX -
                                           2)) == D_CONTAINER_STATUS_FULL,
                                   "A count that wraps should be FULL");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_data_wrapping_count",
                                   d_container_code(
                                       d_buffer_common_insert_data(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           data,
                                           SIZE_MAX - 2,
                                           1)) == D_CONTAINER_STATUS_FULL,
                                   "A count that wraps should be FULL");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_prepend_element
  Tests the d_buffer_common_prepend_element function.
  Tests the following:
  - NULL elements rejection
  - full buffer rejection
  - successful prepend shifts existing elements
*/
bool
d_tests_buffer_common_prepend_element(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_prepend_element");

    bool result = true;

    // test 1: NULL elements should fail
    int value = 42;

    size_t count = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_elem_null_elements",
                               d_container_code(d_buffer_common_prepend_element(
                                                    NULL,
                                                    &count,
                                                    10,
                                                    sizeof(int),
                                                    &value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    void*  elements = NULL;
    size_t capacity = 0;

    // initialize buffer with data
    {
        int source[2] = {20, 30};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       2,
                                       10);
    }

    if (elements)
    {
        // test 2: successful prepend
        value  = 10;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_elem_success",
                                   d_container_ok(
                                       d_buffer_common_prepend_element(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           &value)),
                                   "Prepend should succeed");

        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "prepend_elem_shifted",
                                       ( (correct) &&
                                         (count == 3) ),
                                       "Elements should be [10, 20, 30]");
        }

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_prepend_data
  Tests the d_buffer_common_prepend_data function.
  Tests the following:
  - NULL elements rejection
  - successful prepend of multiple elements
  - existing elements shifted correctly
*/
bool
d_tests_buffer_common_prepend_data(
    struct dj_test_suite* _suite
)
{
    int prefix[2] = {1, 2};

    d_test_suite_test(_suite,
                      "buffer_common_prepend_data");

    bool result = true;

    // test 1: NULL elements should fail
    size_t count = 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_data_null_elements",
                               d_container_code(
                                   d_buffer_common_prepend_data(
                                       NULL,
                                       &count,
                                       10,
                                       sizeof(int),
                                       prefix,
                                       2)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    void*  elements = NULL;
    size_t capacity = 0;

    // initialize buffer
    {
        int source[3] = {10, 20, 30};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       3,
                                       10);
    }

    if (elements)
    {
        // test 2: successful prepend
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_data_success",
                                   d_container_ok(d_buffer_common_prepend_data(
                                                      elements,
                                                      &count,
                                                      capacity,
                                                      sizeof(int),
                                                      prefix,
                                                      2)),
                                   "Prepend data should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_data_count",
                                   count == 5,
                                   "Count should be 5");

        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 1)   &&
                             (arr[1] == 2)   &&
                             (arr[2] == 10)  &&
                             (arr[3] == 20)  &&
                             (arr[4] == 30) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "prepend_data_values",
                                       correct,
                                       "Elements should be [1, 2, 10, 20, 30]");
        }

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_insert_element
  Tests the d_buffer_common_insert_element function.
  Tests the following:
  - NULL elements rejection
  - full buffer rejection
  - out-of-bounds index rejection
  - successful insert at beginning
  - successful insert at middle
  - successful insert at end
*/
bool
d_tests_buffer_common_insert_element(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "buffer_common_insert_element");

    bool result = true;

    // test 1: NULL elements should fail
    int value = 42;

    size_t count = 0;

    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_elem_null_elements",
                               d_container_code(
                                   d_buffer_common_insert_element(
                                       NULL,
                                       &count,
                                       10,
                                       sizeof(int),
                                       &value,
                                       0)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    void*  elements = NULL;
    size_t capacity = 0;

    // initialize buffer
    {
        int source[2] = {10, 30};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       2,
                                       10);
    }

    if (elements)
    {
        // test 2: out-of-bounds index rejection
        value  = 99;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_elem_oob",
                                   d_container_code(
                                       d_buffer_common_insert_element(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           &value,
                                           (dj_index)100)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds index should return false");

        // test 3: insert at middle
        value  = 20;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_elem_middle_success",
                      d_container_ok(d_buffer_common_insert_element(elements,
                                                                    &count,
                                                                    capacity,
                                                                    sizeof(int),
                                                                    &value,
                                                                    1)),
                      "Insert at middle should succeed");

        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "insert_elem_middle_result",
                                       ( (correct) &&
                                         (count == 3) ),
                                       "Elements should be [10, 20, 30]");
        }

        // test 4: insert at end (append position)
        value  = 40;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_elem_end_success",
                                   d_container_ok(
                                       d_buffer_common_insert_element(
                                           elements,
                                           &count,
                                           capacity,
                                           sizeof(int),
                                           &value,
                                           (dj_index)count)),
                                   "Insert at end should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_elem_end_result",
                                   ( (((int*)elements)[3] == 40) &&
                                     (count == 4) ),
                                   "Last element should be 40, count=4");

        // test 5: insert at beginning
        value  = 5;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_elem_begin_success",
                      d_container_ok(d_buffer_common_insert_element(elements,
                                                                    &count,
                                                                    capacity,
                                                                    sizeof(int),
                                                                    &value,
                                                                    0)),
                      "Insert at beginning should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_elem_begin_result",
                                   ( (((int*)elements)[0] == 5) &&
                                     (count == 5) ),
                                   "First element should be 5, count=5");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_insert_data
  Tests the d_buffer_common_insert_data function.
  Tests the following:
  - NULL elements rejection
  - out-of-bounds index rejection
  - successful range insert at middle
  - correct element ordering after insert
*/
bool
d_tests_buffer_common_insert_data(
    struct dj_test_suite* _suite
)
{
    int insert_data[2] = {20, 30};

    d_test_suite_test(_suite,
                      "buffer_common_insert_data");

    bool result = true;

    // test 1: NULL elements should fail
    size_t count = 0;
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_data_null_elements",
                               d_container_code(
                                   d_buffer_common_insert_data(
                                       NULL,
                                       &count,
                                       10,
                                       sizeof(int),
                                       insert_data,
                                       2,
                                       0)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    void*  elements = NULL;
    size_t capacity = 0;

    // initialize buffer
    {
        int source[2] = {10, 40};

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_buffer_common_init_from_data(&elements,
                                       &count,
                                       &capacity,
                                       sizeof(int),
                                       source,
                                       2,
                                       10);
    }

    if (elements)
    {
        // test 2: out-of-bounds index rejection
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_data_oob",
                                   d_container_code(d_buffer_common_insert_data(
                                                        elements,
                                                        &count,
                                                        capacity,
                                                        sizeof(int),
                                                        insert_data,
                                                        2,
                                                        (dj_index)100)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds index should return false");

        // test 3: successful insert at middle
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_data_success",
                                   d_container_ok(d_buffer_common_insert_data(
                                                      elements,
                                                      &count,
                                                      capacity,
                                                      sizeof(int),
                                                      insert_data,
                                                      2,
                                                      1)),
                                   "Insert data at middle should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_data_count",
                                   count == 4,
                                   "Count should be 4");

        {
            int* arr = (int*)elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30)  &&
                             (arr[3] == 40) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "insert_data_values",
                                       correct,
                                       "Elements should be [10, 20, 30, 40]");
        }

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_insert_all
  Aggregation function that runs all insertion (resize mode) tests.
*/
bool
d_tests_buffer_common_insert_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_insert_all");

    bool result = true;

    result &= d_tests_buffer_common_append_element(_suite);
    result &= d_tests_buffer_common_append_data(_suite);
    result &= d_tests_buffer_common_prepend_element(_suite);
    result &= d_tests_buffer_common_prepend_data(_suite);
    result &= d_tests_buffer_common_insert_element(_suite);
    result &= d_tests_buffer_common_insert_data(_suite);

    return result;
}
