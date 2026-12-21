/*******************************************************************************
* djinterp [container]                                       array_tests_empty.c
*
* Unit tests for `array.h` at its edges: an array without storage, which is
* the empty array (its elements are NULL when it is empty), answers every
* call as one with room and no elements does; the end position, after the
* last element, where an insert appends and a slice is empty; a count of zero
* for the constructors and the slices, which make an empty array or an empty
* slice (NULL, with OK); and a batch insert at a negative index, which once
* wrote past the end of its buffer.
* Part of the array suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/array_tests_empty.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <stdlib.h>  // free
#include <string.h>  // memcmp
// djinterp
#include "./array_tests.h"  // d_tests_array_run_empty_tests
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// D_TESTS_ARRAY_BOTH
//   macro: runs _expr, which reads the array `a`, on an array made with no
// storage and on one made with room for four elements, both empty, and
// checks that both give the code _expected.
#define D_TESTS_ARRAY_BOTH(_name, _expected, _expr)                           \
    do                                                                        \
    {                                                                         \
        struct dj_array*      a;                                              \
        dj_container_status_t without;                                        \
        dj_container_status_t with;                                           \
                                                                              \
        a = NULL;                                                             \
        (void)d_array_new(sizeof(int), 0, &a);                                \
        without = (_expr);                                                    \
        d_array_free(a);                                                      \
        a = NULL;                                                             \
        (void)d_array_new(sizeof(int), 4, &a);                                \
        with = (_expr);                                                       \
        d_array_free(a);                                                      \
        test_result &= D_TEST_CHECK_MSG(                                      \
            _suite,                                                           \
            (_name),                                                          \
            (d_container_code(without) == (_expected)) &&                     \
            (d_container_code(with) == (_expected)),                          \
            "an array without storage answers otherwise than an empty one");  \
    } while (0)

/*
d_tests_array_without_storage
  Tests that an array made with no storage answers every call as an empty
array with room does.
*/
bool
d_tests_array_without_storage(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;
    int  x           = 5;
    int  xs[2]       = { 1, 2 };

    d_test_suite_test(_suite,
                      "array_without_storage");

    D_TESTS_ARRAY_BOTH("append_element",
                       D_CONTAINER_STATUS_OK,
                       d_array_append_element(a,
                                              sizeof(int),
                                              &x));
    D_TESTS_ARRAY_BOTH("append_elements",
                       D_CONTAINER_STATUS_OK,
                       d_array_append_elements(a,
                                               sizeof(int),
                                               xs,
                                               2));
    D_TESTS_ARRAY_BOTH("insert_element_at_end",
                       D_CONTAINER_STATUS_OK,
                       d_array_insert_element(a,
                                              sizeof(int),
                                              &x,
                                              0));
    D_TESTS_ARRAY_BOTH("insert_elements_at_end",
                       D_CONTAINER_STATUS_OK,
                       d_array_insert_elements(a,
                                               sizeof(int),
                                               xs,
                                               2,
                                               0));
    D_TESTS_ARRAY_BOTH("insert_element_past_end",
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       d_array_insert_element(a,
                                              sizeof(int),
                                              &x,
                                              1));
    D_TESTS_ARRAY_BOTH("prepend_element",
                       D_CONTAINER_STATUS_OK,
                       d_array_prepend_element(a,
                                               sizeof(int),
                                               &x));
    D_TESTS_ARRAY_BOTH("prepend_elements",
                       D_CONTAINER_STATUS_OK,
                       d_array_prepend_elements(a,
                                                sizeof(int),
                                                xs,
                                                2));
    D_TESTS_ARRAY_BOTH("contains",
                       D_CONTAINER_STATUS_NO,
                       d_array_contains(a,
                                        sizeof(int),
                                        &x));

    size_t i = 0;

    D_TESTS_ARRAY_BOTH("find",
                       D_CONTAINER_STATUS_NO,
                       d_array_find(a,
                                    sizeof(int),
                                    &x,
                                    &i));
    D_TESTS_ARRAY_BOTH("fill",
                       D_CONTAINER_STATUS_OK,
                       d_array_fill(a,
                                    sizeof(int),
                                    &x));
    D_TESTS_ARRAY_BOTH("is_empty",
                       D_CONTAINER_STATUS_OK,
                       d_array_is_empty(a));
    D_TESTS_ARRAY_BOTH("reverse",
                       D_CONTAINER_STATUS_OK,
                       d_array_reverse(a,
                                       sizeof(int)));
    D_TESTS_ARRAY_BOTH("shift_left",
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       d_array_shift_left(a,
                                          sizeof(int),
                                          1));
    D_TESTS_ARRAY_BOTH("shift_right",
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       d_array_shift_right(a,
                                           sizeof(int),
                                           1));
    D_TESTS_ARRAY_BOTH("shift_left_circular",
                       D_CONTAINER_STATUS_OK,
                       d_array_shift_left_circular(a,
                                                   sizeof(int),
                                                   1));
    D_TESTS_ARRAY_BOTH("shift_right_circular",
                       D_CONTAINER_STATUS_OK,
                       d_array_shift_right_circular(a,
                                                    sizeof(int),
                                                    1));
    D_TESTS_ARRAY_BOTH("resize_amount",
                       D_CONTAINER_STATUS_OK,
                       d_array_resize_amount(a,
                                             sizeof(int),
                                             2));
    D_TESTS_ARRAY_BOTH("resize_factor",
                       D_CONTAINER_STATUS_OK,
                       d_array_resize_factor(a,
                                             sizeof(int),
                                             2.0));

    void* o = NULL;

    D_TESTS_ARRAY_BOTH("slice_of_empty",
                       D_CONTAINER_STATUS_OK,
                       d_array_slice(a->elements,
                                     a->count,
                                     0,
                                     sizeof(int),
                                     &o));

    return test_result;
}

/*
d_tests_array_insert_positions
  Tests where an insert puts its elements: at the end position it appends,
at a negative index it goes before the element the index names, and past the
end it is refused, the array unchanged.
*/
bool
d_tests_array_insert_positions(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;
    int  data[3]     = { 1, 2, 3 };
    int  pair[2]     = { 8, 9 };
    int  nine        = 9;
    int  at_end[4]   = { 1, 2, 3, 9 };
    int  before[4]   = { 1, 2, 9, 3 };
    int  batch[5]    = { 1, 2, 8, 9, 3 };
    int  tail[5]     = { 1, 2, 3, 8, 9 };

    d_test_suite_test(_suite,
                      "array_insert_positions");

    struct dj_array* arr = NULL;

    // one element at the end position
    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               3,
                               &arr);
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "insert_element_end_position",
                       d_container_code(d_array_insert_element(
                                            arr,
                                            sizeof(int),
                                            &nine,
                                            3)) == D_CONTAINER_STATUS_OK,
                       "an insert at the end position was refused");
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "insert_element_end_position_values",
                       ( (arr->count == 4) &&
                         (memcmp(arr->elements,
                                 at_end,
                                 sizeof(at_end)) == 0) ),
                       "an insert at the end position did not append");
    d_array_free(arr);

    // one element at -1, before the last
    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               3,
                               &arr);
    (void)d_array_insert_element(arr,
                                 sizeof(int),
                                 &nine,
                                 -1);
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "insert_element_negative",
                       ( (arr->count == 4) &&
                         (memcmp(arr->elements,
                                 before,
                                 sizeof(before)) == 0) ),
                       "an insert at -1 did not go before the last element");
    d_array_free(arr);

    // two elements at -1, before the last: the batch once took -1 against
    // the grown count, a place past the old end, and wrote past the buffer
    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               3,
                               &arr);
    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "insert_elements_negative",
                                    d_container_code(
                                        d_array_insert_elements(
                                            arr,
                                            sizeof(int),
                                            pair,
                                            2,
                                            -1)) == D_CONTAINER_STATUS_OK,
                                    "a batch insert at -1 failed");
    test_result &=
        D_TEST_CHECK_MSG(
            _suite,
            "insert_elements_negative_values",
            ( (arr->count == 5) &&
              (memcmp(arr->elements,
                      batch,
                      sizeof(batch)) == 0) ),
            "a batch insert at -1 did not go before the last element");
    d_array_free(arr);

    // two elements at the end position
    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               3,
                               &arr);
    (void)d_array_insert_elements(arr,
                                  sizeof(int),
                                  pair,
                                  2,
                                  3);
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "insert_elements_end_position",
                       ( (arr->count == 5) &&
                         (memcmp(arr->elements,
                                 tail,
                                 sizeof(tail)) == 0) ),
                       "a batch insert at the end position did not append");
    d_array_free(arr);

    // past the end: refused, and the array as it was
    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               3,
                               &arr);
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "insert_elements_past_end",
                       d_container_code(d_array_insert_elements(arr,
                                                                sizeof(int),
                                                                pair,
                                                                2,
                                                                4)) ==
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       "a batch insert past the end was not refused");
    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "insert_elements_past_end_unchanged",
                                    ( (arr->count == 3) &&
                                      (memcmp(arr->elements,
                                              data,
                                              sizeof(data)) == 0) ),
                                    "a refused batch insert changed the array");
    d_array_free(arr);

    return test_result;
}

/*
d_tests_array_zero_constructors
  Tests that a constructor given nothing makes an empty array, and that the
reversed slice starts where it is told to.
*/
bool
d_tests_array_zero_constructors(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;
    int  data[5]     = { 1, 2, 3, 4, 5 };
    int  from_two[3] = { 5, 4, 3 };
    int  last_two[2] = { 5, 4 };
    int  x           = 7;

    d_test_suite_test(_suite,
                      "array_zero_constructors");

    struct dj_array* source = NULL;

    (void)d_array_new_from_arr(sizeof(int),
                               data,
                               5,
                               &source);

    struct dj_array* empty = NULL;

    (void)d_array_new(sizeof(int),
                      0,
                      &empty);

    struct dj_array_s* arr_s = NULL;

    // a merge of no sized arrays, and a fill of none
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "s_new_merge_none",
                       ( (d_container_code(d_array_s_new_merge(sizeof(int),
                                                               0,
                                                               &arr_s)) ==
                          D_CONTAINER_STATUS_OK)  &&
                         (arr_s != NULL)          &&
                         (arr_s->count == 0) ),
                       "a merge of no arrays is not an empty array");
    d_array_s_free(arr_s);

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "s_new_fill_none",
                       ( (d_container_code(d_array_s_new_fill(sizeof(int),
                                                              0,
                                                              &x,
                                                              &arr_s)) ==
                          D_CONTAINER_STATUS_OK)  &&
                         (arr_s != NULL)          &&
                         (arr_s->count == 0) ),
                       "a fill of no elements is not an empty array");
    d_array_s_free(arr_s);

    struct dj_array* arr = NULL;

    // a slice from the end position, and from an empty array
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "new_slice_end_position",
                       ( (d_container_code(d_array_new_slice(source,
                                                             sizeof(int),
                                                             5,
                                                             &arr)) ==
                          D_CONTAINER_STATUS_OK)  &&
                         (arr != NULL)            &&
                         (arr->count == 0) ),
                       "a slice from the end position is not empty");
    d_array_free(arr);

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "new_slice_of_empty",
                                    ( (d_container_code(d_array_new_slice(
                                                            empty,
                                                            sizeof(int),
                                                            0,
                                                            &arr)) ==
                                       D_CONTAINER_STATUS_OK)  &&
                                      (arr != NULL)            &&
                                      (arr->count == 0) ),
                                    "a slice of an empty array is not empty");
    d_array_free(arr);

    // a range of an empty array names no element
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "new_copy_range_of_empty",
                       d_container_code(d_array_new_copy_through(empty,
                                                                 sizeof(int),
                                                                 0,
                                                                 0,
                                                                 &arr)) ==
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       "a range of an empty array was not refused");

    // the reversed slice from index 2, from -2, and from the end position
    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "new_slice_reverse_start",
                       ( (d_container_code(
                              d_array_new_slice_reverse(
                                  source,
                                  sizeof(int),
                                  2,
                                  &arr)) == D_CONTAINER_STATUS_OK)  &&
                         (arr != NULL)                              &&
                         (arr->count == 3)                          &&
                         (memcmp(arr->elements,
                                 from_two,
                                 sizeof(from_two)) == 0) ),
                       "the reversed slice did not start at index 2");
    d_array_free(arr);

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "s_new_slice_reverse_negative",
                       ( (d_container_code(
                              d_array_s_new_slice_reverse(
                                  source,
                                  sizeof(int),
                                  -2,
                                  &arr_s)) == D_CONTAINER_STATUS_OK)  &&
                         (arr_s != NULL)                              &&
                         (arr_s->count == 2)                          &&
                         (memcmp(arr_s->elements,
                                 last_two,
                                 sizeof(last_two)) == 0) ),
                       "the reversed slice did not start at index -2");
    d_array_s_free(arr_s);

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "new_slice_reverse_end_position",
                       ( (d_container_code(
                              d_array_new_slice_reverse(
                                  source,
                                  sizeof(int),
                                  5,
                                  &arr)) == D_CONTAINER_STATUS_OK)  &&
                         (arr != NULL)                              &&
                         (arr->count == 0) ),
                       "the reversed slice from the end position is not empty");
    d_array_free(arr);

    d_array_free(empty);
    d_array_free(source);

    return test_result;
}

/*
d_tests_array_slice_positions
  Tests d_array_slice and d_array_slice_range at their positions: an empty
slice is NULL with OK, a range may end at the end, and a range that ends
before it starts is refused.
*/
bool
d_tests_array_slice_positions(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;
    int  data[5]     = { 1, 2, 3, 4, 5 };
    int  to_end[4]   = { 2, 3, 4, 5 };

    d_test_suite_test(_suite,
                      "array_slice_positions");

    void* slice = NULL;

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "slice_end_position",
                       ( (d_container_code(d_array_slice(data,
                                                         5,
                                                         5,
                                                         sizeof(int),
                                                         &slice)) ==
                          D_CONTAINER_STATUS_OK) &&
                         (slice == NULL) ),
                       "a slice from the end position is not NULL with OK");

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "slice_no_source",
                       ( (d_container_code(d_array_slice(NULL,
                                                         0,
                                                         0,
                                                         sizeof(int),
                                                         &slice)) ==
                          D_CONTAINER_STATUS_OK) &&
                         (slice == NULL) ),
                       "a slice of no elements is not NULL with OK");

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slice_past_end",
                                    d_container_code(d_array_slice(data,
                                                                   5,
                                                                   6,
                                                                   sizeof(int),
                                                                   &slice)) ==
                                    D_CONTAINER_STATUS_INDEX_RANGE,
                                    "a slice past the end was not refused");

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slice_range_empty",
                                    ( (d_container_code(d_array_slice_range(
                                                            data,
                                                            5,
                                                            2,
                                                            2,
                                                            sizeof(int),
                                                            &slice)) ==
                                       D_CONTAINER_STATUS_OK) &&
                                      (slice == NULL) ),
                                    "an empty range is not NULL with OK");

    test_result &= D_TEST_CHECK_MSG(_suite,
                                    "slice_range_to_end",
                                    ( (d_container_code(d_array_slice_range(
                                                            data,
                                                            5,
                                                            1,
                                                            5,
                                                            sizeof(int),
                                                            &slice)) ==
                                       D_CONTAINER_STATUS_OK)  &&
                                      (slice != NULL)          &&
                                      (memcmp(slice,
                                              to_end,
                                              sizeof(to_end)) == 0) ),
                                    "a range cannot end at the end");
    free(slice);

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "slice_range_backwards",
                       d_container_code(d_array_slice_range(data,
                                                            5,
                                                            3,
                                                            2,
                                                            sizeof(int),
                                                            &slice)) ==
                       D_CONTAINER_STATUS_INDEX_RANGE,
                       "a range that ends before it starts was not refused");

    test_result &= D_TEST_CHECK_MSG(
                       _suite,
                       "slice_range_null_source",
                       d_container_code(d_array_slice_range(NULL,
                                                            3,
                                                            0,
                                                            1,
                                                            sizeof(int),
                                                            &slice)) ==
                       D_CONTAINER_STATUS_NULL_ARGUMENT,
                       "a NULL source with elements was not refused");

    return test_result;
}

/*
d_tests_array_run_empty_tests
  Runs the edge tests: storage, positions, and counts of zero.
*/
bool
d_tests_array_run_empty_tests(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    result &= d_tests_array_without_storage(_suite);
    result &= d_tests_array_insert_positions(_suite);
    result &= d_tests_array_zero_constructors(_suite);
    result &= d_tests_array_slice_positions(_suite);

    return result;
}
