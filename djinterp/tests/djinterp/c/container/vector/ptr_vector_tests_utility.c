/*******************************************************************************
* djinterp [container]                                ptr_vector_tests_utility.c
*
*   Unit tests for ptr_vector utility functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_utility.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_swap
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // d_ptr_vector_swap


static int dj_internal_values[] = {50, 10, 40, 20, 30};

/**
 * @brief Orders two elements of a pointer array by the ints they point to; a
 *        NULL pointer sorts first.
 *
 * @param[in] _a  points to the first element, a pointer to int.
 * @param[in] _b  points to the second element, a pointer to int.
 * @return -1, 0 or 1 as the first int is less than, equal to or greater than
 *         the second.
 */
static
int
int_ptr_comparator(
    const void* _a,
    const void* _b
)
{

    // _a and _b are pointers to elements of the void*[] array
    const void* ptr_a = *(const void**)_a;
    const void* ptr_b = *(const void**)_b;

    if ( (!ptr_a) &&
         (!ptr_b) )
    {
        return 0;
    }

    if (!ptr_a)
    {
        return -1;
    }

    if (!ptr_b)
    {
        return 1;
    }

    int val_a = *(const int*)ptr_a;
    int val_b = *(const int*)ptr_b;

    return (val_a > val_b) - (val_a < val_b);
}

/*
d_tests_ptr_vector_swap
  Tests d_ptr_vector_swap.
  Tests the following:
  - NULL vector should fail
  - swap elements
*/
bool
d_tests_ptr_vector_swap(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_swap");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_null_vector",
                               d_container_code(d_ptr_vector_swap(NULL,
                                                                  0,
                                                                  1)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: swap elements
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_success",
                                   ( (d_container_ok(d_ptr_vector_swap(vec,
                                                                       0,
                                                                       2)))  &&
                                     (vec->elements[0] ==
                                      &dj_internal_values[2])                &&
                                     (vec->elements[2] ==
                                      &dj_internal_values[0]) ),
                                   "Swap should exchange elements");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_same_index",
                                   d_container_ok(d_ptr_vector_swap(vec,
                                                                    1,
                                                                    1)),
                                   "Swap same index should succeed (no-op)");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_negative_index",
                                   d_container_ok(d_ptr_vector_swap(vec,
                                                                    -1,
                                                                    0)),
                                   "Swap with negative index should work");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_oob",
                                   d_container_code(d_ptr_vector_swap(vec,
                                                                      0,
                                                                      100)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Out-of-bounds swap should fail");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_reverse
  Tests d_ptr_vector_reverse.
  Tests the following:
  - NULL vector should fail
  - reverse elements
  - single element
*/
bool
d_tests_ptr_vector_reverse(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_reverse");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "reverse_null_vector",
                               d_container_code(d_ptr_vector_reverse(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: reverse elements
    (void)d_ptr_vector_new_from_args(5,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2],
                                     &dj_internal_values[3],
                                     &dj_internal_values[4]);
    if (vec)
    {
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "reverse_success",
                             ( (d_container_ok(d_ptr_vector_reverse(vec)))   &&
                               (vec->elements[0] == &dj_internal_values[4])  &&
                               (vec->elements[1] == &dj_internal_values[3])  &&
                               (vec->elements[2] == &dj_internal_values[2])  &&
                               (vec->elements[3] == &dj_internal_values[1])  &&
                               (vec->elements[4] == &dj_internal_values[0]) ),
                             "Reverse should reverse element order");

        d_ptr_vector_free(vec);
    }

    // test 3: single element
    (void)d_ptr_vector_new_from_args(1,
                                     &vec,
                                     &dj_internal_values[0]);
    if (vec)
    {
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "reverse_single",
                             ( (d_container_ok(d_ptr_vector_reverse(vec))) &&
                               (vec->elements[0] == &dj_internal_values[0]) ),
                             "Reverse single element should succeed");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_sort
  Tests d_ptr_vector_sort.
  Tests the following:
  - NULL checks - sort returns void
  - sort elements
  - empty vector
*/
bool
d_tests_ptr_vector_sort(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_sort");

    bool result = true;

    // test 1: NULL checks - sort returns void
    d_ptr_vector_sort(NULL,
                      int_ptr_comparator);
    result &= D_TEST_CHECK_MSG(_suite,
                               "sort_null_vector",
                               true,
                               "Sort NULL vector should not crash");

    struct dj_ptr_vector* vec = NULL;

    // test 2: sort elements
    // 50, 10, 40, 20, 30
    (void)d_ptr_vector_new_from_args(5,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2],
                                     &dj_internal_values[3],
                                     &dj_internal_values[4]);
    if (vec)
    {
        d_ptr_vector_sort(vec,
                          int_ptr_comparator);

        // after sort: 10, 20, 30, 40, 50
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_success",
                                   ( (*(int*)vec->elements[0] == 10)  &&
                                     (*(int*)vec->elements[1] == 20)  &&
                                     (*(int*)vec->elements[2] == 30)  &&
                                     (*(int*)vec->elements[3] == 40)  &&
                                     (*(int*)vec->elements[4] == 50) ),
                                   "Sort should order elements correctly");

        d_ptr_vector_free(vec);
    }

    // test 3: empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_sort(vec,
                          int_ptr_comparator);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_empty",
                                   vec->count == 0,
                                   "Sort empty vector should work");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_copy_to
  Tests d_ptr_vector_copy_to.
  Tests the following:
  - NULL vector should fail
  - copy tests
*/
bool
d_tests_ptr_vector_copy_to(
    struct dj_test_suite* _suite
)
{
    void* dest[10] = {0};

    d_test_suite_test(_suite,
                      "ptr_vector_copy_to");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_null_vector",
                               d_container_code(d_ptr_vector_copy_to(NULL,
                                                                     dest,
                                                                     10)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: copy tests
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_null_dest",
                                   d_container_code(d_ptr_vector_copy_to(vec,
                                                                         NULL,
                                                                         10)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL destination should return D_FAILURE");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_small_dest",
                                   d_container_code(d_ptr_vector_copy_to(vec,
                                                                         dest,
                                                                         2)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Too small destination should fail");

        result &=
            D_TEST_CHECK_MSG(_suite,
                             "copy_to_success",
                             ( (d_container_ok(d_ptr_vector_copy_to(vec,
                                                                    dest,
                                                                    10)))  &&
                               (dest[0] == &dj_internal_values[0])         &&
                               (dest[1] == &dj_internal_values[1])         &&
                               (dest[2] == &dj_internal_values[2]) ),
                             "Copy to should copy all elements");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_utility_all
  Aggregation function that runs all pointer vector utility tests.
*/
bool
d_tests_ptr_vector_utility_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_utility_all");

    bool result = true;

    result &= d_tests_ptr_vector_swap(_suite);
    result &= d_tests_ptr_vector_reverse(_suite);
    result &= d_tests_ptr_vector_sort(_suite);
    result &= d_tests_ptr_vector_copy_to(_suite);

    return result;
}
