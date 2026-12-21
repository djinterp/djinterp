/*******************************************************************************
* djinterp [container]                                     vector_tests_append.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_tests_append.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./vector_tests.h"  // d_tests_vector_append_element
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_vector_append_element
  Tests the d_vector_append_element function.
  Tests the following:
  - NULL vector rejection
  - successful append of single element
*/
bool
d_tests_vector_append_element(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_append_element");

    bool result = true;

    // test 1: NULL vector should fail
    int value = 42;
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_element_null_vector",
                               d_container_code(d_vector_append_element(
                                                    NULL,
                                                    &value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: successful append to empty vector
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        value  = 100;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_element_success",
                                   d_container_ok(d_vector_append_element(
                                                      vec,
                                                      &value)),
                                   "Append element should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_element_result",
                                   ( (vec->count == 1) &&
                                     (((int*)vec->elements)[0] == 100) ),
                                   "Count=1, element[0]=100");

        // test 3: append to non-empty vector
        value  = 200;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_element_nonempty_success",
                                   d_container_ok(d_vector_append_element(
                                                      vec,
                                                      &value)),
                                   "Append to non-empty should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_element_nonempty_result",
                                   ( (vec->count == 2) &&
                                     (((int*)vec->elements)[1] == 200) ),
                                   "Count=2, element[1]=200");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_append_elements
  Tests the d_vector_append_elements function.
  Tests the following:
  - NULL vector rejection
  - zero count no-op
  - NULL source with non-zero count failure
  - successful append
*/
bool
d_tests_vector_append_elements(
    struct dj_test_suite* _suite
)
{
    int source[3] = {40, 50, 60};

    d_test_suite_test(_suite,
                      "vector_append_elements");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_elements_null_vector",
                               d_container_code(d_vector_append_elements(NULL,
                                                                         source,
                                                                         3)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: zero count no-op
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elements_zero_count",
                                   d_container_ok(d_vector_append_elements(
                                                      vec,
                                                      source,
                                                      0)),
                                   "Zero count should return D_SUCCESS");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elements_zero_count_unchanged",
                                   vec->count == 3,
                                   "Count should remain unchanged");

        // test 3: successful append
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elements_success",
                                   d_container_ok(d_vector_append_elements(
                                                      vec,
                                                      source,
                                                      3)),
                                   "Append should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_elements_count",
                                   vec->count == 6,
                                   "Count should be 6");

        {
            int* arr = (int*)vec->elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30)  &&
                             (arr[3] == 40)  &&
                             (arr[4] == 50)  &&
                             (arr[5] == 60) );

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "append_elements_values",
                          correct,
                          "Elements should be [10, 20, 30, 40, 50, 60]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_append_vector
  Tests the d_vector_append_vector function.
  Tests the following:
  - NULL destination rejection
  - NULL source rejection
  - element size mismatch rejection
  - successful vector append
*/
bool
d_tests_vector_append_vector(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_append_vector");

    bool result = true;

    struct dj_vector* src = NULL;

    // test 1: NULL destination should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &src,
                                 40,
                                 50);
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_vector_null_dest",
                               d_container_code(d_vector_append_vector(NULL,
                                                                       src)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL destination should return D_FAILURE");

    if (src)
    {
        d_vector_free(src);
    }

    struct dj_vector* dest = NULL;

    // test 2: NULL source should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &dest,
                                 10,
                                 20);
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_vector_null_src",
                               d_container_code(d_vector_append_vector(dest,
                                                                       NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL source should return D_FAILURE");

    if (dest)
    {
        d_vector_free(dest);
    }

    // test 3: element size mismatch should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &dest,
                                 10,
                                 20);

    struct dj_vector* wrong_size = NULL;

    (void)d_vector_new(sizeof(double),
                       5,
                       &wrong_size);

    if ( (dest) &&
         (wrong_size) )
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_vector_size_mismatch",
                      d_container_code(d_vector_append_vector(dest,
                                                              wrong_size)) ==
                      D_CONTAINER_STATUS_INVALID_ARGUMENT,
                      "Element size mismatch should return D_FAILURE");

        d_vector_free(dest);
        d_vector_free(wrong_size);
    }
    else
    {
        if (dest)
        {
            d_vector_free(dest);
        }

        if (wrong_size)
        {
            d_vector_free(wrong_size);
        }
    }

    // test 4: successful vector append
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &dest,
                                 10,
                                 20);
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &src,
                                 30,
                                 40,
                                 50);

    if ( (dest) &&
         (src) )
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_vector_success",
                                   d_container_ok(d_vector_append_vector(dest,
                                                                         src)),
                                   "Append vector should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_vector_count",
                                   dest->count == 5,
                                   "Destination count should be 5");

        {
            int* arr = (int*)dest->elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30)  &&
                             (arr[3] == 40)  &&
                             (arr[4] == 50) );

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "append_vector_values",
                          correct,
                          "Elements should be [10, 20, 30, 40, 50]");
        }

        d_vector_free(dest);
        d_vector_free(src);
    }

    return result;
}

/*
d_tests_vector_prepend_element
  Tests the d_vector_prepend_element function.
  Tests the following:
  - NULL vector rejection
  - successful prepend of single element
*/
bool
d_tests_vector_prepend_element(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_prepend_element");

    bool result = true;

    // test 1: NULL vector should fail
    int value = 42;
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_element_null_vector",
                               d_container_code(d_vector_prepend_element(
                                                    NULL,
                                                    &value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: successful prepend to empty vector
    (void)d_vector_new(sizeof(int),
                       10,
                       &vec);

    if (vec)
    {
        value  = 100;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_element_success",
                                   d_container_ok(d_vector_prepend_element(
                                                      vec,
                                                      &value)),
                                   "Prepend element should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_element_result",
                                   ( (vec->count == 1) &&
                                     (((int*)vec->elements)[0] == 100) ),
                                   "Count=1, element[0]=100");

        // test 3: prepend to non-empty vector (shifts existing)
        value  = 50;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_element_nonempty_success",
                                   d_container_ok(d_vector_prepend_element(
                                                      vec,
                                                      &value)),
                                   "Prepend to non-empty should succeed");

        {
            int* arr = (int*)vec->elements;
            bool correct = ( (arr[0] == 50) &&
                             (arr[1] == 100) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "prepend_element_shifted",
                                       ( (correct) &&
                                         (vec->count == 2) ),
                                       "Elements should be [50, 100]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_prepend_elements
  Tests the d_vector_prepend_elements function.
  Tests the following:
  - NULL vector rejection
  - zero count no-op
  - successful prepend
*/
bool
d_tests_vector_prepend_elements(
    struct dj_test_suite* _suite
)
{
    int source[2] = {1, 2};

    d_test_suite_test(_suite,
                      "vector_prepend_elements");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_elements_null_vector",
                               d_container_code(
                                   d_vector_prepend_elements(
                                       NULL,
                                       source,
                                       2)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: zero count no-op
    (void)d_vector_new_from_args(sizeof(int),
                                 3,
                                 &vec,
                                 10,
                                 20,
                                 30);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_elements_zero_count",
                                   d_container_ok(d_vector_prepend_elements(
                                                      vec,
                                                      source,
                                                      0)),
                                   "Zero count should return D_SUCCESS");

        // test 3: successful prepend
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_elements_success",
                                   d_container_ok(d_vector_prepend_elements(
                                                      vec,
                                                      source,
                                                      2)),
                                   "Prepend should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_elements_count",
                                   vec->count == 5,
                                   "Count should be 5");

        {
            int* arr = (int*)vec->elements;
            bool correct = ( (arr[0] == 1)   &&
                             (arr[1] == 2)   &&
                             (arr[2] == 10)  &&
                             (arr[3] == 20)  &&
                             (arr[4] == 30) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "prepend_elements_values",
                                       correct,
                                       "Elements should be [1, 2, 10, 20, 30]");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_prepend_vector
  Tests the d_vector_prepend_vector function.
  Tests the following:
  - NULL destination rejection
  - NULL source rejection
  - successful vector prepend
*/
bool
d_tests_vector_prepend_vector(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_prepend_vector");

    bool result = true;

    struct dj_vector* src = NULL;

    // test 1: NULL destination should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &src,
                                 1,
                                 2);
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_vector_null_dest",
                               d_container_code(d_vector_prepend_vector(NULL,
                                                                        src)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL destination should return D_FAILURE");

    if (src)
    {
        d_vector_free(src);
    }

    struct dj_vector* dest = NULL;

    // test 2: NULL source should fail
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &dest,
                                 10,
                                 20);
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_vector_null_src",
                               d_container_code(d_vector_prepend_vector(
                                                    dest,
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL source should return D_FAILURE");

    if (dest)
    {
        d_vector_free(dest);
    }

    // test 3: successful vector prepend
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &dest,
                                 30,
                                 40);
    (void)d_vector_new_from_args(sizeof(int),
                                 2,
                                 &src,
                                 10,
                                 20);

    if ( (dest) &&
         (src) )
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_vector_success",
                                   d_container_ok(d_vector_prepend_vector(dest,
                                                                          src)),
                                   "Prepend vector should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_vector_count",
                                   dest->count == 4,
                                   "Destination count should be 4");

        {
            int* arr = (int*)dest->elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30)  &&
                             (arr[3] == 40) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "prepend_vector_values",
                                       correct,
                                       "Elements should be [10, 20, 30, 40]");
        }

        d_vector_free(dest);
        d_vector_free(src);
    }

    return result;
}

/*
d_tests_vector_append_all
  Aggregation function that runs all append/prepend tests.
*/
bool
d_tests_vector_append_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_append_all");

    bool result = true;

    result &= d_tests_vector_append_element(_suite);
    result &= d_tests_vector_append_elements(_suite);
    result &= d_tests_vector_append_vector(_suite);
    result &= d_tests_vector_prepend_element(_suite);
    result &= d_tests_vector_prepend_elements(_suite);
    result &= d_tests_vector_prepend_vector(_suite);

    return result;
}
