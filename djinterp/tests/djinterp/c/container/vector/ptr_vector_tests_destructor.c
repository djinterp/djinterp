/*******************************************************************************
* djinterp [container]                             ptr_vector_tests_destructor.c
*
*   Unit tests for ptr_vector destructor functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_destructor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stdlib.h>  // free, malloc
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_free
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // d_ptr_vector_free


static int dj_internal_free_count = 0;

/**
 * @brief Frees a block, counting the call in dj_internal_free_count.
 *
 * @param[in,out] _ptr  the block; NULL does nothing.
 */
static
void
mock_free_fn(
    void* _ptr
)
{
    if (_ptr)
    {
        dj_internal_free_count++;
        free(_ptr);
    }

    return;
}

/*
d_tests_ptr_vector_free
  Tests d_ptr_vector_free.
  Tests the following:
  - NULL should not crash
  - free non-empty vector
  - free empty vector
*/
bool
d_tests_ptr_vector_free(
    struct dj_test_suite* _suite
)
{
    static int           test_values[] = {10, 20, 30};

    d_test_suite_test(_suite,
                      "ptr_vector_free");

    bool result = true;

    // test 1: NULL should not crash
    d_ptr_vector_free(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_null",
                               true,
                               "Free NULL vector should not crash");

    struct dj_ptr_vector* vec = NULL;

    // test 2: free non-empty vector
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &test_values[0],
                                     &test_values[1],
                                     &test_values[2]);
    if (vec)
    {
        d_ptr_vector_free(vec);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_nonempty",
                                   true,
                                   "Free non-empty vector should work");
    }

    // test 3: free empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_free(vec);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_empty",
                                   true,
                                   "Free empty vector should work");
    }

    return result;
}

/*
d_tests_ptr_vector_free_deep
  Tests d_ptr_vector_free_deep.
  Tests the following:
  - NULL vector should not crash
  - free deep with allocated elements
  - free deep with NULL elements
  - free deep with NULL free function
*/
bool
d_tests_ptr_vector_free_deep(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_free_deep");

    bool result = true;

    // test 1: NULL vector should not crash
    d_ptr_vector_free_deep(NULL,
                           mock_free_fn);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_deep_null",
                               true,
                               "Free deep NULL vector should not crash");

    // test 2: free deep with allocated elements
    dj_internal_free_count = 0;

    struct dj_ptr_vector* vec = NULL;

    (void)d_ptr_vector_new(10,
                           &vec);

    int* ptr1 = NULL;
    int* ptr2 = NULL;
    int* ptr3 = NULL;

    if (vec)
    {
        ptr1 = (int*)malloc(sizeof(int)); *ptr1 = 100;
        ptr2 = (int*)malloc(sizeof(int)); *ptr2 = 200;
        ptr3 = (int*)malloc(sizeof(int)); *ptr3 = 300;

        d_ptr_vector_push_back(vec,
                               ptr1);
        d_ptr_vector_push_back(vec,
                               ptr2);
        d_ptr_vector_push_back(vec,
                               ptr3);

        d_ptr_vector_free_deep(vec,
                               mock_free_fn);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "free_deep_elements",
                      dj_internal_free_count == 3,
                      "Free deep should call free function for each element");
    }

    // test 3: free deep with NULL elements
    dj_internal_free_count = 0;
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_push_back(vec,
                               NULL);
        d_ptr_vector_push_back(vec,
                               NULL);
        d_ptr_vector_free_deep(vec,
                               mock_free_fn);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "free_deep_null_elements",
                                   dj_internal_free_count == 0,
                                   "Free deep should skip NULL elements");
    }

    // test 4: free deep with NULL free function
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_free_deep(vec,
                               NULL);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "free_deep_null_fn",
                             true,
                             "Free deep with NULL function should not crash");

        // with no free function nothing was freed: the vector is still ours
        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_clear_deep
  Tests d_ptr_vector_clear_deep.
  Tests the following:
  - NULL vector should not crash
  - clear deep with allocated elements
*/
bool
d_tests_ptr_vector_clear_deep(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_clear_deep");

    bool result = true;

    // test 1: NULL vector should not crash
    d_ptr_vector_clear_deep(NULL,
                            mock_free_fn);
    result &= D_TEST_CHECK_MSG(_suite,
                               "clear_deep_null",
                               true,
                               "Clear deep NULL vector should not crash");

    // test 2: clear deep with allocated elements
    dj_internal_free_count = 0;

    struct dj_ptr_vector* vec = NULL;

    (void)d_ptr_vector_new(10,
                           &vec);

    int* ptr1 = NULL;
    int* ptr2 = NULL;

    if (vec)
    {
        ptr1 = (int*)malloc(sizeof(int)); *ptr1 = 100;
        ptr2 = (int*)malloc(sizeof(int)); *ptr2 = 200;

        d_ptr_vector_push_back(vec,
                               ptr1);
        d_ptr_vector_push_back(vec,
                               ptr2);

        d_ptr_vector_clear_deep(vec,
                                mock_free_fn);

        result &=
            D_TEST_CHECK_MSG(_suite,
                             "clear_deep_elements",
                             ( (dj_internal_free_count == 2) &&
                               (vec->count == 0) ),
                             "Clear deep should free elements and reset count");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "clear_deep_preserves_capacity",
                                   ( (vec->capacity > 0) &&
                                     (vec->elements != NULL) ),
                                   "Clear deep should preserve capacity");

        // can still use the vector after clear_deep
        ptr1 = (int*)malloc(sizeof(int)); *ptr1 = 300;
        d_ptr_vector_push_back(vec,
                               ptr1);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "clear_deep_reusable",
                             vec->count == 1,
                             "Vector should be reusable after clear_deep");

        d_ptr_vector_free_deep(vec,
                               mock_free_fn);
    }

    return result;
}

/*
d_tests_ptr_vector_destructor_all
  Aggregation function that runs all pointer vector destructor tests.
*/
bool
d_tests_ptr_vector_destructor_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_destructor_all");

    bool result = true;

    result &= d_tests_ptr_vector_free(_suite);
    result &= d_tests_ptr_vector_free_deep(_suite);
    result &= d_tests_ptr_vector_clear_deep(_suite);

    return result;
}
