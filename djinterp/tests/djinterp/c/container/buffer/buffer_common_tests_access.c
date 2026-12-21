/*******************************************************************************
* djinterp [container]                              buffer_common_tests_access.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/buffer_common_tests_access.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./buffer_common_tests.h"  // d_tests_buffer_common_get_element
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_buffer_common_get_element
  Tests the d_buffer_common_get_element function.
  Tests the following:
  - NULL elements returns NULL
  - zero element_size returns NULL
  - out-of-bounds index returns NULL
  - successful retrieval of first, middle, and last elements
*/
bool
d_tests_buffer_common_get_element(
    struct dj_test_suite* _suite
)
{
    int source[5] = {10, 20, 30, 40, 50};

    d_test_suite_test(_suite,
                      "buffer_common_get_element");

    bool result = true;

    void* got = NULL;

    // test 1: NULL elements should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "get_element_null",
                               d_container_code(d_buffer_common_get_element(
                                                    NULL,
                                                    5,
                                                    sizeof(int),
                                                    0,
                                                    &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return NULL");

    // test 2: zero element_size should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "get_element_zero_size",
                               d_container_code(d_buffer_common_get_element(
                                                    source,
                                                    5,
                                                    0,
                                                    0,
                                                    &got)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return NULL");

    // initialize test buffer
    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_buffer_common_init_from_data(&elements,
                                   &count,
                                   &capacity,
                                   sizeof(int),
                                   source,
                                   5,
                                   0);

    if (elements)
    {
        // test 3: out-of-bounds index returns NULL
        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_element_oob",
                                   d_container_code(d_buffer_common_get_element(
                                                        elements,
                                                        count,
                                                        sizeof(int),
                                                        5,
                                                        &got)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds index should return NULL");

        // test 4: get first element
        (void)d_buffer_common_get_element(elements,
                                          count,
                                          sizeof(int),
                                          0,
                                          &got);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_element_first",
                                   ( (got != NULL) &&
                                     (*(int*)got == 10) ),
                                   "First element should be 10");

        // test 5: get middle element
        (void)d_buffer_common_get_element(elements,
                                          count,
                                          sizeof(int),
                                          2,
                                          &got);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_element_middle",
                                   ( (got != NULL) &&
                                     (*(int*)got == 30) ),
                                   "Middle element should be 30");

        // test 6: get last element
        (void)d_buffer_common_get_element(elements,
                                          count,
                                          sizeof(int),
                                          4,
                                          &got);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_element_last",
                                   ( (got != NULL) &&
                                     (*(int*)got == 50) ),
                                   "Last element should be 50");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_set_element
  Tests the d_buffer_common_set_element function.
  Tests the following:
  - NULL elements rejection
  - NULL value rejection
  - zero element_size rejection
  - out-of-bounds index rejection
  - successful set overwrites the correct element
*/
bool
d_tests_buffer_common_set_element(
    struct dj_test_suite* _suite
)
{
    int source[3] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "buffer_common_set_element");

    bool result = true;

    // test 1: NULL elements should fail
    int new_val = 99;
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_element_null_elements",
                               d_container_code(d_buffer_common_set_element(
                                                    NULL,
                                                    3,
                                                    sizeof(int),
                                                    0,
                                                    &new_val)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return false");

    // test 2: NULL value should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_element_null_value",
                               d_container_code(d_buffer_common_set_element(
                                                    source,
                                                    3,
                                                    sizeof(int),
                                                    0,
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL value should return false");

    // test 3: zero element_size should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_element_zero_size",
                               d_container_code(d_buffer_common_set_element(
                                                    source,
                                                    3,
                                                    0,
                                                    0,
                                                    &new_val)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return false");

    // initialize test buffer
    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_buffer_common_init_from_data(&elements,
                                   &count,
                                   &capacity,
                                   sizeof(int),
                                   source,
                                   3,
                                   0);

    if (elements)
    {
        // test 4: out-of-bounds index should fail
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_element_oob",
                                   d_container_code(d_buffer_common_set_element(
                                                        elements,
                                                        count,
                                                        sizeof(int),
                                                        3,
                                                        &new_val)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds index should return false");

        // test 5: successful set
        new_val = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_element_success",
                                   d_container_ok(d_buffer_common_set_element(
                                                      elements,
                                                      count,
                                                      sizeof(int),
                                                      1,
                                                      &new_val)),
                                   "Set element should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_element_value",
                                   ((int*)elements)[1] == 999,
                                   "Element at index 1 should be 999");

        // verify neighbouring elements unchanged
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_element_neighbours",
                                   ( (((int*)elements)[0] == 10) &&
                                     (((int*)elements)[2] == 30) ),
                                   "Neighbouring elements should be unchanged");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_peek_front
  Tests the d_buffer_common_peek_front function.
  Tests the following:
  - NULL elements returns NULL
  - zero count returns NULL
  - zero element_size returns NULL
  - successful peek returns pointer to first element
*/
bool
d_tests_buffer_common_peek_front(
    struct dj_test_suite* _suite
)
{
    int source[3] = {11, 22, 33};

    d_test_suite_test(_suite,
                      "buffer_common_peek_front");

    bool result = true;

    void* got = NULL;

    // test 1: NULL elements
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_front_null",
                               d_container_code(d_buffer_common_peek_front(
                                                    NULL,
                                                    3,
                                                    sizeof(int),
                                                    &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return NULL");

    // test 2: zero count
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_front_zero_count",
                               d_container_code(
                                   d_buffer_common_peek_front(
                                       source,
                                       0,
                                       sizeof(int),
                                       &got)) == D_CONTAINER_STATUS_EMPTY,
                               "Zero count should return NULL");

    // test 3: zero element_size
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_front_zero_size",
                               d_container_code(d_buffer_common_peek_front(
                                                    source,
                                                    3,
                                                    0,
                                                    &got)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return NULL");

    // initialize test buffer
    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_buffer_common_init_from_data(&elements,
                                   &count,
                                   &capacity,
                                   sizeof(int),
                                   source,
                                   3,
                                   0);

    void* front = NULL;

    if (elements)
    {
        // test 4: successful peek
        (void)d_buffer_common_peek_front(elements,
                                         count,
                                         sizeof(int),
                                         &front);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "peek_front_success",
                                   ( (front != NULL) &&
                                     (*(int*)front == 11) ),
                                   "Front element should be 11");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_peek_back
  Tests the d_buffer_common_peek_back function.
  Tests the following:
  - NULL elements returns NULL
  - zero count returns NULL
  - zero element_size returns NULL
  - successful peek returns pointer to last element
*/
bool
d_tests_buffer_common_peek_back(
    struct dj_test_suite* _suite
)
{
    int source[3] = {11, 22, 33};

    d_test_suite_test(_suite,
                      "buffer_common_peek_back");

    bool result = true;

    void* got = NULL;

    // test 1: NULL elements
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_back_null",
                               d_container_code(d_buffer_common_peek_back(
                                                    NULL,
                                                    3,
                                                    sizeof(int),
                                                    &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return NULL");

    // test 2: zero count
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_back_zero_count",
                               d_container_code(
                                   d_buffer_common_peek_back(
                                       source,
                                       0,
                                       sizeof(int),
                                       &got)) == D_CONTAINER_STATUS_EMPTY,
                               "Zero count should return NULL");

    // test 3: zero element_size
    result &= D_TEST_CHECK_MSG(_suite,
                               "peek_back_zero_size",
                               d_container_code(d_buffer_common_peek_back(
                                                    source,
                                                    3,
                                                    0,
                                                    &got)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return NULL");

    // initialize test buffer
    void*  elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_buffer_common_init_from_data(&elements,
                                   &count,
                                   &capacity,
                                   sizeof(int),
                                   source,
                                   3,
                                   0);

    void* back = NULL;

    if (elements)
    {
        // test 4: successful peek
        (void)d_buffer_common_peek_back(elements,
                                        count,
                                        sizeof(int),
                                        &back);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "peek_back_success",
                                   ( (back != NULL) &&
                                     (*(int*)back == 33) ),
                                   "Back element should be 33");

        d_buffer_common_free_data(elements);
    }

    return result;
}

/*
d_tests_buffer_common_access_all
  Aggregation function that runs all element access tests.
*/
bool
d_tests_buffer_common_access_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "buffer_common_access_all");

    bool result = true;

    result &= d_tests_buffer_common_get_element(_suite);
    result &= d_tests_buffer_common_set_element(_suite);
    result &= d_tests_buffer_common_peek_front(_suite);
    result &= d_tests_buffer_common_peek_back(_suite);

    return result;
}
