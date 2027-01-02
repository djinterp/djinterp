/*******************************************************************************
* djinterp [container]                                  ptr_vector_tests_query.c
*
*   Unit tests for ptr_vector query functions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_query.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.29
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_is_empty
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // d_ptr_vector_is_empty


static int dj_internal_values[] = {10, 20, 30, 40, 50};

/*
d_tests_ptr_vector_is_empty
  Tests d_ptr_vector_is_empty.
  Tests the following:
  - NULL vector is a misuse, not an empty vector
  - newly created empty vector
  - non-empty vector
  - after clearing
*/
bool
d_tests_ptr_vector_is_empty(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_is_empty");

    bool result = true;

    // test 1: NULL vector is a misuse, not an empty vector
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_empty_null_vector",
                               d_container_code(d_ptr_vector_is_empty(NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should give NULL_ARGUMENT");

    struct dj_ptr_vector* vec = NULL;

    // test 2: newly created empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "is_empty_new_vector",
                                   d_container_yes(d_ptr_vector_is_empty(vec)),
                                   "New vector should be empty");

        d_ptr_vector_free(vec);
    }

    // test 3: non-empty vector
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1]);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "is_empty_nonempty",
                                   d_container_code(d_ptr_vector_is_empty(
                                       vec)) == D_CONTAINER_STATUS_NO,
                                   "Non-empty vector should not be empty");

        d_ptr_vector_free(vec);
    }

    // test 4: after clearing
    (void)d_ptr_vector_new_from_args(2,
                                     &vec,
                                     &dj_internal_values[0],
                                     &dj_internal_values[1]);
    if (vec)
    {
        d_ptr_vector_clear(vec);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "is_empty_after_clear",
                                   d_container_yes(d_ptr_vector_is_empty(vec)),
                                   "Cleared vector should be empty");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_is_full
  Tests d_ptr_vector_is_full.
  Tests the following:
  - NULL vector should return false
  - empty vector with capacity should not be full
  - full vector (count == capacity)
*/
bool
d_tests_ptr_vector_is_full(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_is_full");

    bool result = true;

    // test 1: NULL vector should return false
    result &= D_TEST_CHECK_MSG(_suite,
                               "is_full_null_vector",
                               d_container_code(d_ptr_vector_is_full(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should not be full");

    struct dj_ptr_vector* vec = NULL;

    // test 2: empty vector with capacity should not be full
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "is_full_empty",
                                   d_container_code(d_ptr_vector_is_full(
                                       vec)) == D_CONTAINER_STATUS_NO,
                                   "Empty vector should not be full");

        d_ptr_vector_free(vec);
    }

    // test 3: full vector (count == capacity)
    (void)d_ptr_vector_new(3,
                           &vec);
    if (vec)
    {
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[0]);
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[1]);
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[2]);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "is_full_full",
                                   d_container_yes(d_ptr_vector_is_full(vec)),
                                   "Full vector should be full");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_size
  Tests d_ptr_vector_size.
  Tests the following:
  - NULL vector should return 0
  - empty vector
  - after adding elements
*/
bool
d_tests_ptr_vector_size(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_size");

    bool result = true;

    // test 1: NULL vector should return 0
    result &= D_TEST_CHECK_MSG(_suite,
                               "size_null_vector",
                               d_ptr_vector_size(NULL) == 0,
                               "NULL vector should have size 0");

    struct dj_ptr_vector* vec = NULL;

    // test 2: empty vector
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "size_empty",
                                   d_ptr_vector_size(vec) == 0,
                                   "Empty vector should have size 0");

        d_ptr_vector_free(vec);
    }

    // test 3: after adding elements
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[0]);
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[1]);
        d_ptr_vector_push_back(vec,
                               &dj_internal_values[2]);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "size_three",
                                   d_ptr_vector_size(vec) == 3,
                                   "Size should be 3 after three pushes");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_capacity_query
  Tests the ptr vector capacity query.
  Tests the following:
  - NULL vector should return 0
  - specified initial capacity
  - capacity after reserve
*/
bool
d_tests_ptr_vector_capacity_query(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "ptr_vector_capacity_query");

    bool result = true;

    // test 1: NULL vector should return 0
    result &= D_TEST_CHECK_MSG(_suite,
                               "capacity_null_vector",
                               d_ptr_vector_capacity(NULL) == 0,
                               "NULL vector should have capacity 0");

    struct dj_ptr_vector* vec = NULL;

    // test 2: specified initial capacity
    (void)d_ptr_vector_new(50,
                           &vec);
    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "capacity_initial",
                                   d_ptr_vector_capacity(vec) == 50,
                                   "Capacity should match initial value");

        d_ptr_vector_free(vec);
    }

    // test 3: capacity after reserve
    (void)d_ptr_vector_new(10,
                           &vec);
    if (vec)
    {
        d_ptr_vector_reserve(vec,
                             100);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "capacity_after_reserve",
                             d_ptr_vector_capacity(vec) >= 100,
                             "Capacity should be at least reserved amount");

        d_ptr_vector_free(vec);
    }

    return result;
}

/*
d_tests_ptr_vector_query_all
  Aggregation function that runs all pointer vector query tests.
*/
bool
d_tests_ptr_vector_query_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "ptr_vector_query_all");

    bool result = true;

    result &= d_tests_ptr_vector_is_empty(_suite);
    result &= d_tests_ptr_vector_is_full(_suite);
    result &= d_tests_ptr_vector_size(_suite);
    result &= d_tests_ptr_vector_capacity_query(_suite);

    return result;
}
