/*******************************************************************************
* djinterp [container]                                 ptr_vector_tests_append.c
*
*   Unit tests for ptr_vector append/extend functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_append.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_append
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


static int g_append_test_values[] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};

/*
d_tests_ptr_vector_append
  Tests d_ptr_vector_append.
  Tests the following:
  - NULL vector should fail
  - NULL source with non-zero count should fail
  - zero count should succeed (no-op)
  - append to empty vector
  - append to non-empty vector
*/
bool
d_tests_ptr_vector_append(
    struct dj_test_suite* _suite
)
{
    void* source[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_vector_append");

    bool result = true;

    source[0] = &g_append_test_values[3];
    source[1] = &g_append_test_values[4];
    source[2] = &g_append_test_values[5];

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_null_vector",
                               d_container_code(
                                   d_ptr_vector_append(
                                       NULL,
                                       (const void**)source,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: NULL source with non-zero count should fail
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_null_source",
                      d_container_code(d_ptr_vector_append(vec,
                                                           NULL,
                                                           3)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "NULL source with non-zero count should fail");

        d_ptr_vector_free(vec);
    }

    // test 3: zero count should succeed (no-op)
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_zero_count",
                                   ( (d_container_ok(d_ptr_vector_append(
                                                         vec,
                                                         (const void**)source,
                                                         0))) &&
                                     (vec->count == 2) ),
                                   "Zero count should be no-op");

        d_ptr_vector_free(vec);
    }

    // test 4: append to empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_empty",
                                   ( (d_container_ok(d_ptr_vector_append(
                                                         vec,
                                                         (const void**)source,
                                                         3)))  &&
                                     (vec->count == 3)         &&
                                     (vec->elements[0] ==
                                      &g_append_test_values[3]) ),
                                   "Append to empty vector should succeed");

        d_ptr_vector_free(vec);
    }

    // test 5: append to non-empty vector
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_nonempty",
                      ( (d_container_ok(d_ptr_vector_append(
                                            vec,
                                            (const void**)source,
                                            3)))                        &&
                        (vec->count == 5)                               &&
                        (vec->elements[0] == &g_append_test_values[0])  &&
                        (vec->elements[2] == &g_append_test_values[3]) ),
                      "Original preserved, new elements appended");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_append_vector
  Tests d_ptr_vector_append_vector.
  Tests the following:
  - NULL destination should fail
  - NULL source should fail
  - successful vector-to-vector append
*/
bool
d_tests_ptr_vector_append_vector(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_append_vector");

    bool result = true;

    struct dj_ptr_vector* src = NULL;

    // test 1: NULL destination should fail
    (void)d_ptr_vector_new_from_args(2,
                                     &src,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    if (src)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_vector_null_dest",
                                   d_container_code(d_ptr_vector_append_vector(
                                                        NULL,
                                                        src)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL destination should return D_FAILURE");

        d_ptr_vector_free(src);
    }

    struct dj_ptr_vector* dest = NULL;

    // test 2: NULL source should fail
    (void)d_ptr_vector_new(10,
                           &dest);
    if (dest)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_vector_null_src",
                                   d_container_code(d_ptr_vector_append_vector(
                                                        dest,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL source should return D_FAILURE");

        d_ptr_vector_free(dest);
    }

    // test 3: successful vector-to-vector append
    (void)d_ptr_vector_new_from_args(2,
                                     &dest,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    (void)d_ptr_vector_new_from_args(2,
                                     &src,
                                     &g_append_test_values[2],
                                     &g_append_test_values[3]);
    if ( (dest) &&
         (src) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_vector_success",
                      ( (d_container_ok(d_ptr_vector_append_vector(dest,
                                                                   src)))  &&
                        (dest->count == 4)                                 &&
                        (dest->elements[2] == &g_append_test_values[2])    &&
                        (src->count == 2) ),
                      "Append vector should succeed, src unchanged");

        d_ptr_vector_free(src);
        d_ptr_vector_free(dest);
    }
    else
    {
        if (dest) d_ptr_vector_free(dest);
        if (src) d_ptr_vector_free(src);
    }

    return result;
}

/*
d_tests_ptr_vector_prepend
  Tests d_ptr_vector_prepend.
  Tests the following:
  - NULL vector should fail
  - prepend to non-empty vector (shifts existing)
*/
bool
d_tests_ptr_vector_prepend(
    struct dj_test_suite* _suite
)
{
    void* source[3] = {0};

    d_test_suite_test(_suite,
                      "ptr_vector_prepend");

    bool result = true;

    source[0] = &g_append_test_values[0];
    source[1] = &g_append_test_values[1];
    source[2] = &g_append_test_values[2];

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_null_vector",
                               d_container_code(
                                   d_ptr_vector_prepend(
                                       NULL,
                                       (const void**)source,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_ptr_vector* vec = NULL;

    // test 2: prepend to non-empty vector (shifts existing)
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &g_append_test_values[5],
                                     &g_append_test_values[6]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "prepend_nonempty",
                      ( (d_container_ok(d_ptr_vector_prepend(
                                            vec,
                                            (const void**)source,
                                            3)))                        &&
                        (vec->count == 5)                               &&
                        (vec->elements[0] == &g_append_test_values[0])  &&
                        (vec->elements[3] == &g_append_test_values[5]) ),
                      "New elements prepended, original shifted");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_prepend_vector
  Tests d_ptr_vector_prepend_vector.
  Tests the following:
  - NULL destination should fail
  - successful vector-to-vector prepend
*/
bool
d_tests_ptr_vector_prepend_vector(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_prepend_vector");

    bool result = true;

    struct dj_ptr_vector* src = NULL;

    // test 1: NULL destination should fail
    (void)d_ptr_vector_new_from_args(2,
                                     &src,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    if (src)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_vector_null_dest",
                                   d_container_code(d_ptr_vector_prepend_vector(
                                                        NULL,
                                                        src)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL destination should return D_FAILURE");

        d_ptr_vector_free(src);
    }

    struct dj_ptr_vector* dest = NULL;

    // test 2: successful vector-to-vector prepend
    (void)d_ptr_vector_new_from_args(2,
                                     &dest,
                                     &g_append_test_values[2],
                                     &g_append_test_values[3]);
    (void)d_ptr_vector_new_from_args(2,
                                     &src,
                                     &g_append_test_values[0],
                                     &g_append_test_values[1]);
    if ( (dest) &&
         (src) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "prepend_vector_success",
                      ( (d_container_ok(d_ptr_vector_prepend_vector(dest,
                                                                    src)))  &&
                        (dest->count == 4)                                  &&
                        (dest->elements[0] == &g_append_test_values[0])     &&
                        (dest->elements[2] == &g_append_test_values[2]) ),
                      "Source prepended, destination shifted");

        d_ptr_vector_free(src);
        d_ptr_vector_free(dest);
    }
    else
    {
        if (dest) d_ptr_vector_free(dest);
        if (src) d_ptr_vector_free(src);
    }

    return result;
}

/*
d_tests_ptr_vector_append_all
  Aggregation function that runs all pointer vector append tests.
*/
bool
d_tests_ptr_vector_append_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_append_all");

    bool result = true;

    result &= d_tests_ptr_vector_append(_suite);
    result &= d_tests_ptr_vector_append_vector(_suite);
    result &= d_tests_ptr_vector_prepend(_suite);
    result &= d_tests_ptr_vector_prepend_vector(_suite);

    return result;
}
