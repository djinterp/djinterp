/*******************************************************************************
* djinterp [container]                                     vector_tests_resize.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_tests_resize.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./vector_tests.h"  // d_tests_vector_resize
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_vector_resize
  Tests the d_vector_resize function.
  Tests the following:
  - NULL vector rejection
  - successful shrink
  - successful grow (zero-initialized)
*/
bool
d_tests_vector_resize(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_resize");

    bool result = true;

    // test 1: NULL vector should fail
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_null_vector",
                               d_container_code(d_vector_resize(NULL,
                                                                10)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: successful shrink
    (void)d_vector_new_from_args(sizeof(int),
                                 5,
                                 &vec,
                                 10,
                                 20,
                                 30,
                                 40,
                                 50);

    if (vec)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_shrink_success",
                                   d_container_ok(d_vector_resize(vec,
                                                                  3)),
                                   "Resize shrink should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_shrink_count",
                                   vec->count == 3,
                                   "Count should be 3");

        {
            int* arr = (int*)vec->elements;
            bool correct = ( (arr[0] == 10)  &&
                             (arr[1] == 20)  &&
                             (arr[2] == 30) );

            result &= D_TEST_CHECK_MSG(_suite,
                                       "resize_shrink_values",
                                       correct,
                                       "First 3 elements preserved");
        }

        // test 3: successful grow (zero-initialized)
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_grow_success",
                                   d_container_ok(d_vector_resize(vec,
                                                                  5)),
                                   "Resize grow should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_grow_count",
                                   vec->count == 5,
                                   "Count should be 5");

        {
            int* arr = (int*)vec->elements;
            bool original_ok  = ( (arr[0] == 10)  &&
                                  (arr[1] == 20)  &&
                                  (arr[2] == 30) );
            bool new_zeroed   = ( (arr[3] == 0) &&
                                  (arr[4] == 0) );

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "resize_grow_values",
                          ( (original_ok) &&
                            (new_zeroed) ),
                          "Original preserved, new elements zero-initialized");
        }

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_resize_fill
  Tests the d_vector_resize_fill function.
  Tests the following:
  - NULL vector rejection
  - successful shrink (fill ignored)
  - successful grow with fill value
  - NULL fill when growing should fail
*/
bool
d_tests_vector_resize_fill(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "vector_resize_fill");

    bool result = true;

    // test 1: NULL vector should fail
    int fill_value = 99;
    result &= D_TEST_CHECK_MSG(_suite,
                               "resize_fill_null_vector",
                               d_container_code(d_vector_resize_fill(
                                                    NULL,
                                                    10,
                                                    &fill_value)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL vector should return D_FAILURE");

    struct dj_vector* vec = NULL;

    // test 2: successful shrink (fill ignored)
    (void)d_vector_new_from_args(sizeof(int),
                                 5,
                                 &vec,
                                 10,
                                 20,
                                 30,
                                 40,
                                 50);

    if (vec)
    {
        fill_value = 999;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fill_shrink_success",
                                   d_container_ok(d_vector_resize_fill(
                                                      vec,
                                                      2,
                                                      &fill_value)),
                                   "Resize fill shrink should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fill_shrink_count",
                                   vec->count == 2,
                                   "Count should be 2");

        // test 3: successful grow with fill value
        fill_value = 777;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fill_grow_success",
                                   d_container_ok(d_vector_resize_fill(
                                                      vec,
                                                      5,
                                                      &fill_value)),
                                   "Resize fill grow should succeed");

        {
            int* arr = (int*)vec->elements;
            bool original_ok  = ( (arr[0] == 10) &&
                                  (arr[1] == 20) );
            bool new_filled   = ( (arr[2] == 777)  &&
                                  (arr[3] == 777)  &&
                                  (arr[4] == 777) );

            result &= D_TEST_CHECK_MSG(
                          _suite,
                          "resize_fill_grow_values",
                          ( (original_ok) &&
                            (new_filled) ),
                          "Original preserved, new elements filled with 777");
        }

        // test 4: NULL fill when growing should fail
        result &= D_TEST_CHECK_MSG(_suite,
                                   "resize_fill_null_grow",
                                   d_container_code(d_vector_resize_fill(
                                                        vec,
                                                        10,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL fill when growing should fail");

        d_vector_free(vec);
    }

    return result;
}

/*
d_tests_vector_resize_all
  Aggregation function that runs all resize tests.
*/
bool
d_tests_vector_resize_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "vector_resize_all");

    bool result = true;

    result &= d_tests_vector_resize(_suite);
    result &= d_tests_vector_resize_fill(_suite);

    return result;
}
