/*******************************************************************************
* djinterp [container]                             ptr_array_tests_constructor.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/ptr_array_tests_constructor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./ptr_array_tests.h"  // d_tests_ptr_array_new
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/array/ptr_array.h"  // dj_ptr_array


//==============================================================================
// 1.  HELPER FUNCTIONS
//==============================================================================

// helper comparator for int pointer values
/**
 * @brief Orders two ints, as a comparator.
 *
 * @param[in] _a  the first int.
 * @param[in] _b  the second int.
 * @return -1, 0 or 1 as *_a is less than, equal to or greater than *_b.
 */
static
int
int_ptr_comparator(
    const void* _a,
    const void* _b
)
{

    // compare the integer values pointed to by the pointers
    int a = *(const int*)_a;
    int b = *(const int*)_b;

    return (a > b) - (a < b);
}


//==============================================================================
// 2.  CONSTRUCTOR FUNCTION TESTS
//==============================================================================

/*
d_tests_ptr_array_new
  Tests the d_ptr_array_new function.
  Tests the following:
  - creation with zero initial size
  - creation with positive initial size
  - array structure is properly initialized
*/
bool
d_tests_ptr_array_new(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_array_new");

    bool result = true;

    struct dj_ptr_array* arr = NULL;

    // test 1: creation with zero initial size
    (void)d_ptr_array_new(0,
                          &arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_zero_size",
                               arr != NULL,
                               "Should create array with zero initial size");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_zero_count",
                                   arr->count == 0,
                                   "New array count should be 0");

        d_ptr_array_free(arr);
    }

    // test 2: creation with positive initial size
    (void)d_ptr_array_new(10,
                          &arr);
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "new_positive_size",
                         arr != NULL,
                         "Should create array with positive initial size");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "new_positive_count_zero",
                      arr->count == 0,
                      "New array count should still be 0 (capacity != count)");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_elements_allocated",
                                   arr->elements != NULL,
                                   "Elements array should be allocated");

        d_ptr_array_free(arr);
    }

    // test 3: creation with large initial size
    (void)d_ptr_array_new(1000,
                          &arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_large_size",
                               arr != NULL,
                               "Should create array with large initial size");

    if (arr)
    {
        d_ptr_array_free(arr);
    }

    return result;
}

/*
d_tests_ptr_array_new_default_size
  Tests the d_ptr_array_new_default_size function.
  Tests the following:
  - creation with default capacity
  - array structure is properly initialized
*/
bool
d_tests_ptr_array_new_default_size(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_array_new_default_size");

    bool result = true;

    struct dj_ptr_array* arr = NULL;

    // test 1: creation with default capacity
    (void)d_ptr_array_new_default_size(&arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_default_size",
                               arr != NULL,
                               "Should create array with default capacity");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_default_count",
                                   arr->count == 0,
                                   "New array count should be 0");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_default_elements",
                                   arr->elements != NULL,
                                   "Elements array should be allocated");

        d_ptr_array_free(arr);
    }

    return result;
}

/*
d_tests_ptr_array_new_from_arr
  Tests the d_ptr_array_new_from_arr function.
  Tests the following:
  - NULL source with count > 0 returns NULL
  - NULL source with count == 0 returns valid empty array
  - valid source array is copied correctly
  - element pointers are preserved (shallow copy)
*/
bool
d_tests_ptr_array_new_from_arr(
    struct dj_test_suite* _suite
)
{
    int         values[3] = {0};
    const void* source[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_from_arr");

    bool result = true;

    // initialize test values
    values[0] = 100;
    values[1] = 200;
    values[2] = 300;
    source[0] = &values[0];
    source[1] = &values[1];
    source[2] = &values[2];

    struct dj_ptr_array* arr = NULL;

    // test 1: NULL source with count > 0 returns NULL
    (void)d_ptr_array_new_from_arr(NULL,
                                   5,
                                   &arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_from_arr_null_source_nonzero",
                               arr == NULL,
                               "NULL source with count > 0 should return NULL");

    // test 2: NULL source with count == 0 returns valid array
    (void)d_ptr_array_new_from_arr(NULL,
                                   0,
                                   &arr);
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "new_from_arr_null_source_zero",
                  arr != NULL,
                  "NULL source with count == 0 should return valid array");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_arr_null_empty",
                                   arr->count == 0,
                                   "Array should be empty");

        d_ptr_array_free(arr);
    }

    // test 3: valid source array is copied correctly
    (void)d_ptr_array_new_from_arr(source,
                                   3,
                                   &arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_from_arr_valid",
                               arr != NULL,
                               "Should create array from valid source");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_arr_count",
                                   arr->count == 3,
                                   "Array should have 3 elements");

        // test 4: element pointers are preserved (shallow copy)
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "new_from_arr_pointers",
                             ( (arr->elements[0] == source[0])  &&
                               (arr->elements[1] == source[1])  &&
                               (arr->elements[2] == source[2]) ),
                             "Element pointers should match source pointers");

        // verify values through pointers
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_arr_values",
                                   ( (*(int*)arr->elements[0] == 100)  &&
                                     (*(int*)arr->elements[1] == 200)  &&
                                     (*(int*)arr->elements[2] == 300) ),
                                   "Values through pointers should be correct");

        d_ptr_array_free(arr);
    }

    return result;
}

/*
d_tests_ptr_array_new_from_args
  Tests the d_ptr_array_new_from_args function.
  Tests the following:
  - creation with zero arguments
  - creation with multiple arguments
  - element pointers are correctly stored
*/
bool
d_tests_ptr_array_new_from_args(
    struct dj_test_suite* _suite
)
{
    int values[4] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_from_args");

    bool result = true;

    // initialize test values
    values[0] = 10;
    values[1] = 20;
    values[2] = 30;
    values[3] = 40;

    struct dj_ptr_array* arr = NULL;

    // test 1: creation with zero arguments
    (void)d_ptr_array_new_from_args(0,
                                    &arr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_from_args_zero",
                               arr != NULL,
                               "Should create array with zero arguments");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_args_zero_count",
                                   arr->count == 0,
                                   "Array should be empty");

        d_ptr_array_free(arr);
    }

    // test 2: creation with multiple arguments
    (void)d_ptr_array_new_from_args(4,
                                    &arr,
                                    &values[0],
                                    &values[1],
                                    &values[2],
                                    &values[3]);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_from_args_multiple",
                               arr != NULL,
                               "Should create array with multiple arguments");

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_args_count",
                                   arr->count == 4,
                                   "Array should have 4 elements");

        // test 3: element pointers are correctly stored
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "new_from_args_pointers",
                             ( (arr->elements[0] == &values[0])  &&
                               (arr->elements[1] == &values[1])  &&
                               (arr->elements[2] == &values[2])  &&
                               (arr->elements[3] == &values[3]) ),
                             "Element pointers should match argument pointers");

        // verify values
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_from_args_values",
                                   ( (*(int*)arr->elements[0] == 10)  &&
                                     (*(int*)arr->elements[1] == 20)  &&
                                     (*(int*)arr->elements[2] == 30)  &&
                                     (*(int*)arr->elements[3] == 40) ),
                                   "Values should be correct");

        d_ptr_array_free(arr);
    }

    return result;
}

/*
d_tests_ptr_array_new_copy
  Tests the d_ptr_array_new_copy function.
  Tests the following:
  - NULL input returns NULL
  - valid input creates a proper copy
  - copy has same count as original
  - copy has same element pointers (shallow copy)
*/
bool
d_tests_ptr_array_new_copy(
    struct dj_test_suite* _suite
)
{
    int values[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_copy");

    bool result = true;

    // initialize test values
    values[0] = 111;
    values[1] = 222;
    values[2] = 333;

    struct dj_ptr_array* copy = NULL;

    // test 1: NULL input returns NULL
    (void)d_ptr_array_new_copy(NULL,
                               &copy);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_copy_null",
                               copy == NULL,
                               "NULL input should return NULL");

    struct dj_ptr_array* original = NULL;

    // test 2: valid input creates a proper copy
    (void)d_ptr_array_new_from_args(3,
                                    &original,
                                    &values[0],
                                    &values[1],
                                    &values[2]);

    if (original)
    {
        (void)d_ptr_array_new_copy(original,
                                   &copy);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_copy_valid",
                                   copy != NULL,
                                   "Should create copy from valid original");

        if (copy)
        {
            // test 3: copy has same count as original
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_copy_count",
                                       copy->count == original->count,
                                       "Copy count should match original");

            // test 4: copy has same element pointers (shallow copy)
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "new_copy_pointers",
                          ( (copy->elements[0] == original->elements[0])  &&
                            (copy->elements[1] == original->elements[1])  &&
                            (copy->elements[2] == original->elements[2]) ),
                          "Copy should have same element pointers");

            // verify arrays are independent
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "new_copy_independent",
                                 copy->elements != original->elements,
                                 "Copy elements array should be independent");

            d_ptr_array_free(copy);
        }

        d_ptr_array_free(original);
    }

    return result;
}

/*
d_tests_ptr_array_new_merge
  Tests the d_ptr_array_new_merge function.
  Tests the following:
  - merge with zero count returns empty array
  - merge with single array
  - merge with multiple arrays
  - merge with NULL array in list (should be skipped)
*/
bool
d_tests_ptr_array_new_merge(
    struct dj_test_suite* _suite
)
{
    int values1[2] = {0};
    int values2[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_merge");

    bool result = true;

    // initialize test values
    values1[0] = 10;
    values1[1] = 20;
    values2[0] = 30;
    values2[1] = 40;
    values2[2] = 50;

    struct dj_ptr_array* merged = NULL;

    // test 1: merge with zero count returns empty array
    (void)d_ptr_array_new_merge(0,
                                &merged);
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "new_merge_zero",
                         merged != NULL,
                         "Merge with zero count should return valid array");

    if (merged)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_merge_zero_empty",
                                   merged->count == 0,
                                   "Merged array should be empty");

        d_ptr_array_free(merged);
    }

    struct dj_ptr_array* arr1 = NULL;

    // create test arrays
    (void)d_ptr_array_new_from_args(2,
                                    &arr1,
                                    &values1[0],
                                    &values1[1]);

    struct dj_ptr_array* arr2 = NULL;

    (void)d_ptr_array_new_from_args(3,
                                    &arr2,
                                    &values2[0],
                                    &values2[1],
                                    &values2[2]);

    if ( (arr1) &&
         (arr2) )
    {
        // test 2: merge with single array
        (void)d_ptr_array_new_merge(1,
                                    &merged,
                                    arr1);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_merge_single",
                                   merged != NULL,
                                   "Should merge single array");

        if (merged)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_merge_single_count",
                                       merged->count == 2,
                                       "Merged array should have 2 elements");

            d_ptr_array_free(merged);
        }

        // test 3: merge with multiple arrays
        (void)d_ptr_array_new_merge(2,
                                    &merged,
                                    arr1,
                                    arr2);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_merge_multiple",
                                   merged != NULL,
                                   "Should merge multiple arrays");

        if (merged)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_merge_multiple_count",
                                       merged->count == 5,
                                       "Merged array should have 5 elements");

            // verify order: arr1 elements first, then arr2
            result &=
                D_TEST_CHECK_MSG(_suite,
                                 "new_merge_order",
                                 ( (merged->elements[0] == &values1[0])  &&
                                   (merged->elements[1] == &values1[1])  &&
                                   (merged->elements[2] == &values2[0])  &&
                                   (merged->elements[3] == &values2[1])  &&
                                   (merged->elements[4] == &values2[2]) ),
                                 "Merged elements should be in correct order");

            d_ptr_array_free(merged);
        }

        // test 4: merge with NULL array in list (should be skipped)
        (void)d_ptr_array_new_merge(3,
                                    &merged,
                                    arr1,
                                    NULL,
                                    arr2);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_merge_with_null",
                                   merged != NULL,
                                   "Should merge arrays with NULL in list");

        if (merged)
        {
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "new_merge_with_null_count",
                          merged->count == 5,
                          "Merged array should skip NULL and have 5 elements");

            d_ptr_array_free(merged);
        }
    }

    // cleanup
    if (arr1)
    {
        d_ptr_array_free(arr1);
    }

    if (arr2)
    {
        d_ptr_array_free(arr2);
    }

    return result;
}

/*
d_tests_ptr_array_new_slice
  Tests the d_ptr_array_new_slice function.
  Tests the following:
  - NULL input returns NULL
  - valid positive start index
  - valid negative start index
  - out-of-bounds start index
  - start at end returns empty array
*/
bool
d_tests_ptr_array_new_slice(
    struct dj_test_suite* _suite
)
{
    int values[5] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_slice");

    bool result = true;

    // initialize test values
    values[0] = 1;
    values[1] = 2;
    values[2] = 3;
    values[3] = 4;
    values[4] = 5;

    struct dj_ptr_array* slice = NULL;

    // test 1: NULL input returns NULL
    (void)d_ptr_array_new_slice(NULL,
                                0,
                                &slice);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_slice_null",
                               slice == NULL,
                               "NULL input should return NULL");

    struct dj_ptr_array* original = NULL;

    // create test array
    (void)d_ptr_array_new_from_args(5,
                                    &original,
                                    &values[0],
                                    &values[1],
                                    &values[2],
                                    &values[3],
                                    &values[4]);

    if (original)
    {
        // test 2: valid positive start index
        (void)d_ptr_array_new_slice(original,
                                    2,
                                    &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_positive",
                                   slice != NULL,
                                   "Should create slice with positive start");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_positive_count",
                                       slice->count == 3,
                                       "Slice should have 3 elements");

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "new_slice_positive_elements",
                          ( (slice->elements[0] == &values[2])  &&
                            (slice->elements[1] == &values[3])  &&
                            (slice->elements[2] == &values[4]) ),
                          "Slice should contain elements from index 2 onwards");

            d_ptr_array_free(slice);
        }

        // test 3: valid negative start index
        (void)d_ptr_array_new_slice(original,
                                    -2,
                                    &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_negative",
                                   slice != NULL,
                                   "Should create slice with negative start");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_negative_count",
                                       slice->count == 2,
                                       "Slice should have 2 elements (last 2)");

            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_negative_elements",
                                       ( (slice->elements[0] == &values[3]) &&
                                         (slice->elements[1] == &values[4]) ),
                                       "Slice should contain last 2 elements");

            d_ptr_array_free(slice);
        }

        // test 4: start at 0 returns full copy
        (void)d_ptr_array_new_slice(original,
                                    0,
                                    &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_from_start",
                                   ( (slice != NULL) &&
                                     (slice->count == 5) ),
                                   "Slice from 0 should have all elements");

        if (slice)
        {
            d_ptr_array_free(slice);
        }

        d_ptr_array_free(original);
    }

    return result;
}

/*
d_tests_ptr_array_new_slice_through
  Tests the d_ptr_array_new_slice_through function.
  Tests the following:
  - NULL input returns NULL
  - valid positive range
  - valid negative range
  - mixed positive and negative indices
  - single element range
  - invalid range (end before start)
*/
bool
d_tests_ptr_array_new_slice_through(
    struct dj_test_suite* _suite
)
{
    int values[5] = {0};

    d_test_suite_test(_suite,
                      "ptr_array_new_slice_through");

    bool result = true;

    // initialize test values
    values[0] = 10;
    values[1] = 20;
    values[2] = 30;
    values[3] = 40;
    values[4] = 50;

    struct dj_ptr_array* slice = NULL;

    // test 1: NULL input returns NULL
    (void)d_ptr_array_new_slice_through(NULL,
                                        0,
                                        2,
                                        &slice);
    result &= D_TEST_CHECK_MSG(_suite,
                               "new_slice_range_null",
                               slice == NULL,
                               "NULL input should return NULL");

    struct dj_ptr_array* original = NULL;

    // create test array
    (void)d_ptr_array_new_from_args(5,
                                    &original,
                                    &values[0],
                                    &values[1],
                                    &values[2],
                                    &values[3],
                                    &values[4]);

    if (original)
    {
        // test 2: valid positive range
        (void)d_ptr_array_new_slice_through(original,
                                            1,
                                            3,
                                            &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_range_positive",
                                   slice != NULL,
                                   "Should create slice with positive range");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "new_slice_range_positive_count",
                          slice->count == 3,
                          "Slice should have 3 elements (indices 1, 2, 3)");

            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_range_positive_elements",
                                       ( (slice->elements[0] == &values[1])  &&
                                         (slice->elements[1] == &values[2])  &&
                                         (slice->elements[2] == &values[3]) ),
                                       "Slice should contain elements 1-3");

            d_ptr_array_free(slice);
        }

        // test 3: valid negative range
        (void)d_ptr_array_new_slice_through(original,
                                            -3,
                                            -1,
                                            &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_range_negative",
                                   slice != NULL,
                                   "Should create slice with negative range");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_range_negative_count",
                                       slice->count == 3,
                                       "Slice should have 3 elements (last 3)");

            result &= D_TEST_CHECK_MSG(_suite,
                                       "new_slice_range_negative_elements",
                                       ( (slice->elements[0] == &values[2])  &&
                                         (slice->elements[1] == &values[3])  &&
                                         (slice->elements[2] == &values[4]) ),
                                       "Slice should contain last 3 elements");

            d_ptr_array_free(slice);
        }

        // test 4: mixed positive and negative indices
        (void)d_ptr_array_new_slice_through(original,
                                            1,
                                            -1,
                                            &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_range_mixed",
                                   slice != NULL,
                                   "Should create slice with mixed indices");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "new_slice_range_mixed_count",
                          slice->count == 4,
                          "Slice from index 1 to -1 should have 4 elements");

            d_ptr_array_free(slice);
        }

        // test 5: single element range
        (void)d_ptr_array_new_slice_through(original,
                                            2,
                                            2,
                                            &slice);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "new_slice_range_single",
                                   slice != NULL,
                                   "Should create single-element slice");

        if (slice)
        {
            result &= D_TEST_CHECK_MSG(
                _suite,
                "new_slice_range_single_element",
                ( (slice->count == 1) &&
                  (slice->elements[0] == &values[2]) ),
                "Single-element slice should have element at index 2");

            d_ptr_array_free(slice);
        }

        d_ptr_array_free(original);
    }

    return result;
}

/*
d_tests_ptr_array_constructor_all
  Aggregation function that runs all constructor tests.
*/
bool
d_tests_ptr_array_constructor_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_array_constructor_all");

    bool result = true;

    result &= d_tests_ptr_array_new(_suite);
    result &= d_tests_ptr_array_new_default_size(_suite);
    result &= d_tests_ptr_array_new_from_arr(_suite);
    result &= d_tests_ptr_array_new_from_args(_suite);
    result &= d_tests_ptr_array_new_copy(_suite);
    result &= d_tests_ptr_array_new_merge(_suite);
    result &= d_tests_ptr_array_new_slice(_suite);
    result &= d_tests_ptr_array_new_slice_through(_suite);

    return result;
}
