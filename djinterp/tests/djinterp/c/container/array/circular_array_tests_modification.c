/*******************************************************************************
* djinterp [container]                       circular_array_tests_modification.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/circular_array_tests_modification.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./circular_array_tests.h"  // d_tests_circular_array_push
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  MODIFICATION FUNCTION TESTS - PUSH/POP OPERATIONS
//==============================================================================

/*
d_tests_circular_array_push
  Tests the d_circular_array_push function.
  Tests the following:
  - push to empty array
  - push multiple elements
  - push to full array fails
  - push updates count and tail
*/
bool
d_tests_circular_array_push(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40, 50};

    d_test_suite_test(_suite,
                      "circular_array_push");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(3,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: push to empty array
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_empty",
                                   d_container_ok(d_circular_array_push(
                                                      arr,
                                                      &values[0])),
                                   "Push to empty array should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_empty_count",
                                   arr->count == 1,
                                   "Count should be 1 after push");

        // test 2: push multiple elements
        d_circular_array_push(arr,
                              &values[1]);
        d_circular_array_push(arr,
                              &values[2]);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_multiple_count",
                                   arr->count == 3,
                                   "Count should be 3 after three pushes");

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_order_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "First element should be 10");

        (void)d_circular_array_get(arr,
                                   2,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_order_last",
                                   ( (elem != NULL) &&
                                     (*elem == 30) ),
                                   "Last element should be 30");

        // test 3: push to full array fails
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_full",
                                   d_container_code(d_circular_array_push(
                                                        arr,
                                                        &values[3])) ==
                                   D_CONTAINER_STATUS_FULL,
                                   "Push to full array should fail");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_full_count_unchanged",
                                   arr->count == 3,
                                   "Count should remain 3");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_null_array",
                               d_container_code(d_circular_array_push(
                                                    NULL,
                                                    &values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Push to NULL array should fail");

    return result;
}

/*
d_tests_circular_array_push_front
  Tests the d_circular_array_push_front function.
  Tests the following:
  - push_front to empty array
  - push_front adds to beginning
  - push_front to full array fails
*/
bool
d_tests_circular_array_push_front(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_push_front");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(3,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: push_front to empty array
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_front_empty",
                                   d_container_ok(d_circular_array_push_front(
                                                      arr,
                                                      &values[0])),
                                   "Push front to empty should succeed");

        // test 2: push_front adds to beginning
        d_circular_array_push_front(arr,
                                    &values[1]);

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_front_order",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "Push front should add to beginning");

        (void)d_circular_array_get(arr,
                                   1,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_front_second",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "Original element should be second");

        // test 3: push_front to full array fails
        d_circular_array_push_front(arr,
                                    &values[2]);  // fill it
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_front_full",
                                   d_container_code(d_circular_array_push_front(
                                                        arr,
                                                        &values[0])) ==
                                   D_CONTAINER_STATUS_FULL,
                                   "Push front to full should fail");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_front_null",
                               d_container_code(d_circular_array_push_front(
                                                    NULL,
                                                    &values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Push front to NULL should fail");

    return result;
}

/*
d_tests_circular_array_push_back
  Tests the d_circular_array_push_back function (alias for push).
  Tests the following:
  - push_back adds to end
  - same behavior as push
*/
bool
d_tests_circular_array_push_back(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20};

    d_test_suite_test(_suite,
                      "circular_array_push_back");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        d_circular_array_push_back(arr,
                                   &values[0]);
        d_circular_array_push_back(arr,
                                   &values[1]);

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_back_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "First element should be 10");

        (void)d_circular_array_get(arr,
                                   1,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_back_second",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "Second element should be 20");

        d_circular_array_free(arr);
    }

    return result;
}

/*
d_tests_circular_array_push_all
  Tests the d_circular_array_push_all function.
  Tests the following:
  - push_all multiple elements
  - push_all partial when not enough space
  - push_all to full array fails
*/
bool
d_tests_circular_array_push_all(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40, 50};

    d_test_suite_test(_suite,
                      "circular_array_push_all");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: push_all multiple elements
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_valid",
                                   d_container_ok(d_circular_array_push_all(
                                                      arr,
                                                      values,
                                                      3)),
                                   "Push all should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_count",
                                   arr->count == 3,
                                   "Count should be 3");

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "First element should be 10");

        (void)d_circular_array_get(arr,
                                   2,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_last",
                                   ( (elem != NULL) &&
                                     (*elem == 30) ),
                                   "Last element should be 30");

        // test 2: push_all when not enough space
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_overflow",
                                   d_container_code(
                                       d_circular_array_push_all(
                                           arr,
                                           &values[3],
                                           3)) == D_CONTAINER_STATUS_FULL,
                                   "Push all exceeding capacity should fail");

        d_circular_array_free(arr);
    }

    // test 3: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_all_null",
                               d_container_code(
                                   d_circular_array_push_all(
                                       NULL,
                                       values,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Push all to NULL should fail");

    // test 4: NULL elements
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_null_elements",
                                   d_container_code(d_circular_array_push_all(
                                                        arr,
                                                        NULL,
                                                        3)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "Push all with NULL elements should fail");

        // a NULL source with no elements is the empty list: nothing changes
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_all_null_zero",
                      ( (d_container_yes(d_circular_array_push_all(arr,
                                                                   NULL,
                                                                   0))) &&
                        (arr->count == 0) ),
                      "Push all of NULL and 0 should succeed, pushing nothing");
        result &=
            D_TEST_CHECK_MSG(
                _suite,
                "push_all_front_null_zero",
                ( (d_container_yes(d_circular_array_push_all_front(arr,
                                                                   NULL,
                                                                   0))) &&
                  (arr->count == 0) ),
                "Push all to the front of NULL and 0 should succeed, pushing nothing");
        result &=
            D_TEST_CHECK_MSG(
                _suite,
                "push_all_overwrite_null_zero",
                ( (d_container_yes(d_circular_array_push_all_overwrite(arr,
                                                                       NULL,
                                                                       0))) &&
                  (arr->count == 0) ),
                "Push all, overwriting, of NULL and 0 should succeed, pushing nothing");
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_all_front_null_elements",
                      d_container_code(d_circular_array_push_all_front(arr,
                                                                       NULL,
                                                                       3)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "Push all to the front with NULL elements should fail");
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_all_overwrite_null_elements",
                      d_container_code(
                          d_circular_array_push_all_overwrite(
                              arr,
                              NULL,
                              3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "Push all, overwriting, with NULL elements should fail");

        d_circular_array_free(arr);
    }

    return result;
}

/*
d_tests_circular_array_push_all_front
  Tests the d_circular_array_push_all_front function.
  Tests the following:
  - push_all_front adds elements to beginning
  - order preserved
*/
bool
d_tests_circular_array_push_all_front(
    struct dj_test_suite* _suite
)
{
    int initial  = 100;
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_push_all_front");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        d_circular_array_push(arr,
                              &initial);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_front_valid",
                                   d_container_ok(
                                       d_circular_array_push_all_front(arr,
                                                                       values,
                                                                       3)),
                                   "Push all front should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_front_count",
                                   arr->count == 4,
                                   "Count should be 4");

        // order should be: 10, 20, 30, 100
        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_front_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "First element should be 10");

        (void)d_circular_array_get(arr,
                                   3,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_all_front_last",
                                   ( (elem != NULL) &&
                                     (*elem == 100) ),
                                   "Last element should be original 100");

        // pushing none changes nothing
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "push_all_front_none",
                      ( (d_container_code(d_circular_array_push_all_front(
                                              arr,
                                              values,
                                              0)) == D_CONTAINER_STATUS_OK) &&
                        (arr->count == 4) ),
                      "Pushing none should succeed, changing nothing");

        d_circular_array_free(arr);
    }

    return result;
}

/*
d_tests_circular_array_pop
  Tests the d_circular_array_pop function.
  Tests the following:
  - pop from non-empty array
  - pop returns elements in FIFO order
  - pop from empty array returns NULL
  - pop updates count and head
*/
bool
d_tests_circular_array_pop(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_pop");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: pop from empty array
        (void)d_circular_array_pop(arr,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_empty",
                                   elem == NULL,
                                   "Pop from empty should return NULL");

        // add elements
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 2: pop returns first element (FIFO)
        (void)d_circular_array_pop(arr,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "Pop should return first element");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_count",
                                   arr->count == 2,
                                   "Count should decrease after pop");

        // test 3: pop sequence maintains FIFO
        (void)d_circular_array_pop(arr,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_second",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "Second pop should return 20");

        (void)d_circular_array_pop(arr,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_third",
                                   ( (elem != NULL) &&
                                     (*elem == 30) ),
                                   "Third pop should return 30");

        // test 4: array now empty
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_now_empty",
                                   d_container_yes(d_circular_array_is_empty(
                                                       arr)),
                                   "Array should be empty after all pops");

        d_circular_array_free(arr);
    }

    // test 5: NULL array
    (void)d_circular_array_pop(NULL,
                               (void**)&elem);
    result &= D_TEST_CHECK_MSG(_suite,
                               "pop_null",
                               elem == NULL,
                               "Pop from NULL should return NULL");

    return result;
}

/*
d_tests_circular_array_pop_front
  Tests the d_circular_array_pop_front function (alias for pop).
*/
bool
d_tests_circular_array_pop_front(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_pop_front");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        (void)d_circular_array_pop_front(arr,
                                         (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_front_value",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "Pop front should return first element");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_front_count",
                                   arr->count == 2,
                                   "Count should decrease");

        d_circular_array_free(arr);
    }

    return result;
}

/*
d_tests_circular_array_pop_back
  Tests the d_circular_array_pop_back function.
  Tests the following:
  - pop_back removes last element
  - pop_back from empty returns NULL
*/
bool
d_tests_circular_array_pop_back(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_pop_back");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: pop_back from empty
        (void)d_circular_array_pop_back(arr,
                                        (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_empty",
                                   elem == NULL,
                                   "Pop back from empty should return NULL");

        // add elements
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 2: pop_back returns last element
        (void)d_circular_array_pop_back(arr,
                                        (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_last",
                                   ( (elem != NULL) &&
                                     (*elem == 30) ),
                                   "Pop back should return last element");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_count",
                                   arr->count == 2,
                                   "Count should decrease");

        // test 3: verify remaining elements
        (void)d_circular_array_back(arr,
                                    (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_back_new_last",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "New last element should be 20");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    (void)d_circular_array_pop_back(NULL,
                                    (void**)&elem);
    result &= D_TEST_CHECK_MSG(_suite,
                               "pop_back_null",
                               elem == NULL,
                               "Pop back from NULL should return NULL");

    return result;
}

/*
d_tests_circular_array_pop_to
  Tests the d_circular_array_pop_to function.
  Tests the following:
  - pop_to copies value to output
  - pop_to on empty returns false
*/
bool
d_tests_circular_array_pop_to(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_pop_to");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int output = 0;

    if (arr)
    {
        // test 1: pop_to on empty
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_to_empty",
                                   d_container_code(d_circular_array_pop_to(
                                                        arr,
                                                        &output)) ==
                                   D_CONTAINER_STATUS_EMPTY,
                                   "Pop to on empty should fail");

        // add elements
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 2: pop_to copies value
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_to_success",
                                   d_container_ok(d_circular_array_pop_to(
                                                      arr,
                                                      &output)),
                                   "Pop to should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_to_value",
                                   output == 10,
                                   "Output should be 10");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pop_to_count",
                                   arr->count == 2,
                                   "Count should decrease");

        d_circular_array_free(arr);
    }

    // test 3: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "pop_to_null_array",
                               d_container_code(d_circular_array_pop_to(
                                                    NULL,
                                                    &output)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Pop to with NULL array should fail");

    return result;
}

/*
d_tests_circular_array_push_overwrite
  Tests the d_circular_array_push_overwrite function.
  Tests the following:
  - push_overwrite to non-full array
  - push_overwrite to full array overwrites oldest
*/
bool
d_tests_circular_array_push_overwrite(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40};

    d_test_suite_test(_suite,
                      "circular_array_push_overwrite");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(3,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        // test 1: push_overwrite to non-full array
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_empty",
                                   d_container_ok(
                                       d_circular_array_push_overwrite(
                                           arr,
                                           &values[0])),
                                   "Push overwrite to empty should succeed");

        d_circular_array_push_overwrite(arr,
                                        &values[1]);
        d_circular_array_push_overwrite(arr,
                                        &values[2]);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_full",
                                   arr->count == 3,
                                   "Array should be full");

        // test 2: push_overwrite to full array overwrites oldest
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_overflow",
                                   d_container_ok(
                                       d_circular_array_push_overwrite(
                                           arr,
                                           &values[3])),
                                   "Push overwrite to full should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_count_same",
                                   arr->count == 3,
                                   "Count should still be 3");

        // oldest (10) should be overwritten, now 20, 30, 40
        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_new_first",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "First element should now be 20");

        (void)d_circular_array_get(arr,
                                   2,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "push_overwrite_new_last",
                                   ( (elem != NULL) &&
                                     (*elem == 40) ),
                                   "Last element should be 40");

        d_circular_array_free(arr);
    }

    // test 3: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "push_overwrite_null",
                               d_container_code(d_circular_array_push_overwrite(
                                                    NULL,
                                                    &values[0])) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Push overwrite to NULL should fail");

    return result;
}

/*
d_tests_circular_array_modification_all
  Aggregation function that runs all modification tests.
*/
bool
d_tests_circular_array_modification_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "circular_array_modification_all");

    bool result = true;

    result &= d_tests_circular_array_push(_suite);
    result &= d_tests_circular_array_push_front(_suite);
    result &= d_tests_circular_array_push_back(_suite);
    result &= d_tests_circular_array_push_all(_suite);
    result &= d_tests_circular_array_push_all_front(_suite);
    result &= d_tests_circular_array_pop(_suite);
    result &= d_tests_circular_array_pop_front(_suite);
    result &= d_tests_circular_array_pop_back(_suite);
    result &= d_tests_circular_array_pop_to(_suite);
    result &= d_tests_circular_array_push_overwrite(_suite);

    return result;
}
