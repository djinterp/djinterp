/*******************************************************************************
* djinterp [container]                               text_buffer_tests_storage.c
*
*   Unit tests for `text_buffer.h` without storage: a text buffer made with a
* capacity of 0 holds the empty text, and answers every call as an empty one
* with room does. An index into the empty text is past its end; a range of no
* characters is the empty text, "" to copy out and nothing to remove. The empty
string is found in it, and storage made for it later holds "" from the start.
* Part of the text_buffer suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memset, strcmp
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
    bool   test_result = true;
    size_t at          = 0;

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

    D_TESTS_TEXT_BUFFER_BOTH("find_the_empty_string",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_find_string(b,
                                                       "",
                                                       &at));
    D_TESTS_TEXT_BUFFER_BOTH("find_last_the_empty_string",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_find_last_string(b,
                                                            "",
                                                            &at));
    D_TESTS_TEXT_BUFFER_BOTH("contains_the_empty_string",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_contains_string(b,
                                                           ""));

    return test_result;
}

/*
d_tests_text_buffer_storage_made
  Tests that the storage a text buffer is given later holds the empty text. It
held whatever the memory did, and d_text_buffer_get_string gave that out.
  Tests the following:
  - reserving gives storage that reads ""
  - so does ensuring a capacity after the storage was given back
  - copying out of a buffer without storage writes "", and says 0
*/
static
bool
d_tests_text_buffer_storage_made(
    struct dj_test_suite* _suite
)
{
    char                   out[4] = {'x', 'x', 'x', '\0'};
    char*                  text   = NULL;
    struct dj_text_buffer* buffer = NULL;
    bool                   result = true;

    d_test_suite_test(_suite,
                      "text_buffer_storage_made");

    // what an allocation of this size may well be given next
    {
        char* const used = malloc(256);

        if (used)
        {
            memset(used,
                   'x',
                   256);
            free(used);
        }
    }

    (void)d_text_buffer_new(0,
                            &buffer);
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "copy_out_of_nothing",
                  ( (d_text_buffer_copy_to_buffer_n(buffer,
                                                    out,
                                                    sizeof(out),
                                                    2) == 0) &&
                    (out[0] == '\0') ),
                  "a copy of nothing should be \"\"");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "reserved_reads_empty",
                  ( (d_container_ok(d_text_buffer_reserve(buffer,
                                                          200)))       &&
                    (d_container_ok(d_text_buffer_get_string(buffer,
                                                             &text)))  &&
                    (text[0] == '\0') ),
                  "reserved storage should read \"\"");
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "ensured_reads_empty",
                  ( (d_container_ok(d_text_buffer_resize_to_fit(buffer)))  &&
                    (d_container_ok(d_text_buffer_ensure_capacity(buffer,
                                                                  200)))   &&
                    (d_container_ok(d_text_buffer_get_string(buffer,
                                                             &text)))      &&
                    (text[0] == '\0') ),
                  "storage ensured again should read \"\"");
    d_text_buffer_free(buffer);

    return result;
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
    bool result = true;

    result &= d_tests_text_buffer_without_storage(_suite);
    result &= d_tests_text_buffer_storage_made(_suite);

    return result;
}
