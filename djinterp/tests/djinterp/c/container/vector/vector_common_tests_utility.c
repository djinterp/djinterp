/*******************************************************************************
* djinterp [container]                             vector_common_tests_utility.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_common_tests_utility.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./vector_common_tests.h"  // d_tests_vector_common_swap
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_vector_common_swap
  Tests the d_vector_common_swap function for swapping elements.
  Tests the following:
  - NULL elements handling
  - zero element_size rejection
  - zero count handling
  - invalid index handling
  - same index handling (no-op)
  - successful swap with positive indices
  - successful swap with negative indices
*/
bool
d_tests_vector_common_swap(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_common_swap");

    bool result = true;

    // test 1: NULL elements should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_null_elements",
                               d_container_code(
                                   d_vector_common_swap(
                                       NULL,
                                       5,
                                       sizeof(int),
                                       0,
                                       1)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL elements should return D_FAILURE");

    // test 2: zero element_size should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_zero_element_size",
                               d_container_code(d_vector_common_swap(elements,
                                                                     5,
                                                                     0,
                                                                     0,
                                                                     1)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 3: zero count should fail
    elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_zero_count",
                               d_container_code(
                                   d_vector_common_swap(
                                       elements,
                                       0,
                                       sizeof(int),
                                       0,
                                       1)) == D_CONTAINER_STATUS_INDEX_RANGE,
                               "Zero count should return D_FAILURE");

    free(elements);

    // test 4: invalid index_a should fail
    elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         10);

    {
        int* arr = (int*)elements;
        arr[0] = 10;
        arr[1] = 20;
        arr[2] = 30;
        count  = 3;
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_invalid_index_a",
                               d_container_code(
                                   d_vector_common_swap(
                                       elements,
                                       count,
                                       sizeof(int),
                                       10,
                                       0)) == D_CONTAINER_STATUS_INDEX_RANGE,
                               "Invalid index_a should return D_FAILURE");

    // test 5: invalid index_b should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_invalid_index_b",
                               d_container_code(
                                   d_vector_common_swap(
                                       elements,
                                       count,
                                       sizeof(int),
                                       0,
                                       10)) == D_CONTAINER_STATUS_INDEX_RANGE,
                               "Invalid index_b should return D_FAILURE");

    // test 6: same index should succeed (no-op)
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_same_index",
                               d_container_ok(d_vector_common_swap(elements,
                                                                   count,
                                                                   sizeof(int),
                                                                   1,
                                                                   1)),
                               "Same index should return D_SUCCESS (no-op)");

    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_same_index_unchanged",
                               ((int*)elements)[1] == 20,
                               "Element should be unchanged after self-swap");

    // test 7: successful swap with positive indices
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_positive_success",
                               d_container_ok(d_vector_common_swap(elements,
                                                                   count,
                                                                   sizeof(int),
                                                                   0,
                                                                   2)),
                               "Swap with positive indices should succeed");

    {
        int* arr = (int*)elements;
        bool swapped = ( (arr[0] == 30) &&
                         (arr[2] == 10) );

        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_positive_result",
                                   swapped,
                                   "Elements 0 and 2 should be swapped");
    }

    // test 8: swap back using negative indices
    result &= D_TEST_CHECK_MSG(_suite,
                               "swap_negative_success",
                               d_container_ok(d_vector_common_swap(elements,
                                                                   count,
                                                                   sizeof(int),
                                                                   0,
                                                                   -1)),
                               "Swap with negative index should succeed");

    {
        int* arr = (int*)elements;
        bool restored = ( (arr[0] == 10) &&
                          (arr[2] == 30) );

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "swap_negative_result",
                      restored,
                      "Elements should be swapped back to original");
    }

    // test 9: swap with struct type
    if (elements)
    {
        free(elements);
    }

    {
        struct dj_test_struct
        {
            int  a;
            char b[10];
        };

        elements = NULL;
        count    = 0;
        capacity = 0;
        d_vector_common_init(&elements,
                             &count,
                             &capacity,
                             sizeof(struct dj_test_struct),
                             10);

        struct dj_test_struct* struct_elements =
            (struct dj_test_struct*)elements;
        struct_elements[0].a = 100;
        d_strcpy_s(struct_elements[0].b,
                   sizeof(struct_elements[0].b),
                   "first");
        struct_elements[1].a = 200;
        d_strcpy_s(struct_elements[1].b,
                   sizeof(struct_elements[1].b),
                   "second");
        count = 2;

        result &= D_TEST_CHECK_MSG(_suite,
                                   "swap_struct_success",
                                   d_container_ok(
                                       d_vector_common_swap(
                                           elements,
                                           count,
                                           sizeof(struct dj_test_struct),
                                           0,
                                           1)),
                                   "Swap with struct type should succeed");

        {
            bool correct = (struct_elements[0].a == 200)  &&
                           (strcmp(struct_elements[0].b,
                                   "second") == 0)        &&
                           (struct_elements[1].a == 100)  &&
                           (strcmp(struct_elements[1].b,
                                   "first") == 0);

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "swap_struct_result",
                          correct,
                          "Struct elements should be correctly swapped");
        }
    }

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_copy_to
  Tests the d_vector_common_copy_to function for copying to a buffer.
  Tests the following:
  - NULL destination handling
  - zero element_size rejection
  - zero count (success, nothing to copy)
  - NULL source with non-zero count (success, nothing to copy)
  - destination too small handling
  - successful copy
*/
bool
d_tests_vector_common_copy_to(
    struct dj_test_suite* _suite
)
{
    int dest[10] = {0};

    d_test_suite_test(_suite,
                      "vector_common_copy_to");

    bool result = true;

    // test 1: NULL destination should fail
    void* elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_null_dest",
                               d_container_code(
                                   d_vector_common_copy_to(
                                       elements,
                                       5,
                                       sizeof(int),
                                       NULL,
                                       10)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL destination should return D_FAILURE");

    free(elements);

    // test 2: zero element_size should fail
    elements = malloc(10 * sizeof(int));
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_zero_element_size",
                               d_container_code(d_vector_common_copy_to(
                                                    elements,
                                                    5,
                                                    0,
                                                    dest,
                                                    10)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "Zero element_size should return D_FAILURE");

    free(elements);

    // test 3: zero count should succeed (nothing to copy)
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_to_zero_count",
                  d_container_ok(d_vector_common_copy_to(NULL,
                                                         0,
                                                         sizeof(int),
                                                         dest,
                                                         10)),
                  "Zero count should return D_SUCCESS (nothing to copy)");

    // test 4: NULL source with non-zero count should succeed (nothing to copy)
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_null_source",
                               d_container_ok(d_vector_common_copy_to(
                                                  NULL,
                                                  0,
                                                  sizeof(int),
                                                  dest,
                                                  10)),
                               "NULL source should return D_SUCCESS");

    // test 5: destination too small should fail
    elements = NULL;
    size_t count    = 0;
    size_t capacity = 0;
    d_vector_common_init(&elements,
                         &count,
                         &capacity,
                         sizeof(int),
                         10);

    {
        int*   arr = (int*)elements;
        for (size_t i = 0; i < 10; i++)
        {
            arr[i] = (int)((i + 1) * 10);
        }
        count = 10;
    }

    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_dest_too_small",
                               d_container_code(
                                   d_vector_common_copy_to(
                                       elements,
                                       count,
                                       sizeof(int),
                                       dest,
                                       5)) == D_CONTAINER_STATUS_INDEX_RANGE,
                               "Destination too small should return D_FAILURE");

    // test 6: successful copy
    memset(dest,
           0,
           sizeof(dest));
    count = 5;
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_success",
                               d_container_ok(d_vector_common_copy_to(
                                                  elements,
                                                  count,
                                                  sizeof(int),
                                                  dest,
                                                  10)),
                               "Valid copy should return D_SUCCESS");

    {
        int* src     = (int*)elements;
        bool correct = true;

        for (size_t i = 0; i < 5; i++)
        {
            if (dest[i] != src[i])
            {
                correct = false;

                break;
            }
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_values",
                                   correct,
                                   "Copied values should match source");
    }

    // test 7: exact capacity copy
    memset(dest,
           0,
           sizeof(dest));
    count = 10;
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_exact_capacity",
                               d_container_ok(d_vector_common_copy_to(
                                                  elements,
                                                  count,
                                                  sizeof(int),
                                                  dest,
                                                  10)),
                               "Copy with exact capacity should succeed");

    if (elements)
    {
        free(elements);
    }

    return result;
}

/*
d_tests_vector_common_utility_all
  Aggregation function that runs all utility tests.
*/
bool
d_tests_vector_common_utility_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_common_utility_all");

    bool result = true;

    result &= d_tests_vector_common_swap(_suite);
    result &= d_tests_vector_common_copy_to(_suite);

    return result;
}
