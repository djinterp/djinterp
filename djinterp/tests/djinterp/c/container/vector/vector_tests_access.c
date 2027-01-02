/*******************************************************************************
* djinterp [container]                                     vector_tests_access.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_tests_access.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./vector_tests.h"  // d_tests_vector_at, d_tests_vector_front
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/vector.h"  // d_vector_at


/*
d_tests_vector_at
  Tests the d_vector_at function.
  Tests the following:
  - NULL vector returns NULL
  - empty vector returns NULL
  - valid positive index
  - valid negative index
  - out-of-bounds returns NULL
*/
bool
d_tests_vector_at(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_at");

    bool result = true;

    void* ptr = NULL;

    // test 1: NULL vector returns NULL
    (void)d_vector_at(NULL,
                      0,
                      &ptr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "at_null_vector",
                               ptr == NULL,
                               "NULL vector should return NULL");

    struct dj_vector* vec = NULL;

    // test 2: empty vector returns NULL
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        (void)d_vector_at(vec,
                          0,
                          &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "at_empty_vector",
                                   ptr == NULL,
                                   "Empty vector should return NULL");

        d_vector_free(vec);
    }

    // test 3: valid positive index
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 100,
                                 200,
                                 300);

    if (vec)
    {
        (void)d_vector_at(vec,
                          1,
                          &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "at_positive_index",
                                   ( (ptr != NULL) &&
                                     (*(int*)ptr == 200) ),
                                   "Index 1 should return pointer to 200");

        // test 4: valid negative index
        (void)d_vector_at(vec,
                          -1,
                          &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "at_negative_index",
                                   ( (ptr != NULL) &&
                                     (*(int*)ptr == 300) ),
                                   "Index -1 should return pointer to 300");

        // test 5: out-of-bounds returns NULL
        (void)d_vector_at(vec,
                          10,
                          &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "at_out_of_bounds",
                                   ptr == NULL,
                                   "Out-of-bounds should return NULL");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_front
  Tests the d_vector_front function.
  Tests the following:
  - NULL vector returns NULL
  - empty vector returns NULL
  - valid front access
*/
bool
d_tests_vector_front(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_front");

    bool result = true;

    void* ptr = NULL;

    // test 1: NULL vector returns NULL
    (void)d_vector_front(NULL,
                         &ptr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "front_null_vector",
                               ptr == NULL,
                               "NULL vector should return NULL");

    struct dj_vector* vec = NULL;

    // test 2: empty vector returns NULL
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        (void)d_vector_front(vec,
                             &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "front_empty_vector",
                                   ptr == NULL,
                                   "Empty vector should return NULL");

        d_vector_free(vec);
    }

    // test 3: valid front access
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 111,
                                 222,
                                 333);

    if (vec)
    {
        (void)d_vector_front(vec,
                             &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "front_valid",
                                   ( (ptr != NULL) &&
                                     (*(int*)ptr == 111) ),
                                   "Front should return pointer to 111");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_back
  Tests the d_vector_back function.
  Tests the following:
  - NULL vector returns NULL
  - empty vector returns NULL
  - valid back access
*/
bool
d_tests_vector_back(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_back");

    bool result = true;

    void* ptr = NULL;

    // test 1: NULL vector returns NULL
    (void)d_vector_back(NULL,
                        &ptr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "back_null_vector",
                               ptr == NULL,
                               "NULL vector should return NULL");

    struct dj_vector* vec = NULL;

    // test 2: empty vector returns NULL
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        (void)d_vector_back(vec,
                            &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "back_empty_vector",
                                   ptr == NULL,
                                   "Empty vector should return NULL");

        d_vector_free(vec);
    }

    // test 3: valid back access
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 111,
                                 222,
                                 333);

    if (vec)
    {
        (void)d_vector_back(vec,
                            &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "back_valid",
                                   ( (ptr != NULL) &&
                                     (*(int*)ptr == 333) ),
                                   "Back should return pointer to 333");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_data
  Tests the d_vector_data function.
  Tests the following:
  - NULL vector returns NULL
  - valid data access
*/
bool
d_tests_vector_data(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_data");

    bool result = true;

    void* ptr = NULL;

    // test 1: NULL vector returns NULL
    (void)d_vector_data(NULL,
                        &ptr);
    result &= D_TEST_CHECK_MSG(_suite,
                               "data_null_vector",
                               ptr == NULL,
                               "NULL vector should return NULL");

    struct dj_vector* vec = NULL;

    // test 2: valid data access
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 1,
                                 2,
                                 3);

    if (vec)
    {
        (void)d_vector_data(vec,
                            &ptr);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "data_valid",
                                   ptr == vec->elements,
                                   "Data should return elements pointer");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_get
  Tests the d_vector_get function.
  Tests the following:
  - NULL vector rejection
  - NULL out_value rejection
  - empty vector rejection
  - successful get
*/
bool
d_tests_vector_get(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_get");

    bool result = true;

    int out_value = 0;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "get_null_vector",
                               d_container_code(d_vector_get(NULL,
                                                             0,
                                                             &out_value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: NULL out_value should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_null_out",
                                   d_container_code(d_vector_get(vec,
                                                                 0,
                                                                 NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL out_value should return D_FAILURE");

        // test 3: successful get
        out_value = 0;
        result   &= D_TEST_CHECK_MSG(_suite,
                                     "get_success",
                                     d_container_ok(d_vector_get(vec,
                                                                 1,
                                                                 &out_value)),
                                     "Get should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "get_value",
                                   out_value == 20,
                                   "out_value should be 20");

        // test 4: negative index
        out_value = 0;
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "get_negative",
                             ( (d_container_ok(d_vector_get(vec,
                                                            -1,
                                                            &out_value))) &&
                               (out_value == 30) ),
                             "Get with -1 should return 30");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_set
  Tests the d_vector_set function.
  Tests the following:
  - NULL vector rejection
  - NULL value rejection
  - empty vector rejection
  - successful set
*/
bool
d_tests_vector_set(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_set");

    bool result = true;

    // test 1: NULL vector should fail
    int value = 42;
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_null_vector",
                               d_container_code(d_vector_set(NULL,
                                                             0,
                                                             &value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: NULL value should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_null_value",
                                   d_container_code(d_vector_set(vec,
                                                                 0,
                                                                 NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL value should return D_FAILURE");

        // test 3: successful set
        value  = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_success",
                                   d_container_ok(d_vector_set(vec,
                                                               1,
                                                               &value)),
                                   "Set should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_value",
                                   ((int*)vec->elements)[1] == 999,
                                   "Element at index 1 should be 999");

        // test 4: negative index
        value  = 888;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_negative",
                                   d_container_ok(d_vector_set(vec,
                                                               -1,
                                                               &value)),
                                   "Set with negative index should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_negative_value",
                                   ((int*)vec->elements)[2] == 888,
                                   "Last element should be 888");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_access_all
  Aggregation function that runs all access tests.
*/
bool
d_tests_vector_access_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_access_all");

    bool result = true;

    result &= d_tests_vector_at(_suite);
    result &= d_tests_vector_front(_suite);
    result &= d_tests_vector_back(_suite);
    result &= d_tests_vector_data(_suite);
    result &= d_tests_vector_get(_suite);
    result &= d_tests_vector_set(_suite);

    return result;
}
