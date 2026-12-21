/*******************************************************************************
* djinterp [container]                            circular_array_tests_utility.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/circular_array_tests_utility.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./circular_array_tests.h"  // d_tests_circular_array_to_linear_array
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  HELPER FUNCTIONS
//==============================================================================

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

// counter for tracking deep_free calls
static size_t g_deep_free_call_count = 0;

// helper free function that tracks calls
/**
 * @brief Frees the block an element points to, counting the call in
 *        g_deep_free_call_count.
 *
 * @param[in,out] _ptr  the element, a pointer to the block; NULL, or a NULL
 *                      block, does nothing.
 */
static
void
tracking_free(
    void* _ptr
)
{
    if (_ptr)
    {
        // _ptr points to the element in the buffer (which is a void*)
        void* actual_ptr = *(void**)_ptr;

        if (actual_ptr)
        {
            g_deep_free_call_count++;
            free(actual_ptr);
        }
    }

    return;
}


//==============================================================================
// 2.  CONVERSION FUNCTION TESTS
//==============================================================================

/*
d_tests_circular_array_to_linear_array
  Tests the d_circular_array_to_linear_array function.
  Tests the following:
  - converts to linear array in logical order
  - handles wraparound correctly
  - returns NULL for empty array
*/
bool
d_tests_circular_array_to_linear_array(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40, 50};

    d_test_suite_test(_suite,
                      "circular_array_to_linear_array");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* linear = NULL;

    if (arr)
    {
        // add elements
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: convert to linear array
        (void)d_circular_array_to_linear_array(arr,
                                               (void**)&linear);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_linear_valid",
                                   linear != NULL,
                                   "Should convert to linear array");

        if (linear)
        {
            result &= D_TEST_CHECK_MSG(_suite,
                                       "to_linear_data",
                                       ( (linear[0] == 10) &&
                                         (linear[4] == 50) ),
                                       "Linear array should have correct data");

            free(linear);
        }

        d_circular_array_free(arr);
    }

    // test 1b: an empty ring's copy is empty: NULL, with OK
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        linear = (int*)values;
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "to_linear_empty",
                      ( (d_container_code(
                             d_circular_array_to_linear_array(
                                 arr,
                                 (void**)&linear)) == D_CONTAINER_STATUS_OK) &&
                        (linear == NULL) ),
                      "An empty ring's copy should be NULL with OK");

        d_circular_array_free(arr);
    }

    // test 2: with wraparound
    (void)d_circular_array_new(3,
                               sizeof(int),
                               &arr);

    void* got = NULL;

    if (arr)
    {
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        (void)d_circular_array_pop(arr,
                                   &got);
        d_circular_array_push(arr,
                              &values[3]);

        // logical order: 20, 30, 40
        (void)d_circular_array_to_linear_array(arr,
                                               (void**)&linear);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_linear_wraparound",
                                   linear != NULL,
                                   "Should convert with wraparound");

        if (linear)
        {
            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "to_linear_wraparound_order",
                          ( (linear[0] == 20)  &&
                            (linear[1] == 30)  &&
                            (linear[2] == 40) ),
                          "Linear array should preserve logical order");

            free(linear);
        }

        d_circular_array_free(arr);
    }

    // test 3: empty array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        (void)d_circular_array_to_linear_array(arr,
                                               (void**)&linear);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_linear_empty",
                                   linear == NULL,
                                   "Empty array should return NULL");

        d_circular_array_free(arr);
    }

    // test 4: NULL array
    (void)d_circular_array_to_linear_array(NULL,
                                           (void**)&linear);
    result &= D_TEST_CHECK_MSG(_suite,
                               "to_linear_null",
                               linear == NULL,
                               "NULL array should return NULL");

    return result;
}

/*
d_tests_circular_array_copy_to
  Tests the d_circular_array_copy_to function.
  Tests the following:
  - copies data to destination buffer
  - handles insufficient capacity
*/
bool
d_tests_circular_array_copy_to(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};
    int dest[10] = {0};

    d_test_suite_test(_suite,
                      "circular_array_copy_to");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: copy to sufficient buffer
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_success",
                                   d_container_ok(d_circular_array_copy_to(arr,
                                                                           dest,
                                                                           10)),
                                   "Copy to should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_data",
                                   ( (dest[0] == 10)  &&
                                     (dest[1] == 20)  &&
                                     (dest[2] == 30) ),
                                   "Destination should have correct data");

        // test 2: copy to insufficient buffer
        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_insufficient",
                                   d_container_code(d_circular_array_copy_to(
                                                        arr,
                                                        dest,
                                                        2)) ==
                                   D_CONTAINER_STATUS_INDEX_RANGE,
                                   "Copy to insufficient buffer should fail");

        d_circular_array_free(arr);
    }

    // test 3: NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "copy_to_null_array",
                               d_container_code(d_circular_array_copy_to(NULL,
                                                                         dest,
                                                                         10)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Copy to from NULL should fail");

    // test 4: NULL destination
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        d_circular_array_push(arr,
                              &values[0]);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "copy_to_null_dest",
                                   d_container_code(d_circular_array_copy_to(
                                                        arr,
                                                        NULL,
                                                        10)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "Copy to NULL destination should fail");

        d_circular_array_free(arr);
    }

    return result;
}

/*
d_tests_circular_array_conversion_all
  Aggregation function that runs all conversion tests.
*/
bool
d_tests_circular_array_conversion_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "circular_array_conversion_all");

    bool result = true;

    result &= d_tests_circular_array_to_linear_array(_suite);
    result &= d_tests_circular_array_copy_to(_suite);

    return result;
}


//==============================================================================
// 3.  UTILITY AND MEMORY MANAGEMENT FUNCTION TESTS
//==============================================================================

/*
d_tests_circular_array_sort
  Tests the d_circular_array_sort function.
  Tests the following:
  - sort orders elements correctly
  - sort linearizes the array
  - sort on empty array
*/
bool
d_tests_circular_array_sort(
    struct dj_test_suite* _suite
)
{
    int values[] = {50, 20, 40, 10, 30};

    d_test_suite_test(_suite,
                      "circular_array_sort");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    int* elem = NULL;

    if (arr)
    {
        for (int i = 0; i < 5; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        // test 1: sort orders elements
        d_circular_array_sort(arr,
                              int_comparator_util);

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_first",
                                   ( (elem != NULL) &&
                                     (*elem == 10) ),
                                   "First element should be 10 after sort");

        (void)d_circular_array_get(arr,
                                   4,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_last",
                                   ( (elem != NULL) &&
                                     (*elem == 50) ),
                                   "Last element should be 50 after sort");

        // test 2: sort linearizes
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_linearized",
                                   arr->head == 0,
                                   "Array should be linearized after sort");

        d_circular_array_free(arr);
    }

    // test 3: sort empty array (should not crash)
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        d_circular_array_sort(arr,
                              int_comparator_util);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "sort_empty",
                                   true,
                                   "Sort on empty should not crash");

        d_circular_array_free(arr);
    }

    // test 4: sort NULL array (should not crash)
    d_circular_array_sort(NULL,
                          int_comparator_util);
    result &= D_TEST_CHECK_MSG(_suite,
                               "sort_null",
                               true,
                               "Sort on NULL should not crash");

    return result;
}

/*
d_tests_circular_array_linearize
  Tests the d_circular_array_linearize function.
  Tests the following:
  - linearize rearranges elements so head is at 0
  - linearize on already linear array
  - linearize on empty array
*/
bool
d_tests_circular_array_linearize(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30, 40};

    d_test_suite_test(_suite,
                      "circular_array_linearize");

    bool result = true;

    struct dj_circular_array* arr = NULL;

    (void)d_circular_array_new(3,
                               sizeof(int),
                               &arr);

    int*  elem = NULL;
    void* got  = NULL;

    if (arr)
    {
        // create wraparound condition
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        (void)d_circular_array_pop(arr,
                                   &got);
        d_circular_array_push(arr,
                              &values[3]);

        // logical order: 20, 30, 40 but head != 0
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "linearize_precondition",
                      arr->head != 0,
                      "Array should have non-zero head before linearize");

        // test 1: linearize
        result &= D_TEST_CHECK_MSG(_suite,
                                   "linearize_success",
                                   d_container_ok(d_circular_array_linearize(
                                                      arr)),
                                   "Linearize should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "linearize_head_zero",
                                   arr->head == 0,
                                   "Head should be 0 after linearize");

        (void)d_circular_array_get(arr,
                                   0,
                                   (void**)&elem);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "linearize_order",
                                   ( (elem != NULL) &&
                                     (*elem == 20) ),
                                   "Logical order should be preserved");

        d_circular_array_free(arr);
    }

    // test 2: linearize already linear array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "linearize_already_linear",
                                   d_container_ok(d_circular_array_linearize(
                                                      arr)),
                                   "Linearize on linear array should succeed");

        d_circular_array_free(arr);
    }

    // test 3: linearize empty array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "linearize_empty",
                                   d_container_ok(d_circular_array_linearize(
                                                      arr)),
                                   "Linearize on empty should succeed");

        d_circular_array_free(arr);
    }

    // test 4: linearize NULL array
    result &= D_TEST_CHECK_MSG(_suite,
                               "linearize_null",
                               d_container_code(d_circular_array_linearize(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "Linearize on NULL should fail");

    return result;
}

/*
d_tests_circular_array_free
  Tests the d_circular_array_free function.
  Tests the following:
  - free NULL array (no crash)
  - free empty array
  - free populated array
*/
bool
d_tests_circular_array_free(
    struct dj_test_suite* _suite
)
{
    int values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "circular_array_free");

    bool result = true;

    // test 1: free NULL array
    d_circular_array_free(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_null",
                               true,
                               "Free NULL should not crash");

    struct dj_circular_array* arr = NULL;

    // test 2: free empty array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        d_circular_array_free(arr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_empty",
                                   true,
                                   "Free empty array should not crash");
    }

    // test 3: free populated array
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        for (int i = 0; i < 3; i++)
        {
            d_circular_array_push(arr,
                                  &values[i]);
        }

        d_circular_array_free(arr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_populated",
                                   true,
                                   "Free populated array should not crash");
    }

    return result;
}

/*
d_tests_circular_array_free_deep
  Tests the d_circular_array_free_deep function.
  Tests the following:
  - free_deep calls free function for each element
  - free_deep with NULL free function
  - free_deep on empty array
*/
bool
d_tests_circular_array_free_deep(
    struct dj_test_suite* _suite
)
{
    void* heap_values[3] = {0};
    d_test_suite_test(_suite,
                      "circular_array_free_deep");

    bool result = true;

    // test 1: free_deep NULL array
    d_circular_array_free_deep(NULL,
                               free);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_deep_null_array",
                               true,
                               "Free deep NULL should not crash");

    struct dj_circular_array* arr = NULL;

    // test 2: free_deep with NULL free function
    (void)d_circular_array_new(5,
                               sizeof(int),
                               &arr);

    if (arr)
    {
        d_circular_array_free_deep(arr,
                                   NULL);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_deep_null_fn",
                                   true,
                                   "Free deep with NULL fn should not crash");
    }

    // test 3: free_deep with tracking
    heap_values[0] = malloc(sizeof(int));
    heap_values[1] = malloc(sizeof(int));
    heap_values[2] = malloc(sizeof(int));

    if ( (heap_values[0])  &&
         (heap_values[1])  &&
         (heap_values[2]) )
    {
        *(int*)heap_values[0] = 100;
        *(int*)heap_values[1] = 200;
        *(int*)heap_values[2] = 300;

        (void)d_circular_array_new(5,
                                   sizeof(void*),
                                   &arr);

        if (arr)
        {
            for (int i = 0; i < 3; i++)
            {
                d_circular_array_push(arr,
                                      &heap_values[i]);
            }

            g_deep_free_call_count = 0;
            d_circular_array_free_deep(arr,
                                       tracking_free);

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "free_deep_all_elements",
                          g_deep_free_call_count == 3,
                          "Free deep should call free for all 3 elements");
        }
        else
        {
            free(heap_values[0]);
            free(heap_values[1]);
            free(heap_values[2]);
        }
    }
    else
    {
        if (heap_values[0]) free(heap_values[0]);
        if (heap_values[1]) free(heap_values[1]);
        if (heap_values[2]) free(heap_values[2]);
    }

    // test 4: free_deep on empty array
    (void)d_circular_array_new(5,
                               sizeof(void*),
                               &arr);

    if (arr)
    {
        g_deep_free_call_count = 0;
        d_circular_array_free_deep(arr,
                                   tracking_free);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "free_deep_empty",
                      g_deep_free_call_count == 0,
                      "Free deep on empty should call free 0 times");
    }

    return result;
}

/*
d_tests_circular_array_utility_all
  Aggregation function that runs all utility tests.
*/
bool
d_tests_circular_array_utility_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "circular_array_utility_all");

    bool result = true;

    result &= d_tests_circular_array_sort(_suite);
    result &= d_tests_circular_array_linearize(_suite);
    result &= d_tests_circular_array_free(_suite);
    result &= d_tests_circular_array_free_deep(_suite);

    return result;
}
