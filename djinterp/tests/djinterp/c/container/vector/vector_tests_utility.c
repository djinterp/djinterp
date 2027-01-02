/*******************************************************************************
* djinterp [container]                                    vector_tests_utility.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_tests_utility.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <string.h>  // memset
// djinterp
#include "./vector_tests.h"  // d_tests_vector_swap, d_tests_vector_reverse
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/vector.h"  // d_vector_swap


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
int_comparator_util(
    const void* _a,
    const void* _b
)
{
    int a = *(const int*)_a;
    int b = *(const int*)_b;

    return (a > b) - (a < b);
}

/*
d_tests_vector_swap
  Tests the d_vector_swap function.
  Tests the following:
  - NULL vector rejection
  - empty vector rejection
  - successful swap
  - negative index support
*/
bool
d_tests_vector_swap(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_swap");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_null_vector",
                               d_container_code(d_vector_swap(NULL,
                                                              0,
                                                              1)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: empty vector should fail
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_empty_vector",
                                   d_container_code(d_vector_swap(vec,
                                                                  0,
                                                                  1)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Empty vector should return D_FAILURE");

        d_vector_free(vec);
    }

    // test 3: successful swap
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_success",
                                   d_container_ok(d_vector_swap(vec,
                                                                0,
                                                                2)),
                                   "Swap should succeed");

        {
            int* arr = (int*)vec->elements;
            bool swapped = ( (arr[0] == 30) &&
                             (arr[2] == 10) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "swap_result",
                                       swapped,
                                       "Elements 0 and 2 should be swapped");
        }

        // test 4: negative index support
        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_negative",
                                   d_container_ok(d_vector_swap(vec,
                                                                0,
                                                                -1)),
                                   "Swap with negative index should succeed");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_reverse
  Tests the d_vector_reverse function.
  Tests the following:
  - NULL vector rejection
  - successful reverse
*/
bool
d_tests_vector_reverse(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_reverse");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "reverse_null_vector",
                               d_container_code(d_vector_reverse(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: successful reverse
    (void)d_vector_new_from_args(sizeof(int),
                                 5,
                                 &vec,
                                 1,
                                 2,
                                 3,
                                 4,
                                 5);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_success",
                                   d_container_ok(d_vector_reverse(vec)),
                                   "Reverse should succeed");

        {
            int* arr = (int*)vec->elements;
            bool reversed = ( (arr[0] == 5)  &&
                              (arr[1] == 4)  &&
                              (arr[2] == 3)  &&
                              (arr[3] == 2)  &&
                              (arr[4] == 1) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "reverse_result",
                                       reversed,
                                       "Elements should be [5, 4, 3, 2, 1]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_sort
  Tests the d_vector_sort function.
  Tests the following:
  - NULL vector handling
  - NULL comparator handling
  - successful sort
*/
bool
d_tests_vector_sort(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_sort");

    bool result = true;

    // test 1: NULL vector should not crash
    d_vector_sort(NULL,
                  int_comparator_util);
    result &= D_TEST_CHECK_MSG(_suite,
                               "sort_null_vector",
                               true,
                               "NULL vector should not crash");

    struct dj_vector* vec = NULL;

    // test 2: NULL comparator should not crash
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 30,
                                 10,
                                 20);

    if (vec)
    {
        d_vector_sort(vec,
                      NULL);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_null_comparator",
                                   true,
                                   "NULL comparator should not crash");

        // test 3: successful sort
        d_vector_sort(vec,
                      int_comparator_util);

        {
            int* arr = (int*)vec->elements;
            bool sorted = ( (arr[0] == 10)  &&
                            (arr[1] == 20)  &&
                            (arr[2] == 30) );

            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "sort_result",
                                 sorted,
                                 "Elements should be sorted [10, 20, 30]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_copy_to
  Tests the d_vector_copy_to function.
  Tests the following:
  - NULL vector rejection
  - NULL destination rejection
  - destination too small rejection
  - successful copy
*/
bool
d_tests_vector_copy_to(
    struct dj_test_suite* _suite
)
{
    int dest[10] = {0};

    d_test_suite_test(_suite,
                      "vector_copy_to");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_null_vector",
                               d_container_code(d_vector_copy_to(NULL,
                                                                 dest,
                                                                 10)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: NULL destination should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_null_dest",
                                   d_container_code(d_vector_copy_to(vec,
                                                                     NULL,
                                                                     10)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL destination should return D_FAILURE");

        // test 3: destination too small should fail
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_small_dest",
                                   d_container_code(d_vector_copy_to(vec,
                                                                     dest,
                                                                     2)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Small destination should return D_FAILURE");

        // test 4: successful copy
        memset(dest,
               0,
               sizeof(dest));
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_success",
                                   d_container_ok(d_vector_copy_to(vec,
                                                                   dest,
                                                                   10)),
                                   "Copy should succeed");

        {
            bool copied = ( (dest[0] == 10)  &&
                            (dest[1] == 20)  &&
                            (dest[2] == 30) );

            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "copy_to_values",
                                 copied,
                                 "Destination should contain [10, 20, 30]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_utility_all
  Aggregation function that runs all utility tests.
*/
bool
d_tests_vector_utility_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_utility_all");

    bool result = true;

    result &= d_tests_vector_swap(_suite);
    result &= d_tests_vector_reverse(_suite);
    result &= d_tests_vector_sort(_suite);
    result &= d_tests_vector_copy_to(_suite);

    return result;
}
