/*******************************************************************************
* djinterp [container]                                 ptr_array_tests_storage.c
*
*   Unit tests for `ptr_array.h` without storage: a pointer array made with a
* size of 0 has no storage until it grows, and answers every call as an empty
* one with room does.
* Part of the ptr_array suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/ptr_array_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./ptr_array_tests.h"  // d_tests_ptr_array_storage_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/array/ptr_array.h"  // dj_ptr_array


// D_TESTS_PTR_ARRAY_BOTH
//   macro: runs _expr, which reads the container `v`, on one made with no
// storage and on one made with room for four elements, both empty, and checks
// that both give the code _expected.
#define D_TESTS_PTR_ARRAY_BOTH(_name, _expected, _expr)                       \
    do                                                                        \
    {                                                                         \
        struct dj_ptr_array* v;                                               \
        dj_container_status_t without;                                        \
        dj_container_status_t with;                                           \
                                                                              \
        v = NULL;                                                             \
        (void)d_ptr_array_new(0, &v);                                         \
        without = (_expr);                                                    \
        d_ptr_array_free(v);                                                  \
        v = NULL;                                                             \
        (void)d_ptr_array_new(4, &v);                                         \
        with = (_expr);                                                       \
        d_ptr_array_free(v);                                                  \
        test_result &= D_TEST_CHECK_MSG(                                      \
            _suite,                                                           \
            (_name),                                                          \
            (d_container_code(without) == (_expected)) &&                     \
            (d_container_code(with) == (_expected)),                          \
            "storage changed the answer");                                    \
    } while (0)

/*
d_tests_ptr_array_without_storage
  Tests that a pointer array made with a size of 0 answers every call as an
empty one with room does, and that an insert at the end position appends.
*/
bool
d_tests_ptr_array_without_storage(
    struct dj_test_suite* _suite
)
{
    bool        test_result = true;
    int         x           = 5;
    const void* px[2]       = { &x, &x };

    d_test_suite_test(_suite,
                      "ptr_array_without_storage");

    D_TESTS_PTR_ARRAY_BOTH("append_element",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_append_element(v,
                                                      &x));
    D_TESTS_PTR_ARRAY_BOTH("append_elements",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_append_elements(v,
                                                       px,
                                                       2));
    D_TESTS_PTR_ARRAY_BOTH("insert_element_at_end",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_insert_element(v,
                                                      &x,
                                                      0));
    D_TESTS_PTR_ARRAY_BOTH("insert_elements_at_end",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_insert_elements(v,
                                                       px,
                                                       2,
                                                       0));
    D_TESTS_PTR_ARRAY_BOTH("prepend_element",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_prepend_element(v,
                                                       &x));
    D_TESTS_PTR_ARRAY_BOTH("contains",
                           D_CONTAINER_STATUS_NO,
                           d_ptr_array_contains(v,
                                                &x));

    size_t i = 0;

    D_TESTS_PTR_ARRAY_BOTH("find",
                           D_CONTAINER_STATUS_NO,
                           d_ptr_array_find(v,
                                            &x,
                                            &i));
    D_TESTS_PTR_ARRAY_BOTH("is_empty",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_is_empty(v));
    D_TESTS_PTR_ARRAY_BOTH("fill",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_fill(v,
                                            &x));
    D_TESTS_PTR_ARRAY_BOTH("reverse",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_reverse(v));
    D_TESTS_PTR_ARRAY_BOTH("resize_amount",
                           D_CONTAINER_STATUS_OK,
                           d_ptr_array_resize_amount(v,
                                                     2));

    return test_result;
}

/*
d_tests_ptr_array_storage_all
  Runs the storage tests.
*/
bool
d_tests_ptr_array_storage_all(
    struct dj_test_suite* _suite
)
{
    return d_tests_ptr_array_without_storage(_suite);
}
