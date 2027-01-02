/*******************************************************************************
* djinterp [container]                              ptr_vector_tests_iteration.c
*
*   Unit tests for ptr_vector iteration helper functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_iteration.c
* link(s):   TBA
*                djinterp-c-container-ptr-vector-tests-sa/main.c
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_foreach
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // d_ptr_vector_foreach


static int dj_internal_values[] = {1, 2, 3, 4, 5};
static int dj_internal_apply_sum = 0;
static int dj_internal_apply_count = 0;

/**
 * @brief Adds an int element to dj_internal_apply_sum, and counts the call in
 *        dj_internal_apply_count.
 *
 * @param[in,out] _element  the element, an int; NULL adds nothing.
 */
static
void
apply_sum_fn(
    void* _element
)
{
    if (_element)
    {
        dj_internal_apply_sum += *(int*)_element;
    }

    dj_internal_apply_count++;

    return;
}

/**
 * @brief Adds an int element to the sum _context points to.
 *
 * @param[in,out] _element  the element, an int.
 * @param[in]     _context  points to the int sum.
 */
static
void
apply_ctx_fn(
    void* _element,
    void* _context
)
{
    if ( (_element) &&
         (_context) )
    {
        *(int*)_context += *(int*)_element;
    }

    return;
}

/*
d_tests_ptr_vector_foreach
  Tests d_ptr_vector_foreach.
  Tests the following:
  - NULL checks - foreach returns void
  - foreach with NULL function
  - foreach applies to all elements
  - empty vector
*/
bool
d_tests_ptr_vector_foreach(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_foreach");

    bool result = true;

    // reset globals
    dj_internal_apply_sum = 0;
    dj_internal_apply_count = 0;

    // test 1: NULL checks - foreach returns void
    d_ptr_vector_foreach(NULL,
                         apply_sum_fn);
    result &= D_TEST_CHECK_MSG(_suite,
                               "foreach_null_vector",
                               dj_internal_apply_count == 0,
                               "Foreach NULL vector should not call function");

    struct dj_ptr_vector* vec = NULL;

    // test 2: foreach with NULL function
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2]);
    if (vec)
    {
        d_ptr_vector_foreach(vec,
                             NULL);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "foreach_null_fn",
                             true,
                             "Foreach with NULL function should not crash");

        d_ptr_vector_free(vec);
    }

    // test 3: foreach applies to all elements
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2]);
    if (vec)
    {
        dj_internal_apply_sum = 0;
        dj_internal_apply_count = 0;
        d_ptr_vector_foreach(vec,
                             apply_sum_fn);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "foreach_success",
                      ( (dj_internal_apply_count == 3) &&
                        (dj_internal_apply_sum == 6) ),
                      "Foreach should apply function to all elements (sum=6)");

        d_ptr_vector_free(vec);
    }

    // test 4: empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        dj_internal_apply_count = 0;
        d_ptr_vector_foreach(vec,
                             apply_sum_fn);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "foreach_empty",
                      dj_internal_apply_count == 0,
                      "Foreach on empty vector should not call function");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_iteration_all
  Aggregation function that runs all pointer vector iteration tests.
*/
bool
d_tests_ptr_vector_iteration_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "ptr_vector_iteration_all");

    return d_tests_ptr_vector_foreach(_suite);
}
