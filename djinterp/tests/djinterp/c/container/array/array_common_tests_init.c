/*******************************************************************************
* djinterp [container]                                 array_common_tests_init.c
*
*   Unit tests for `array_common.h` initialization functions.
*   Part of the array_common suite, on DTest's C face.
*
*   This file tests the following initialization functions:
*   - d_array_common_init_sized
*   - d_array_common_init_from_array
*   - d_array_common_init_from_args
*   - d_array_common_init_copy
*   - d_array_common_init_copy_through_reverse
*   - d_array_common_init_copy_through
*   - d_array_common_init_copy_through_reverse
*   - d_array_common_init_fill
*   - d_array_common_init_slice
*   - d_array_common_init_slice_reverse
*   - d_array_common_init_slice_through
*   - d_array_common_init_slice_through_reverse
*
*   Each test function covers:
*   - Normal operation with valid inputs
*   - Edge cases (zero size, empty arrays, boundary conditions)
*   - Invalid input handling (NULL pointers, invalid parameters)
*   - dj_index negative indexing support where applicable
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/array_common_tests_init.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.25
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stdio.h>   // printf
#include <stdlib.h>  // free
// djinterp
#include "./array_common_tests.h"  // D_TEST_AC_LARGE_ALLOCATION
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


//==============================================================================
// 1.  INITIALIZATION FUNCTION TESTS
//==============================================================================

/**
 * @brief Part 1 of d_tests_array_common_init_sized.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 1: Initialize with zero size
 *   - Test 2: Initialize with valid size using integers
 *   - cleanup
 *   - Test 3: Initialize with different element size (double)
 *   - cleanup
 */
static
bool
d_internal_tests_array_common_init_sized_part1(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Initialize with zero size
    //   Expected: success with NULL elements and count = 0
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_sized(&elements,
                                                           &count,
                                                           sizeof(int),
                                                           0));

    test_result &= D_TEST_CHECK_MSG(
        _suite,
        "zero size initialization returns NULL elements and count = 0",
        ( (result == true)    &&
          (elements == NULL)  &&
          (count == 0) ),
        "failed to handle zero size correctly");

    //=========================================================================
    // test 2: Initialize with valid size using integers
    //   Expected: success with non-NULL elements and count = 0 (empty array)
    //   Note: count starts at 0 because no elements are added yet, only space
    //   is allocated
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_sized(&elements,
                                                      &count,
                                                      sizeof(int),
                                                      10));

    test_result &= D_TEST_CHECK_MSG(
        _suite,
        "valid size allocates memory with count initialized to 0",
        ( (result == true)    &&
          (elements != NULL)  &&
          (count == 0) ),
        "failed to allocate memory for valid size");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 3: Initialize with different element size (double)
    //   Expected: success with proper allocation for larger element size
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_sized(&elements,
                                                      &count,
                                                      sizeof(double),
                                                      5));

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "different element sizes (double) are handled correctly",
                       ( (result == true)    &&
                         (elements != NULL)  &&
                         (count == 0) ),
                       "failed with different element size (double)");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/**
 * @brief Part 2 of d_tests_array_common_init_sized.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 4: Initialize with large allocation
 *   - cleanup
 *   - Test 5: Initialize with size of 1
 *   - cleanup
 */
static
bool
d_internal_tests_array_common_init_sized_part2(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 4: Initialize with large allocation
    //   Expected: success with large memory block
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_sized(&elements,
                                                 &count,
                                                 sizeof(char),
                                                 D_TEST_AC_LARGE_ALLOCATION));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "large allocations are handled correctly",
                                    ( (result == true)    &&
                                      (elements != NULL)  &&
                                      (count == 0) ),
                                    "failed with large allocation");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 5: Initialize with size of 1
    //   Expected: success with minimal allocation
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_sized(&elements,
                                                      &count,
                                                      sizeof(int),
                                                      1));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "size of 1 allocates correctly",
                                    ( (result == true)    &&
                                      (elements != NULL)  &&
                                      (count == 0) ),
                                    "failed with size of 1");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_sized
  Tests the `d_array_common_init_sized` function which allocates and
  initializes an elements array with a given size.
  Tests the following:
  - zero size allocation handling (should succeed with NULL elements)
  - valid size memory allocation
  - different element sizes (int, double, char)
  - proper count initialization (starts at 0, not size)
  - large allocation handling
*/
bool
d_tests_array_common_init_sized(
    struct dj_test_suite* _suite
)
{

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_sized");

    bool test_result = true;
    test_result &= d_internal_tests_array_common_init_sized_part1(_suite);
    test_result &= d_internal_tests_array_common_init_sized_part2(_suite);

    return test_result;
}

/*
d_tests_array_common_init_from_array
  Tests the `d_array_common_init_from_array` function.
  Tests the following:
  - copying from valid source array
  - handling zero count (should succeed with NULL)
  - handling NULL source (should succeed with NULL)
  - proper memory allocation and element copying
  - data integrity after copy
*/
bool
d_tests_array_common_init_from_array(
    struct dj_test_suite* _suite
)
{
    const int source[] = { 1, 2, 3, 4, 5 };

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_from_array");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Initialize from valid array
    //   Expected: elements copied correctly, count matches source_count
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_from_array(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5));

    int* int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "copies from source array correctly with proper count",
                         ( (result == true)        &&
                           (elements != NULL)      &&
                           (count == 5)            &&
                           (int_elements[0] == 1)  &&
                           (int_elements[2] == 3)  &&
                           (int_elements[4] == 5) ),
                         "failed to copy from source array");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Initialize with zero count
    //   Expected: success with NULL elements and count = 0
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_from_array(&elements,
                                                           &count,
                                                           sizeof(int),
                                                           source,
                                                           0));

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "zero count returns NULL elements correctly",
                         ( (result == true)    &&
                           (elements == NULL)  &&
                           (count == 0) ),
                         "failed with zero count");

    //=========================================================================
    // test 3: Initialize with NULL source
    //   Expected: success with NULL elements and count = 0
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_from_array(&elements,
                                                           &count,
                                                           sizeof(int),
                                                           NULL,
                                                           5));

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "NULL source returns NULL elements correctly",
                         ( (result == true)    &&
                           (elements == NULL)  &&
                           (count == 0) ),
                         "failed with NULL source");

    //=========================================================================
    // test 4: Verify full data integrity (all elements)
    //   Expected: all source elements copied in correct order
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_from_array(&elements,
                                                           &count,
                                                           sizeof(int),
                                                           source,
                                                           5));

    int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "all elements copied with correct values and order",
                         ( (result == true)    &&
                           (elements != NULL)  &&
                           (d_test_verify_array_contents(int_elements,
                                                         5,
                                                         source)) ),
                         "data integrity check failed");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/**
 * @brief Part 1 of d_tests_array_common_init_from_args.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 1: Initialize from valid arguments (3 ints)
 *   - cleanup
 *   - Test 2: Initialize with zero arguments
 *   - Test 3: Initialize with single argument
 *   - cleanup
 */
static
bool
d_internal_tests_array_common_init_from_args_part1(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Initialize from valid arguments (3 ints)
    //   Expected: elements populated from variadic args
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_test_init_from_args_wrapper(&elements,
                                                &count,
                                                sizeof(int),
                                                3,
                                                10,
                                                20,
                                                30);

    int* int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "initializes from variadic arguments correctly",
                         ( (result == true)         &&
                           (elements != NULL)       &&
                           (count == 3)             &&
                           (int_elements[0] == 10)  &&
                           (int_elements[1] == 20)  &&
                           (int_elements[2] == 30) ),
                         "failed to initialize from variadic arguments");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Initialize with zero arguments
    //   Expected: success with NULL elements and count = 0
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_test_init_from_args_wrapper(&elements,
                                           &count,
                                           sizeof(int),
                                           0);

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "zero arguments returns NULL elements correctly",
                         ( (result == true)    &&
                           (elements == NULL)  &&
                           (count == 0) ),
                         "failed with zero arguments");

    //=========================================================================
    // test 3: Initialize with single argument
    //   Expected: single element array created
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_test_init_from_args_wrapper(&elements,
                                           &count,
                                           sizeof(int),
                                           1,
                                           42);

    int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "single argument creates single-element array",
                         ( (result == true)    &&
                           (elements != NULL)  &&
                           (count == 1)        &&
                           (int_elements[0] == 42) ),
                         "failed with single argument");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/**
 * @brief Part 2 of d_tests_array_common_init_from_args.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 4: Initialize with multiple arguments (5 ints)
 *   - cleanup
 */
static
bool
d_internal_tests_array_common_init_from_args_part2(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 4: Initialize with multiple arguments (5 ints)
    //   Expected: all elements populated correctly
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_test_init_from_args_wrapper(&elements,
                                                &count,
                                                sizeof(int),
                                                5,
                                                100,
                                                200,
                                                300,
                                                400,
                                                500);

    int* int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "multiple arguments populate all elements",
                                    ( (result == true)          &&
                                      (elements != NULL)        &&
                                      (count == 5)              &&
                                      (int_elements[0] == 100)  &&
                                      (int_elements[4] == 500) ),
                                    "failed with multiple arguments");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_from_args
  Tests the `d_array_common_init_from_args` function.
  Tests the following:
  - initialization from variadic arguments
  - handling zero argument count
  - proper memory allocation and element setting
  - different number of arguments
*/
bool
d_tests_array_common_init_from_args(
    struct dj_test_suite* _suite
)
{

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_from_args");

    bool test_result = true;
    test_result &= d_internal_tests_array_common_init_from_args_part1(_suite);
    test_result &= d_internal_tests_array_common_init_from_args_part2(_suite);

    return test_result;
}

/*
d_tests_array_common_init_copy
  Tests the `d_array_common_init_copy` function.
  Tests the following:
  - copying initialization from source data
  - verification that it works as alias to init_from_array
  - data integrity after copy
*/
bool
d_tests_array_common_init_copy(
    struct dj_test_suite* _suite
)
{
    const int source[] = { 100, 200, 300 };

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_copy");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Copy initialization from valid source
    //   Expected: all elements copied correctly
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_copy(&elements,
                                                          &count,
                                                          sizeof(int),
                                                          source,
                                                          3));

    int* int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "performs copy initialization correctly",
                                    ( (result == true)          &&
                                      (elements != NULL)        &&
                                      (count == 3)              &&
                                      (int_elements[0] == 100)  &&
                                      (int_elements[1] == 200)  &&
                                      (int_elements[2] == 300) ),
                                    "failed to perform copy initialization");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Verify full data integrity matches init_from_array behavior
    //   Expected: identical behavior to init_from_array
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_copy(&elements,
                                                     &count,
                                                     sizeof(int),
                                                     source,
                                                     3));

    int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "data integrity matches init_from_array behavior",
                         ( (result == true) &&
                           (d_test_verify_array_contents(int_elements,
                                                         3,
                                                         source)) ),
                         "data integrity verification failed");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_copy_through_reverse_full
  Tests the `d_array_common_init_copy_through_reverse` function.
  Tests the following:
  - copying elements in reverse order with positive indices
  - copying elements in reverse order with negative indices
  - proper dj_index validation and conversion
  - invalid index handling (start > end, out of bounds)
  - NULL source handling
*/
bool
d_tests_array_common_init_copy_through_reverse_full(
    struct dj_test_suite* _suite
)
{
    const int source[] = { 1, 2, 3, 4, 5 };

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_copy_through_reverse_full");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Copy reverse with positive indices (1 to 3)
    //   Source indices 1-3: [2, 3, 4] -> reversed: [4, 3, 2]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                1,
                                                                3));

    int* int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "copies range in reverse with positive indices",
                         ( (result == true)        &&
                           (elements != NULL)      &&
                           (count == 3)            &&
                           (int_elements[0] == 4)  &&
                           (int_elements[1] == 3)  &&
                           (int_elements[2] == 2) ),
                         "failed with positive indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Copy reverse with negative indices (-3 to -1)
    //   Converts to indices 2-4: [3, 4, 5] -> reversed: [5, 4, 3]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                -3,
                                                                -1));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative indices correctly",
                                    ( (result == true)        &&
                                      (elements != NULL)      &&
                                      (count == 3)            &&
                                      (int_elements[0] == 5)  &&
                                      (int_elements[1] == 4)  &&
                                      (int_elements[2] == 3) ),
                                    "failed with negative indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 3: Invalid indices (start > end after conversion)
    //   Expected: failure with NULL elements and count = 0
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                3,
                                                                1));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "rejects invalid range (start > end)",
                                    ( (result == false)   &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed to reject invalid range");

    //=========================================================================
    // test 4: Out-of-bounds indices
    //   Expected: failure with NULL elements
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                0,
                                                                10));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "rejects out-of-bounds indices",
                                    ( (result == false)   &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed to reject out-of-bounds indices");

    //=========================================================================
    // test 5: NULL source
    //   Expected: failure with NULL elements
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                NULL,
                                                                5,
                                                                0,
                                                                2));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles NULL source correctly",
                                    ( (result == false)   &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed with NULL source");

    //=========================================================================
    // test 6: Full array reverse (0 to 4)
    //   [1, 2, 3, 4, 5] -> [5, 4, 3, 2, 1]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                0,
                                                                4));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "reverses full array correctly",
                                    ( (result == true)        &&
                                      (elements != NULL)      &&
                                      (count == 5)            &&
                                      (int_elements[0] == 5)  &&
                                      (int_elements[4] == 1) ),
                                    "failed to reverse full array");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_copy_through
  Tests the `d_array_common_init_copy_through` function.
  Tests the following:
  - copying a range with positive indices
  - copying a range with negative indices
  - proper dj_index validation and conversion
  - invalid index handling
*/
bool
d_tests_array_common_init_copy_through(
    struct dj_test_suite* _suite
)
{
    const int source[] = { 10, 20, 30, 40, 50 };

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_copy_through");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Copy range with positive indices (1 to 3) -> [20, 30, 40]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_copy_through(&elements,
                                                                  &count,
                                                                  sizeof(int),
                                                                  source,
                                                                  5,
                                                                  1,
                                                                  3));

    int* int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "copies range with positive indices",
                                    ( (result == true)         &&
                                      (elements != NULL)       &&
                                      (count == 3)             &&
                                      (int_elements[0] == 20)  &&
                                      (int_elements[1] == 30)  &&
                                      (int_elements[2] == 40) ),
                                    "failed with positive indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Copy range with negative indices (-2 to -1) -> [40, 50]
    //   -2 converts to index 3, -1 converts to index 4
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_copy_through(&elements,
                                                             &count,
                                                             sizeof(int),
                                                             source,
                                                             5,
                                                             -2,
                                                             -1));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative indices correctly",
                                    ( (result == true)         &&
                                      (elements != NULL)       &&
                                      (count == 2)             &&
                                      (int_elements[0] == 40)  &&
                                      (int_elements[1] == 50) ),
                                    "failed with negative indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 3: Invalid range (start > end)
    //   Expected: failure
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_copy_through(&elements,
                                                             &count,
                                                             sizeof(int),
                                                             source,
                                                             5,
                                                             4,
                                                             1));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "rejects invalid range (start > end)",
                                    ( (result == false)   &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed to reject invalid range");

    //=========================================================================
    // test 4: Single element range (2 to 2) -> [30]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_copy_through(&elements,
                                                             &count,
                                                             sizeof(int),
                                                             source,
                                                             5,
                                                             2,
                                                             2));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles single element range correctly",
                                    ( (result == true)    &&
                                      (elements != NULL)  &&
                                      (count == 1)        &&
                                      (int_elements[0] == 30) ),
                                    "failed with single element range");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 5: Mixed positive/negative indices (1 to -2)
    //   1 stays as 1, -2 converts to 3 -> [20, 30, 40]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_copy_through(&elements,
                                                             &count,
                                                             sizeof(int),
                                                             source,
                                                             5,
                                                             1,
                                                             -2));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles mixed positive/negative indices",
                                    ( (result == true)         &&
                                      (elements != NULL)       &&
                                      (count == 3)             &&
                                      (int_elements[0] == 20)  &&
                                      (int_elements[2] == 40) ),
                                    "failed with mixed indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_copy_through_reverse
  Tests the `d_array_common_init_copy_through_reverse` function.
  Tests the following:
  - copying a range in reverse with positive indices
  - copying a range in reverse with negative indices
  - verification as alias to init_copy_reverse
*/
bool
d_tests_array_common_init_copy_through_reverse(
    struct dj_test_suite* _suite
)
{
    const int source[] = { 10, 20, 30, 40, 50 };

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_copy_through_reverse");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    //=========================================================================
    // test 1: Copy range reverse with positive indices (1 to 3)
    //   [20, 30, 40] reversed -> [40, 30, 20]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                1,
                                                                3));

    int* int_elements = (int*)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "copies range in reverse with positive indices",
                         ( (result == true)         &&
                           (elements != NULL)       &&
                           (count == 3)             &&
                           (int_elements[0] == 40)  &&
                           (int_elements[1] == 30)  &&
                           (int_elements[2] == 20) ),
                         "failed with positive indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Copy range reverse with negative indices (-3 to -1)
    //   Indices 2-4: [30, 40, 50] reversed -> [50, 40, 30]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_copy_through_reverse(&elements,
                                                                &count,
                                                                sizeof(int),
                                                                source,
                                                                5,
                                                                -3,
                                                                -1));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative indices correctly",
                                    ( (result == true)         &&
                                      (elements != NULL)       &&
                                      (count == 3)             &&
                                      (int_elements[0] == 50)  &&
                                      (int_elements[1] == 40)  &&
                                      (int_elements[2] == 30) ),
                                    "failed with negative indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/**
 * @brief Part 1 of d_tests_array_common_init_fill.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 1: Fill with valid value
 *   - cleanup
 *   - Test 2: Fill with zero size
 *   - Test 3: Fill with NULL value
 */
static
bool
d_internal_tests_array_common_init_fill_part1(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;
    int    fill_value  = 42;

    //=========================================================================
    // test 1: Fill with valid value
    //   Expected: all elements set to fill_value
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_fill(&elements,
                                                          &count,
                                                          sizeof(int),
                                                          5,
                                                          &fill_value));

    int* int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "fills array with specified value",
                                    ( (result == true)         &&
                                      (elements != NULL)       &&
                                      (count == 5)             &&
                                      (int_elements[0] == 42)  &&
                                      (int_elements[2] == 42)  &&
                                      (int_elements[4] == 42) ),
                                    "failed to fill array");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Fill with zero size
    //   Expected: success with NULL elements and count = 0
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_fill(&elements,
                                                     &count,
                                                     sizeof(int),
                                                     0,
                                                     &fill_value));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles zero size correctly",
                                    ( (result == true)    &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed with zero size");

    //=========================================================================
    // test 3: Fill with NULL value
    //   Expected: failure
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_fill(&elements,
                                                     &count,
                                                     sizeof(int),
                                                     5,
                                                     NULL));

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles NULL value correctly",
                                    ( (result == false)   &&
                                      (elements == NULL)  &&
                                      (count == 0) ),
                                    "failed with NULL value");

    return test_result;
}

/**
 * @brief Part 2 of d_tests_array_common_init_fill.
 *
 * @param[in,out] _suite  the suite the checks are recorded in.
 * @return true if every check of the part passed.
 *
 * The test runs its parts in order, so that no function body is over
 * 100 lines. A part declares its own locals: no value crosses from one
 * part to the next.
 *
 * Sections:
 *   - Test 4: Fill with different value (negative number)
 *   - cleanup
 *   - Test 5: Fill single element
 *   - cleanup
 */
static
bool
d_internal_tests_array_common_init_fill_part2(
    struct dj_test_suite* _suite
)
{
    bool   test_result = true;
    size_t count       = SIZE_MAX;
    int    fill_value  = 42;

    //=========================================================================
    // test 4: Fill with different value (negative number)
    //=========================================================================
    count      = SIZE_MAX;
    fill_value = -999;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_fill(&elements,
                                                          &count,
                                                          sizeof(int),
                                                          3,
                                                          &fill_value));

    int* int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "fills with negative value correctly",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 3)               &&
                                      (int_elements[0] == -999)  &&
                                      (int_elements[1] == -999)  &&
                                      (int_elements[2] == -999) ),
                                    "failed with negative fill value");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 5: Fill single element
    //=========================================================================
    elements   = NULL;
    count      = SIZE_MAX;
    fill_value = 777;

    result = d_container_ok(d_array_common_init_fill(&elements,
                                                     &count,
                                                     sizeof(int),
                                                     1,
                                                     &fill_value));

    int_elements = (int*)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles single element fill",
                                    ( (result == true)    &&
                                      (elements != NULL)  &&
                                      (count == 1)        &&
                                      (int_elements[0] == 777) ),
                                    "failed with single element fill");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_fill
  Tests the `d_array_common_init_fill` function.
  Tests the following:
  - filling array with a single value
  - handling zero size
  - handling NULL value
  - different fill values
*/
bool
d_tests_array_common_init_fill(
    struct dj_test_suite* _suite
)
{

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_fill");

    bool test_result = true;
    test_result &= d_internal_tests_array_common_init_fill_part1(_suite);
    test_result &= d_internal_tests_array_common_init_fill_part2(_suite);

    return test_result;
}

/*
d_tests_array_common_init_slice
  Tests the `d_array_common_init_slice` function.
  Tests the following:
  - slicing from a starting index to end
  - positive index support
  - negative index support
  - invalid parameter handling
  Note: This function operates on arrays of pointers (void**).
*/
bool
d_tests_array_common_init_slice(
    struct dj_test_suite* _suite
)
{
    void* ptr_arr[5] = {0};

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_slice");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    // setup pointer array for testing
    int val1 = 10;
    int val2 = 20;
    int val3 = 30;
    int val4 = 40;
    int val5 = 50;

    ptr_arr[0] = &val1;
    ptr_arr[1] = &val2;
    ptr_arr[2] = &val3;
    ptr_arr[3] = &val4;
    ptr_arr[4] = &val5;

    // the slices take the address of the elements pointer, as array.c
    // passes &array->elements
    const void* source = (const void*)ptr_arr;

    //=========================================================================
    // test 1: Slice from index 2 to end -> [&val3, &val4, &val5]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result = d_container_ok(d_array_common_init_slice(&elements,
                                                           &count,
                                                           sizeof(void*),
                                                           &source,
                                                           5,
                                                           2));

    void** result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slices from positive index to end",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 3)               &&
                                      (result_ptrs[0] == &val3)  &&
                                      (result_ptrs[1] == &val4)  &&
                                      (result_ptrs[2] == &val5) ),
                                    "failed with positive start index");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Slice from negative index -2 to end -> [&val4, &val5]
    //   -2 converts to index 3
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_slice(&elements,
                                                      &count,
                                                      sizeof(void*),
                                                      &source,
                                                      5,
                                                      -2));

    result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative start index correctly",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 2)               &&
                                      (result_ptrs[0] == &val4)  &&
                                      (result_ptrs[1] == &val5) ),
                                    "failed with negative start index");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 3: Slice from index 0 (full array)
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_slice(&elements,
                                                      &count,
                                                      sizeof(void*),
                                                      &source,
                                                      5,
                                                      0));

    result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slices from index 0 (full array)",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 5)               &&
                                      (result_ptrs[0] == &val1)  &&
                                      (result_ptrs[4] == &val5) ),
                                    "failed with index 0");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 4: Slice from last index -1 -> [&val5]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_slice(&elements,
                                                      &count,
                                                      sizeof(void*),
                                                      &source,
                                                      5,
                                                      -1));

    result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles slice from last element (-1)",
                                    ( (result == true)    &&
                                      (elements != NULL)  &&
                                      (count == 1)        &&
                                      (result_ptrs[0] == &val5) ),
                                    "failed with -1 index");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_slice_reverse
  Tests the `d_array_common_init_slice_reverse` function.
  Tests the following:
  - slicing entire array in reverse order
  - verification as wrapper for init_copy_reverse
  Note: This function operates on arrays of pointers (void**).
*/
bool
d_tests_array_common_init_slice_reverse(
    struct dj_test_suite* _suite
)
{
    void* ptr_arr[3] = {0};

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_slice_reverse");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    // setup pointer array for testing
    int val1 = 100;
    int val2 = 200;
    int val3 = 300;

    ptr_arr[0] = &val1;
    ptr_arr[1] = &val2;
    ptr_arr[2] = &val3;

    // the slices take the address of the elements pointer, as array.c
    // passes &array->elements
    const void* source = (const void*)ptr_arr;

    //=========================================================================
    // test 1: Reverse full array -> [&val3, &val2, &val1]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_slice_reverse(&elements,
                                                         &count,
                                                         sizeof(void*),
                                                         &source,
                                                         3));

    void** result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "reverses full array correctly",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 3)               &&
                                      (result_ptrs[0] == &val3)  &&
                                      (result_ptrs[1] == &val2)  &&
                                      (result_ptrs[2] == &val1) ),
                                    "failed to reverse full array");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_slice_through
  Tests the `d_array_common_init_slice_through` function.
  Tests the following:
  - slicing a range with positive indices
  - slicing a range with negative indices
  - proper dj_index validation and conversion
  Note: This function operates on arrays of pointers (void**).
*/
bool
d_tests_array_common_init_slice_through(
    struct dj_test_suite* _suite
)
{
    void* ptr_arr[5] = {0};

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_slice_through");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    // setup pointer array for testing
    int val1 = 11;
    int val2 = 22;
    int val3 = 33;
    int val4 = 44;
    int val5 = 55;

    ptr_arr[0] = &val1;
    ptr_arr[1] = &val2;
    ptr_arr[2] = &val3;
    ptr_arr[3] = &val4;
    ptr_arr[4] = &val5;

    // the slices take the address of the elements pointer, as array.c
    // passes &array->elements
    const void* source = (const void*)ptr_arr;

    //=========================================================================
    // test 1: Slice range with indices (1 to 3) -> [&val2, &val3, &val4]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_slice_through(&elements,
                                                         &count,
                                                         sizeof(void*),
                                                         &source,
                                                         5,
                                                         1,
                                                         3));

    void** result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slices range with positive indices",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 3)               &&
                                      (result_ptrs[0] == &val2)  &&
                                      (result_ptrs[1] == &val3)  &&
                                      (result_ptrs[2] == &val4) ),
                                    "failed with positive indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Slice range with negative indices (-2 to -1) -> [&val4, &val5]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result = d_container_ok(d_array_common_init_slice_through(&elements,
                                                              &count,
                                                              sizeof(void*),
                                                              &source,
                                                              5,
                                                              -2,
                                                              -1));

    result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative indices correctly",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 2)               &&
                                      (result_ptrs[0] == &val4)  &&
                                      (result_ptrs[1] == &val5) ),
                                    "failed with negative indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}

/*
d_tests_array_common_init_slice_through_reverse
  Tests the `d_array_common_init_slice_through_reverse` function.
  Tests the following:
  - slicing a range in reverse order with positive indices
  - slicing a range in reverse order with negative indices
  - proper dj_index validation and conversion
  Note: This function operates on arrays of pointers (void**).
*/
bool
d_tests_array_common_init_slice_through_reverse(
    struct dj_test_suite* _suite
)
{
    void* ptr_arr[5] = {0};

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "array_common_init_slice_through_reverse");

    bool   test_result = true;
    size_t count       = SIZE_MAX;

    // setup pointer array for testing
    int val1 = 111;
    int val2 = 222;
    int val3 = 333;
    int val4 = 444;
    int val5 = 555;

    ptr_arr[0] = &val1;
    ptr_arr[1] = &val2;
    ptr_arr[2] = &val3;
    ptr_arr[3] = &val4;
    ptr_arr[4] = &val5;

    // the slices take the address of the elements pointer, as array.c
    // passes &array->elements
    const void* source = (const void*)ptr_arr;

    //=========================================================================
    // test 1: Slice range reverse with indices (0 to 2)
    //   [&val1, &val2, &val3] reversed -> [&val3, &val2, &val1]
    //=========================================================================
    count    = SIZE_MAX;

    void* elements = NULL;

    bool result =
        d_container_ok(d_array_common_init_slice_through_reverse(&elements,
                                                                 &count,
                                                                 sizeof(void*),
                                                                 &source,
                                                                 5,
                                                                 0,
                                                                 2));

    void** result_ptrs = (void**)elements;

    test_result &=
        D_TEST_CHECK_MSG(_suite,
                         "slices range in reverse with positive indices",
                         ( (result == true)           &&
                           (elements != NULL)         &&
                           (count == 3)               &&
                           (result_ptrs[0] == &val3)  &&
                           (result_ptrs[1] == &val2)  &&
                           (result_ptrs[2] == &val1) ),
                         "failed with positive indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    //=========================================================================
    // test 2: Slice range reverse with negative indices (-3 to -2)
    //   Indices 2 to 3: [&val3, &val4] reversed -> [&val4, &val3]
    //=========================================================================
    elements = NULL;
    count    = SIZE_MAX;

    result =
        d_container_ok(d_array_common_init_slice_through_reverse(&elements,
                                                                 &count,
                                                                 sizeof(void*),
                                                                 &source,
                                                                 5,
                                                                 -3,
                                                                 -2));

    result_ptrs = (void**)elements;

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "handles negative indices correctly",
                                    ( (result == true)           &&
                                      (elements != NULL)         &&
                                      (count == 2)               &&
                                      (result_ptrs[0] == &val4)  &&
                                      (result_ptrs[1] == &val3) ),
                                    "failed with negative indices");

    // cleanup
    if (elements)
    {
        free(elements);
        elements = NULL;
    }

    return test_result;
}


//==============================================================================
// 2.  INITIALIZATION TEST GROUP RUNNER
//==============================================================================

/*
d_tests_array_common_run_init_tests
  Runs all initialization function tests and returns overall pass/fail status.

Parameter(s):
  _suite: pointer to test counter for tracking results
Return:
  A boolean value corresponding to either:
  - true, if all initialization tests passed, or
  - false, if any test failed.
*/
bool
d_tests_array_common_run_init_tests(
    struct dj_test_suite* _suite
)
{

    // validate parameters
    if (!_suite)
    {
        return false;
    }

    d_test_suite_block(_suite,
                       "array_common_run_init_tests");

    bool overall_result = true;

    printf("\n----------------------------------------\n");
    printf("Running Initialization Function Tests\n");

    // run all initialization tests in header order
    overall_result &= d_tests_array_common_init_sized(_suite);
    overall_result &= d_tests_array_common_init_from_array(_suite);
    overall_result &= d_tests_array_common_init_from_args(_suite);
    overall_result &= d_tests_array_common_init_copy(_suite);
    overall_result &=
        d_tests_array_common_init_copy_through_reverse_full(_suite);
    overall_result &= d_tests_array_common_init_copy_through(_suite);
    overall_result &= d_tests_array_common_init_copy_through_reverse(_suite);
    overall_result &= d_tests_array_common_init_fill(_suite);
    overall_result &= d_tests_array_common_init_slice(_suite);
    overall_result &= d_tests_array_common_init_slice_reverse(_suite);
    overall_result &= d_tests_array_common_init_slice_through(_suite);
    overall_result &= d_tests_array_common_init_slice_through_reverse(_suite);

    return overall_result;
}
