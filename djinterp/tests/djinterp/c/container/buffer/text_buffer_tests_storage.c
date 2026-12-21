/*******************************************************************************
* djinterp [container]                               text_buffer_tests_storage.c
*
*   Unit tests for `text_buffer.h` without storage: a text buffer made with a
* capacity of 0 holds the empty text, and answers every call as an empty one
* with room does. An index into the empty text is past its end; a range of no
* characters is the empty text, "" to copy out and nothing to remove.
* Part of the text_buffer suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <stdlib.h>  // free
#include <string.h>  // strcmp
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_storage_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// D_TESTS_TEXT_BUFFER_BOTH
//   macro: runs _expr, which reads the text buffer `b`, on one made with no
// storage and on one made with room for sixteen characters, both empty, and
// checks that both give the code _expected.
#define D_TESTS_TEXT_BUFFER_BOTH(_name, _expected, _expr)                      \
    do                                                                        \
    {                                                                         \
        struct dj_text_buffer* b;                                             \
        dj_container_status_t  without;                                       \
        dj_container_status_t  with;                                          \
                                                                              \
        b = NULL;                                                             \
        (void)d_text_buffer_new(0, &b);                                       \
        without = (_expr);                                                    \
        d_text_buffer_free(b);                                                \
        b = NULL;                                                             \
        (void)d_text_buffer_new(16, &b);                                      \
        with = (_expr);                                                       \
        d_text_buffer_free(b);                                                \
        test_result &= D_TEST_CHECK_MSG(                                      \
            _suite,                                                           \
            (_name),                                                          \
            (d_container_code(without) == (_expected)) &&                     \
            (d_container_code(with) == (_expected)),                          \
            "storage changed the answer");                                    \
    } while (0)

/**
 * @brief Copies out a range of a text buffer and frees the copy.
 *
 * @note The copy of an empty range must be "": any other copy, or none,
 *       turns a success into D_CONTAINER_STATUS_INVALID_ARGUMENT.
 *
 * @param[in] _buffer  the buffer.
 * @param[in] _start   the range's first index.
 * @param[in] _end     the range's end index.
 * @return the call's status, as above.
 */
static
dj_container_status_t
d_tests_text_buffer_storage_range(
    const struct dj_text_buffer* _buffer,
    dj_index                     _start,
    dj_index                     _end
)
{
    char* text = NULL;
    dj_container_status_t status = d_text_buffer_get_range_string(_buffer,
                                                                  _start,
                                                                  _end,
                                                                  &text);

    if ( (d_container_yes(status)) &&
         ( (!text) ||
           (strcmp(text,
                   "") != 0) ) )
    {
        status = d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    free(text);

    return status;
}

/*
d_tests_text_buffer_without_storage
  Tests that a text buffer made with a capacity of 0 answers the indexed and
ranged calls as an empty one with room does.
*/
bool
d_tests_text_buffer_without_storage(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;

    d_test_suite_test(_suite,
                      "text_buffer_without_storage");

    D_TESTS_TEXT_BUFFER_BOTH("get_range_string_empty",
                             D_CONTAINER_STATUS_OK,
                             d_tests_text_buffer_storage_range(b,
                                                               0,
                                                               0));
    D_TESTS_TEXT_BUFFER_BOTH("get_range_string_past_end",
                             D_CONTAINER_STATUS_INDEX_RANGE,
                             d_tests_text_buffer_storage_range(b,
                                                               0,
                                                               1));
    D_TESTS_TEXT_BUFFER_BOTH("remove_char",
                             D_CONTAINER_STATUS_INDEX_RANGE,
                             d_text_buffer_remove_char(b,
                                                       0));
    D_TESTS_TEXT_BUFFER_BOTH("remove_range_empty",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_remove_range(b,
                                                        0,
                                                        0));
    D_TESTS_TEXT_BUFFER_BOTH("remove_range_past_end",
                             D_CONTAINER_STATUS_INDEX_RANGE,
                             d_text_buffer_remove_range(b,
                                                        0,
                                                        1));
    D_TESTS_TEXT_BUFFER_BOTH("insert_string_at_end",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_insert_string(b,
                                                         0,
                                                         "x"));
    D_TESTS_TEXT_BUFFER_BOTH("insert_string_past_end",
                             D_CONTAINER_STATUS_INDEX_RANGE,
                             d_text_buffer_insert_string(b,
                                                         1,
                                                         "x"));

    return test_result;
}

/*
d_tests_text_buffer_storage_all
  Runs the storage tests.
*/
bool
d_tests_text_buffer_storage_all(
    struct dj_test_suite* _suite
)
{
    return d_tests_text_buffer_without_storage(_suite);
}
