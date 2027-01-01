/*******************************************************************************
* djinterp [container]                                ptr_vector_tests_storage.c
*
*   Unit tests for `ptr_vector.h` without storage: a pointer vector made with a
* capacity of 0 has no storage until it grows, and answers every call as an
* empty one with room does (is_full apart, which reads the capacity).
* Part of the ptr_vector suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/vector/ptr_vector_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./ptr_vector_tests.h"  // d_tests_ptr_vector_storage_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // dj_ptr_vector


// D_TESTS_PTR_VECTOR_BOTH
//   macro: runs _expr, which reads the container `v`, on one made with no
// storage and on one made with room for four elements, both empty, and checks
// that both give the code _expected.
#define D_TESTS_PTR_VECTOR_BOTH(_name, _expected, _expr)                      \
    do                                                                        \
    {                                                                         \
        struct dj_ptr_vector* v;                                              \
        dj_container_status_t without;                                        \
        dj_container_status_t with;                                           \
                                                                              \
        v = NULL;                                                             \
        (void)d_ptr_vector_new(0, &v);                                        \
        without = (_expr);                                                    \
        d_ptr_vector_free(v);                                                 \
        v = NULL;                                                             \
        (void)d_ptr_vector_new(4, &v);                                        \
        with = (_expr);                                                       \
        d_ptr_vector_free(v);                                                 \
        test_result &= D_TEST_CHECK_MSG(                                      \
            _suite,                                                           \
            (_name),                                                          \
            (d_container_code(without) == (_expected)) &&                     \
            (d_container_code(with) == (_expected)),                          \
            "storage changed the answer");                                    \
    } while (0)

/**
 * @brief Orders the ints two pointers point at, for the finds.
 *
 * @param[in] _a  the first int.
 * @param[in] _b  the second int.
 * @return -1, 0 or 1 as *_a is less than, equal to or greater than *_b.
 */
static
int
d_tests_ptr_vector_storage_compare(
    const void* _a,
    const void* _b
)
{
    return (*(const int*)_a > *(const int*)_b) -
           (*(const int*)_a < *(const int*)_b);
}

/*
d_tests_ptr_vector_without_storage
  Tests that a pointer vector made with a capacity of 0 answers every call
as an empty one with room does.
*/
bool
d_tests_ptr_vector_without_storage(
    struct dj_test_suite* _suite
)
{
    bool        test_result = true;
    int         x           = 5;
    const void* px[2]       = { &x, &x };
    void*       buf[4]      = {0};

    d_test_suite_test(_suite,
                      "ptr_vector_without_storage");

    D_TESTS_PTR_VECTOR_BOTH("push_back",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_push_back(v,
                                                   &x));

    void* o = NULL;

    D_TESTS_PTR_VECTOR_BOTH("pop_back",
                            D_CONTAINER_STATUS_EMPTY,
                            d_ptr_vector_pop_back(v,
                                                  &o));
    D_TESTS_PTR_VECTOR_BOTH("at",
                            D_CONTAINER_STATUS_INDEX_RANGE,
                            d_ptr_vector_at(v,
                                            0,
                                            &o));
    D_TESTS_PTR_VECTOR_BOTH("insert",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_insert(v,
                                                0,
                                                &x));
    D_TESTS_PTR_VECTOR_BOTH("insert_range",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_insert_range(v,
                                                      0,
                                                      px,
                                                      2));
    D_TESTS_PTR_VECTOR_BOTH("erase",
                            D_CONTAINER_STATUS_INDEX_RANGE,
                            d_ptr_vector_erase(v,
                                               0));
    D_TESTS_PTR_VECTOR_BOTH("erase_range",
                            D_CONTAINER_STATUS_INDEX_RANGE,
                            d_ptr_vector_erase_through(v,
                                                       0,
                                                       0));
    D_TESTS_PTR_VECTOR_BOTH("append",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_append(v,
                                                px,
                                                2));
    D_TESTS_PTR_VECTOR_BOTH("prepend",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_prepend(v,
                                                 px,
                                                 2));

    size_t i = 0;

    D_TESTS_PTR_VECTOR_BOTH(
        "find",
        D_CONTAINER_STATUS_NO,
        d_ptr_vector_find(v,
                          &x,
                          d_tests_ptr_vector_storage_compare,
                          &i));
    D_TESTS_PTR_VECTOR_BOTH("find_ptr",
                            D_CONTAINER_STATUS_NO,
                            d_ptr_vector_find_ptr(v,
                                                  &x,
                                                  &i));
    D_TESTS_PTR_VECTOR_BOTH("contains_ptr",
                            D_CONTAINER_STATUS_NO,
                            d_ptr_vector_contains_ptr(v,
                                                      &x));
    D_TESTS_PTR_VECTOR_BOTH("is_empty",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_is_empty(v));
    D_TESTS_PTR_VECTOR_BOTH("reverse",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_reverse(v));
    D_TESTS_PTR_VECTOR_BOTH("copy_to",
                            D_CONTAINER_STATUS_OK,
                            d_ptr_vector_copy_to(v,
                                                 buf,
                                                 4));

    return test_result;
}

/*
d_tests_ptr_vector_storage_all
  Runs the storage tests.
*/
bool
d_tests_ptr_vector_storage_all(
    struct dj_test_suite* _suite
)
{
    return d_tests_ptr_vector_without_storage(_suite);
}
