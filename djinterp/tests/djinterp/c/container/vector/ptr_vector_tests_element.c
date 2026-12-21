/*******************************************************************************
* djinterp [container]                                ptr_vector_tests_element.c
*
*   Unit tests for ptr_vector element manipulation functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_element.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_push_back
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


static int g_elem_test_values[] = {111, 222, 333, 444, 555, 666, 777, 888};

/*
d_tests_ptr_vector_push_back
  Tests d_ptr_vector_push_back.
  Tests the following:
  - NULL vector should fail
  - push to empty vector
  - push multiple elements
  - push NULL pointer (should be valid)
  - automatic capacity growth
*/
bool
d_tests_ptr_vector_push_back(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_push_back");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_back_null_vector",
                               d_container_code(d_ptr_vector_push_back(
                                                    NULL,
                                                    &g_elem_test_values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: push to empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_back_empty",
                      ( (d_container_ok(d_ptr_vector_push_back(
                                            vec,
                                            &g_elem_test_values[0])))  &&
                        (vec->count == 1)                              &&
                        (vec->elements[0] == &g_elem_test_values[0]) ),
                      "Push to empty vector should succeed");

        d_ptr_vector_free(vec);
    }

    // test 3: push multiple elements
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_push_back(vec,
                               &g_elem_test_values[0]);
        d_ptr_vector_push_back(vec,
                               &g_elem_test_values[1]);
        d_ptr_vector_push_back(vec,
                               &g_elem_test_values[2]);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_back_multiple",
                                   ( (vec->count == 3)         &&
                                     (vec->elements[0] ==
                                      &g_elem_test_values[0])  &&
                                     (vec->elements[1] ==
                                      &g_elem_test_values[1])  &&
                                     (vec->elements[2] ==
                                      &g_elem_test_values[2]) ),
                                   "Multiple pushes should maintain order");

        d_ptr_vector_free(vec);
    }

    // test 4: push NULL pointer (should be valid)
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_back_null_ptr",
                                   ( (d_container_ok(d_ptr_vector_push_back(
                                                         vec,
                                                         NULL))) &&
                                     (vec->elements[0] == NULL) ),
                                   "Push NULL pointer should succeed");

        d_ptr_vector_free(vec);
    }

    // test 5: automatic capacity growth
    (void)d_ptr_vector_new(2,
                           &vec);
    if (vec)
    {
        d_ptr_vector_push_back(vec,
                               &g_elem_test_values[0]);
        d_ptr_vector_push_back(vec,
                               &g_elem_test_values[1]);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_back_grow",
                      ( (d_container_ok(d_ptr_vector_push_back(
                                            vec,
                                            &g_elem_test_values[2])))  &&
                        (vec->count == 3)                              &&
                        (vec->capacity > 2) ),
                      "Push beyond capacity should trigger growth");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_push_front
  Tests d_ptr_vector_push_front.
  Tests the following:
  - NULL vector should fail
  - push to empty vector
  - push to non-empty vector (shifts existing)
*/
bool
d_tests_ptr_vector_push_front(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_push_front");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_front_null_vector",
                               d_container_code(d_ptr_vector_push_front(
                                                    NULL,
                                                    &g_elem_test_values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: push to empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_front_empty",
                      ( (d_container_ok(d_ptr_vector_push_front(
                                            vec,
                                            &g_elem_test_values[0])))  &&
                        (vec->count == 1)                              &&
                        (vec->elements[0] == &g_elem_test_values[0]) ),
                      "Push to empty vector should succeed");

        d_ptr_vector_free(vec);
    }

    // test 3: push to non-empty vector (shifts existing)
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_front_shift",
                      ( (d_container_ok(d_ptr_vector_push_front(
                                            vec,
                                            &g_elem_test_values[0])))  &&
                        (vec->count == 3)                              &&
                        (vec->elements[0] == &g_elem_test_values[0])   &&
                        (vec->elements[1] == &g_elem_test_values[1])   &&
                        (vec->elements[2] == &g_elem_test_values[2]) ),
                      "Push front should shift existing elements");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_pop_back
  Tests d_ptr_vector_pop_back.
  Tests the following:
  - NULL vector should return NULL
  - pop from empty vector
  - pop from non-empty vector
*/
bool
d_tests_ptr_vector_pop_back(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_pop_back");

    bool result = true;

    void* got = NULL;

    // test 1: NULL vector should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "pop_back_null_vector",
                               d_container_code(d_ptr_vector_pop_back(NULL,
                                                                      &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return NULL");

    struct dj_ptr_vector* vec = NULL;

    // test 2: pop from empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_empty",
                                   d_container_code(
                                       d_ptr_vector_pop_back(
                                           vec,
                                           &got)) == D_CONTAINER_STATUS_EMPTY,
                                   "Pop from empty vector should return NULL");

        d_ptr_vector_free(vec);
    }

    // test 3: pop from non-empty vector
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);

    void* popped = NULL;

    if (vec)
    {
        (void)d_ptr_vector_pop_back(vec,
                                    &popped);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_value",
                                   ( (popped == &g_elem_test_values[2]) &&
                                     (vec->count == 2) ),
                                   "Pop should return last element");

        (void)d_ptr_vector_pop_back(vec,
                                    &popped);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_second",
                                   ( (popped == &g_elem_test_values[1]) &&
                                     (vec->count == 1) ),
                                   "Second pop should return second-to-last");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_pop_front
  Tests d_ptr_vector_pop_front.
  Tests the following:
  - NULL vector should return NULL
  - pop from empty vector
  - pop from non-empty vector
*/
bool
d_tests_ptr_vector_pop_front(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_pop_front");

    bool result = true;

    void* got = NULL;

    // test 1: NULL vector should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "pop_front_null_vector",
                               d_container_code(d_ptr_vector_pop_front(NULL,
                                                                       &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return NULL");

    struct dj_ptr_vector* vec = NULL;

    // test 2: pop from empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_front_empty",
                                   d_container_code(
                                       d_ptr_vector_pop_front(
                                           vec,
                                           &got)) == D_CONTAINER_STATUS_EMPTY,
                                   "Pop from empty vector should return NULL");

        d_ptr_vector_free(vec);
    }

    // test 3: pop from non-empty vector
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);

    void* popped = NULL;

    if (vec)
    {
        (void)d_ptr_vector_pop_front(vec,
                                     &popped);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_front_value",
                                   ( (popped == &g_elem_test_values[0]) &&
                                     (vec->count == 2) ),
                                   "Pop should return first element");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_front_shift",
                                   ( (vec->elements[0] ==
                                      &g_elem_test_values[1]) &&
                                     (vec->elements[1] ==
                                      &g_elem_test_values[2]) ),
                                   "Remaining elements should be shifted");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_insert
  Tests d_ptr_vector_insert.
  Tests the following:
  - NULL vector should fail
  - insert at beginning
  - insert in middle
  - insert with negative index
  - out-of-bounds should fail
*/
bool
d_tests_ptr_vector_insert(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_insert");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_null_vector",
                               d_container_code(d_ptr_vector_insert(
                                                    NULL,
                                                    0,
                                                    &g_elem_test_values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: insert at beginning
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_beginning",
                      ( (d_container_ok(d_ptr_vector_insert(
                                            vec,
                                            0,
                                            &g_elem_test_values[0])))  &&
                        (vec->count == 3)                              &&
                        (vec->elements[0] == &g_elem_test_values[0]) ),
                      "Insert at beginning should work");

        d_ptr_vector_free(vec);
    }

    // test 3: insert in middle
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_middle",
                      ( (d_container_ok(d_ptr_vector_insert(
                                            vec,
                                            1,
                                            &g_elem_test_values[1]))) &&
                        (vec->elements[1] == &g_elem_test_values[1]) ),
                      "Insert in middle should work");

        d_ptr_vector_free(vec);
    }

    // test 4: insert with negative index
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_negative",
                                   d_container_ok(d_ptr_vector_insert(
                                                      vec,
                                                      -1,
                                                      &g_elem_test_values[1])),
                                   "Insert with negative index should work");

        // -1 goes before the last element, as in the arrays
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_negative_before_last",
                                   ( (vec->count == 3)         &&
                                     (vec->elements[0] ==
                                      &g_elem_test_values[0])  &&
                                     (vec->elements[1] ==
                                      &g_elem_test_values[1])  &&
                                     (vec->elements[2] ==
                                      &g_elem_test_values[2]) ),
                                   "-1 should insert before the last element");

        // a batch at -1 goes there too
        {
            const void* batch[2] =
                { &g_elem_test_values[3], &g_elem_test_values[4] };

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "insert_range_negative_before_last",
                          ( (d_container_ok(d_ptr_vector_insert_range(vec,
                                                                      -1,
                                                                      batch,
                                                                      2)))  &&
                            (vec->count == 5)                               &&
                            (vec->elements[2] == &g_elem_test_values[3])    &&
                            (vec->elements[3] == &g_elem_test_values[4])    &&
                            (vec->elements[4] == &g_elem_test_values[2]) ),
                          "A batch at -1 should go before the last element");
        }

        d_ptr_vector_free(vec);
    }

    // test 5: out-of-bounds should fail
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_oob",
                                   d_container_code(
                                       d_ptr_vector_insert(
                                           vec,
                                           100,
                                           &g_elem_test_values[2])) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds insert should fail");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_insert_range
  Tests d_ptr_vector_insert_range.
  Tests the following:
  - NULL vector should fail
  - NULL source with non-zero count should fail
  - zero count should succeed (no-op)
  - successful range insert
*/
bool
d_tests_ptr_vector_insert_range(
    struct dj_test_suite* _suite
)
{
    void* source[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_vector_insert_range");

    bool result = true;

    source[0] = &g_elem_test_values[2];
    source[1] = &g_elem_test_values[3];
    source[2] = &g_elem_test_values[4];

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_range_null_vector",
                               d_container_code(
                                   d_ptr_vector_insert_range(
                                       NULL,
                                       0,
                                       (const void**)source,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: NULL source with non-zero count should fail
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_range_null_source",
                      d_container_code(d_ptr_vector_insert_range(vec,
                                                                 0,
                                                                 NULL,
                                                                 3)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL source with non-zero count should fail");

        d_ptr_vector_free(vec);
    }

    // test 3: zero count should succeed (no-op)
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_range_zero_count",
                                   ( (d_container_ok(d_ptr_vector_insert_range(
                                                         vec,
                                                         1,
                                                         (const void**)source,
                                                         0))) &&
                                     (vec->count == 2) ),
                                   "Zero count should be no-op");

        d_ptr_vector_free(vec);
    }

    // test 4: successful range insert
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[5]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_range_success",
                                   ( (d_container_ok(d_ptr_vector_insert_range(
                                                         vec,
                                                         1,
                                                         (const void**)source,
                                                         3))) &&
                                     (vec->count == 5) ),
                                   "Insert range should succeed");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_erase
  Tests d_ptr_vector_erase.
  Tests the following:
  - NULL vector should fail
  - erase valid index
  - erase with negative index
*/
bool
d_tests_ptr_vector_erase(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_erase");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "erase_null_vector",
                               d_container_code(d_ptr_vector_erase(NULL,
                                                                   0)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: erase valid index
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "erase_middle",
                                   ( (d_container_ok(d_ptr_vector_erase(vec,
                                                                        1)))  &&
                                     (vec->count == 2)                        &&
                                     (vec->elements[0] ==
                                      &g_elem_test_values[0])                 &&
                                     (vec->elements[1] ==
                                      &g_elem_test_values[2]) ),
                                   "Erase middle element should work");

        d_ptr_vector_free(vec);
    }

    // test 3: erase with negative index
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "erase_negative",
                                   ( (d_container_ok(d_ptr_vector_erase(vec,
                                                                        -1))) &&
                                     (vec->count == 2) ),
                                   "Erase with negative index should work");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_erase_through
  Tests d_ptr_vector_erase_through.
  Tests the following:
  - NULL vector should fail
  - valid range erase
*/
bool
d_tests_ptr_vector_erase_through(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_erase_through");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "erase_range_null_vector",
                               d_container_code(
                                   d_ptr_vector_erase_through(
                                       NULL,
                                       0,
                                       1)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: valid range erase
    (void)d_ptr_vector_new_from_args(5,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2],
                                     &g_elem_test_values[3],
                                     &g_elem_test_values[4]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "erase_range_success",
                      ( (d_container_ok(d_ptr_vector_erase_through(vec,
                                                                   1,
                                                                   3)))  &&
                        (vec->count == 2)                                &&
                        (vec->elements[0] == &g_elem_test_values[0])     &&
                        (vec->elements[1] == &g_elem_test_values[4]) ),
                      "Erase range should remove middle elements");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_remove
  Tests d_ptr_vector_remove.
  Tests the following:
  - NULL vector should return NULL
  - empty vector should return NULL
  - valid removal
  - remove with negative index
*/
bool
d_tests_ptr_vector_remove(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_remove");

    bool result = true;

    void* got = NULL;

    // test 1: NULL vector should return NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "remove_null_vector",
                               d_container_code(d_ptr_vector_remove(NULL,
                                                                    0,
                                                                    &got)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return NULL");

    struct dj_ptr_vector* vec = NULL;

    // test 2: empty vector should return NULL
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_empty",
                                   d_container_code(d_ptr_vector_remove(
                                                        vec,
                                                        0,
                                                        &got)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Empty vector should return NULL");

        d_ptr_vector_free(vec);
    }

    // test 3: valid removal
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);

    void* removed = NULL;

    if (vec)
    {
        (void)d_ptr_vector_remove(vec,
                                  1,
                                  &removed);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_value",
                                   ( (removed == &g_elem_test_values[1]) &&
                                     (vec->count == 2) ),
                                   "Remove should return correct value");

        d_ptr_vector_free(vec);
    }

    // test 4: remove with negative index
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        (void)d_ptr_vector_remove(vec,
                                  -1,
                                  &removed);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_negative",
                                   removed == &g_elem_test_values[2],
                                   "Remove -1 should return last element");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_clear
  Tests d_ptr_vector_clear.
  Tests the following:
  - NULL vector should not crash
  - clear non-empty vector
*/
bool
d_tests_ptr_vector_clear(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_clear");

    bool result = true;

    // test 1: NULL vector should not crash
    d_ptr_vector_clear(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "clear_null_vector",
                               true,
                               "Clear NULL vector should not crash");

    struct dj_ptr_vector* vec = NULL;

    // test 2: clear non-empty vector
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &g_elem_test_values[0],
                                     &g_elem_test_values[1],
                                     &g_elem_test_values[2]);
    if (vec)
    {
        size_t original_capacity = vec->capacity;
        d_ptr_vector_clear(vec);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "clear_result",
                      ( (vec->count == 0) &&
                        (vec->capacity == original_capacity) ),
                      "Clear should zero count but preserve capacity");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_element_all
  Aggregation function that runs all pointer vector element tests.
*/
bool
d_tests_ptr_vector_element_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_element_all");

    bool result = true;

    result &= d_tests_ptr_vector_push_back(_suite);
    result &= d_tests_ptr_vector_push_front(_suite);
    result &= d_tests_ptr_vector_pop_back(_suite);
    result &= d_tests_ptr_vector_pop_front(_suite);
    result &= d_tests_ptr_vector_insert(_suite);
    result &= d_tests_ptr_vector_insert_range(_suite);
    result &= d_tests_ptr_vector_erase(_suite);
    result &= d_tests_ptr_vector_erase_through(_suite);
    result &= d_tests_ptr_vector_remove(_suite);
    result &= d_tests_ptr_vector_clear(_suite);

    return result;
}
