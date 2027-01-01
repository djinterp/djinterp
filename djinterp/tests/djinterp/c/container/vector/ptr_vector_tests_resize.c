/*******************************************************************************
* djinterp [container]                                 ptr_vector_tests_resize.c
*
*   Unit tests for ptr_vector resize functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_resize.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_resize
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // d_ptr_vector_resize


static int dj_internal_values[] = {11, 22, 33, 44, 55};

/*
d_tests_ptr_vector_resize
  Tests d_ptr_vector_resize.
  Tests the following:
  - NULL vector should fail
  - resize to larger (new elements NULL)
  - resize to smaller (truncates)
  - resize to zero
*/
bool
d_tests_ptr_vector_resize(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_resize");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_null_vector",
                               d_container_code(d_ptr_vector_resize(NULL,
                                                                    10)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: resize to larger (new elements NULL)
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1]);
    if (vec)
    {
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "resize_larger",
                             ( (d_container_ok(d_ptr_vector_resize(vec,
                                                                   5)))      &&
                               (vec->count == 5)                             &&
                               (vec->elements[0] == &dj_internal_values[0])  &&
                               (vec->elements[1] == &dj_internal_values[1]) ),
                             "Resize larger should preserve original elements");

        bool all_null = true;
        for (size_t i = 2; i < vec->count; i++)
        {
            if (vec->elements[i] != NULL)
            {
                all_null = false;
                break;
            }
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_larger_null_fill",
                                   all_null,
                                   "New elements should be NULL");

        d_ptr_vector_free(vec);
    }

    // test 3: resize to smaller (truncates)
    (void)d_ptr_vector_new_from_args(5,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2],
                                     &dj_internal_values[3],
                                     &dj_internal_values[4]);
    if (vec)
    {
        const bool resized = d_container_ok(d_ptr_vector_resize(vec,
                                                                2));
        const bool kept    =
            ( (resized)                                     &&
              (vec->count == 2)                             &&
              (vec->elements[0] == &dj_internal_values[0])  &&
              (vec->elements[1] == &dj_internal_values[1]) );

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_smaller",
                                   kept,
                                   "Resize smaller should truncate");

        d_ptr_vector_free(vec);
    }

    // test 4: resize to zero
    (void)d_ptr_vector_new_from_args(3,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1],
                                     &dj_internal_values[2]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_to_zero",
                                   ( (d_container_ok(d_ptr_vector_resize(vec,
                                                                         0))) &&
                                     (vec->count == 0) ),
                                   "Resize to zero should succeed");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_resize_fill
  Tests d_ptr_vector_resize_fill.
  Tests the following:
  - NULL vector should fail
  - resize larger with fill value
  - resize with NULL fill value
*/
bool
d_tests_ptr_vector_resize_fill(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_resize_fill");

    bool  result   = true;
    void* fill_ptr = &dj_internal_values[4];

    // test 1: NULL vector should fail
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "resize_fill_null_vector",
                         d_container_code(d_ptr_vector_resize_fill(NULL,
                                                                   10,
                                                                   fill_ptr)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: resize larger with fill value
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "resize_fill_larger",
                      ( (d_container_ok(d_ptr_vector_resize_fill(vec,
                                                                 5,
                                                                 fill_ptr)))  &&
                        (vec->count == 5)                                     &&
                        (vec->elements[0] == &dj_internal_values[0])          &&
                        (vec->elements[1] == &dj_internal_values[1]) ),
                      "Resize fill larger should preserve original");

        bool all_match = true;
        for (size_t i = 2; i < vec->count; i++)
        {
            if (vec->elements[i] != fill_ptr)
            {
                all_match = false;
                break;
            }
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fill_larger_fill_value",
                                   all_match,
                                   "New elements should match fill value");

        d_ptr_vector_free(vec);
    }

    // test 3: resize with NULL fill value
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "resize_fill_null_fill",
                      ( (d_container_ok(d_ptr_vector_resize_fill(vec,
                                                                 5,
                                                                 NULL)))  &&
                        (vec->count == 5)                                 &&
                        (vec->elements[2] == NULL)                        &&
                        (vec->elements[3] == NULL)                        &&
                        (vec->elements[4] == NULL) ),
                      "Resize with NULL fill should work");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_resize_all
  Aggregation function that runs all pointer vector resize tests.
*/
bool
d_tests_ptr_vector_resize_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_resize_all");

    bool result = true;

    result &= d_tests_ptr_vector_resize(_suite);
    result &= d_tests_ptr_vector_resize_fill(_suite);

    return result;
}
