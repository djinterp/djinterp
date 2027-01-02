/*******************************************************************************
* djinterp [container]                                    vector_tests_storage.c
*
*   Unit tests for `vector.h` without storage: a vector made with a capacity of
* 0 has no storage until it grows, and answers every call as an empty one with
* room does (is_full apart, which reads the capacity).
* Part of the vector suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/vector_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./vector_tests.h"  // d_tests_vector_storage_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/vector.h"  // dj_vector


// D_TESTS_VECTOR_BOTH
//   macro: runs _expr, which reads the container `v`, on one made with no
// storage and on one made with room for four elements, both empty, and checks
// that both give the code _expected.
#define D_TESTS_VECTOR_BOTH(_name, _expected, _expr)                          \
    do                                                                        \
    {                                                                         \
        struct dj_vector* v;                                                  \
        dj_container_status_t without;                                        \
        dj_container_status_t with;                                           \
                                                                              \
        v = NULL;                                                             \
        (void)d_vector_new(sizeof(int), 0, &v);                               \
        without = (_expr);                                                    \
        d_vector_free(v);                                                     \
        v = NULL;                                                             \
        (void)d_vector_new(sizeof(int), 4, &v);                               \
        with = (_expr);                                                       \
        d_vector_free(v);                                                     \
        test_result &= D_TEST_CHECK_MSG(                                      \
            _suite,                                                           \
            (_name),                                                          \
            (d_container_code(without) == (_expected)) &&                     \
            (d_container_code(with) == (_expected)),                          \
            "storage changed the answer");                                    \
    } while (0)

/**
 * @brief Orders two ints, for the finds.
 *
 * @param[in] _a  the first int.
 * @param[in] _b  the second int.
 * @return -1, 0 or 1 as *_a is less than, equal to or greater than *_b.
 */
static
int
d_tests_vector_storage_compare(
    const void* _a,
    const void* _b
)
{
    return (*(const int*)_a > *(const int*)_b) -
           (*(const int*)_a < *(const int*)_b);
}

/*
d_tests_vector_without_storage
  Tests that a vector made with a capacity of 0 answers every call as an
empty vector with room does.
*/
bool
d_tests_vector_without_storage(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;
    int  x           = 5;
    int  xs[2]       = { 1, 2 };
    int  buf[4]      = {0};

    d_test_suite_test(_suite,
                      "vector_without_storage");

    D_TESTS_VECTOR_BOTH("push_back",
                        D_CONTAINER_STATUS_OK,
                        d_vector_push_back(v,
                                           &x));
    D_TESTS_VECTOR_BOTH("push_front",
                        D_CONTAINER_STATUS_OK,
                        d_vector_push_front(v,
                                            &x));

    int y = 0;

    D_TESTS_VECTOR_BOTH("pop_back",
                        D_CONTAINER_STATUS_EMPTY,
                        d_vector_pop_back(v,
                                          &y));

    void* o = NULL;

    D_TESTS_VECTOR_BOTH("front",
                        D_CONTAINER_STATUS_EMPTY,
                        d_vector_front(v,
                                       &o));
    D_TESTS_VECTOR_BOTH("at",
                        D_CONTAINER_STATUS_INDEX_RANGE,
                        d_vector_at(v,
                                    0,
                                    &o));
    D_TESTS_VECTOR_BOTH("set",
                        D_CONTAINER_STATUS_INDEX_RANGE,
                        d_vector_set(v,
                                     0,
                                     &x));
    D_TESTS_VECTOR_BOTH("insert_element",
                        D_CONTAINER_STATUS_OK,
                        d_vector_insert_element(v,
                                                0,
                                                &x));
    D_TESTS_VECTOR_BOTH("insert_elements",
                        D_CONTAINER_STATUS_OK,
                        d_vector_insert_elements(v,
                                                 0,
                                                 xs,
                                                 2));
    D_TESTS_VECTOR_BOTH("erase",
                        D_CONTAINER_STATUS_INDEX_RANGE,
                        d_vector_erase(v,
                                       0));
    D_TESTS_VECTOR_BOTH("erase_range",
                        D_CONTAINER_STATUS_INDEX_RANGE,
                        d_vector_erase_through(v,
                                               0,
                                               0));
    D_TESTS_VECTOR_BOTH("append_elements",
                        D_CONTAINER_STATUS_OK,
                        d_vector_append_elements(v,
                                                 xs,
                                                 2));
    D_TESTS_VECTOR_BOTH("prepend_elements",
                        D_CONTAINER_STATUS_OK,
                        d_vector_prepend_elements(v,
                                                  xs,
                                                  2));

    size_t i = 0;

    D_TESTS_VECTOR_BOTH("find",
                        D_CONTAINER_STATUS_NO,
                        d_vector_find(v,
                                      &x,
                                      d_tests_vector_storage_compare,
                                      &i));
    D_TESTS_VECTOR_BOTH("find_last",
                        D_CONTAINER_STATUS_NO,
                        d_vector_find_last(v,
                                           &x,
                                           d_tests_vector_storage_compare,
                                           &i));
    D_TESTS_VECTOR_BOTH("contains",
                        D_CONTAINER_STATUS_NO,
                        d_vector_contains(v,
                                          &x,
                                          d_tests_vector_storage_compare));
    D_TESTS_VECTOR_BOTH("is_empty",
                        D_CONTAINER_STATUS_OK,
                        d_vector_is_empty(v));
    D_TESTS_VECTOR_BOTH("swap",
                        D_CONTAINER_STATUS_INDEX_RANGE,
                        d_vector_swap(v,
                                      0,
                                      0));
    D_TESTS_VECTOR_BOTH("reverse",
                        D_CONTAINER_STATUS_OK,
                        d_vector_reverse(v));
    D_TESTS_VECTOR_BOTH("shrink_to_fit",
                        D_CONTAINER_STATUS_OK,
                        d_vector_shrink_to_fit(v));
    D_TESTS_VECTOR_BOTH("copy_to",
                        D_CONTAINER_STATUS_OK,
                        d_vector_copy_to(v,
                                         buf,
                                         4));

    return test_result;
}

/*
d_tests_vector_storage_all
  Runs the storage tests.
*/
bool
d_tests_vector_storage_all(
    struct dj_test_suite* _suite
)
{
    return d_tests_vector_without_storage(_suite);
}
