/*******************************************************************************
* djinterp [container]                               text_buffer_tests_storage.c
*
*   Unit tests for `text_buffer.h` without storage: a text buffer made with a
* capacity of 0 holds the empty text, and answers every call as an empty one
* with room does. An index into the empty text is past its end; a range of no
* characters is the empty text, "" to copy out and nothing to remove; and the
* empty string is found in it, at 0, as in every text. Storage made for it later
* holds "" from the start.
* Part of the text_buffer suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_storage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memset, strcmp
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_storage_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"  // dj_text_buffer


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

// dj_tests_text_buffer_search_fn
//   type: a search of a text for a string, from its start or from its end.
typedef dj_container_status_t (*dj_tests_text_buffer_search_fn)(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    size_t*                      _out
);

/**
 * @brief Looks for a string in an empty text.
 *
 * @note Found or not, the position given must be 0: any other turns the
 *       status into D_CONTAINER_STATUS_INVALID_ARGUMENT.
 *
 * @param[in] _buffer  the buffer, whose text is empty.
 * @param[in] _search  the search.
 * @param[in] _string  the string; may be NULL.
 * @return the search's status, as above.
 */
static
dj_container_status_t
d_tests_text_buffer_storage_find(
    const struct dj_text_buffer*   _buffer,
    dj_tests_text_buffer_search_fn _search,
    const char*                    _string
)
{
    size_t                      at     = 1;
    const dj_container_status_t status = _search(_buffer,
                                                 _string,
                                                 &at);

    return (at == 0)
           ? status
           : d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
}

/**
 * @brief Looks for a string in an empty text from an index on.
 *
 * @note As d_tests_text_buffer_storage_find's: the position must be 0.
 *
 * @param[in] _buffer  the buffer, whose text is empty.
 * @param[in] _string  the string; may be NULL.
 * @param[in] _start   the index.
 * @return the search's status, as above.
 */
static
dj_container_status_t
d_tests_text_buffer_storage_find_from(
    const struct dj_text_buffer* _buffer,
    const char*                  _string,
    dj_index                     _start
)
{
    size_t                      at     = 1;
    const dj_container_status_t status = d_text_buffer_find_string_from(_buffer,
                                                                        _string,
                                                                        _start,
                                                                        &at);

    return (at == 0)
           ? status
           : d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
}

/**
 * @brief Copies an empty text into a character buffer that holds another.
 *
 * @param[in] _buffer  the buffer, whose text is empty.
 * @return D_CONTAINER_STATUS_OK where no character was copied and the other
 *         text is "" after it; INVALID_ARGUMENT where not.
 */
static
dj_container_status_t
d_tests_text_buffer_storage_copy_n(
    const struct dj_text_buffer* _buffer
)
{
    char         text[4] = "old";
    const size_t copied  = d_text_buffer_copy_to_buffer_n(_buffer,
                                                          text,
                                                          sizeof(text),
                                                          sizeof(text));

    return d_container_status_of(( (copied == 0) &&
                                   (text[0] == '\0') )
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_INVALID_ARGUMENT);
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
    D_TESTS_TEXT_BUFFER_BOTH("copy_to_buffer_n",
                             D_CONTAINER_STATUS_OK,
                             d_tests_text_buffer_storage_copy_n(b));

    return test_result;
}

/*
d_tests_text_buffer_storage_searches
  Tests that a text buffer made with a capacity of 0 answers the searches for a
string as an empty one with room does.
  Tests the following:
  - the empty string is found, at 0, from the start, from the end and from an
    index, and is contained
  - no other string is
  - the empty string is not found from an index past the end
  - a NULL string is refused before the text is asked for
*/
bool
d_tests_text_buffer_storage_searches(
    struct dj_test_suite* _suite
)
{
    bool test_result = true;

    d_test_suite_test(_suite,
                      "text_buffer_storage_searches");

    D_TESTS_TEXT_BUFFER_BOTH(
        "find_string_empty",
        D_CONTAINER_STATUS_OK,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_string,
                                         ""));
    D_TESTS_TEXT_BUFFER_BOTH(
        "find_string_other",
        D_CONTAINER_STATUS_NO,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_string,
                                         "x"));
    D_TESTS_TEXT_BUFFER_BOTH(
        "find_string_null",
        D_CONTAINER_STATUS_NULL_ARGUMENT,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_string,
                                         NULL));
    D_TESTS_TEXT_BUFFER_BOTH(
        "find_last_string_empty",
        D_CONTAINER_STATUS_OK,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_last_string,
                                         ""));
    D_TESTS_TEXT_BUFFER_BOTH(
        "find_last_string_other",
        D_CONTAINER_STATUS_NO,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_last_string,
                                         "x"));
    D_TESTS_TEXT_BUFFER_BOTH(
        "find_last_string_null",
        D_CONTAINER_STATUS_NULL_ARGUMENT,
        d_tests_text_buffer_storage_find(b,
                                         d_text_buffer_find_last_string,
                                         NULL));
    D_TESTS_TEXT_BUFFER_BOTH("find_string_from_empty",
                             D_CONTAINER_STATUS_OK,
                             d_tests_text_buffer_storage_find_from(b,
                                                                   "",
                                                                   0));
    D_TESTS_TEXT_BUFFER_BOTH("find_string_from_other",
                             D_CONTAINER_STATUS_NO,
                             d_tests_text_buffer_storage_find_from(b,
                                                                   "x",
                                                                   0));
    D_TESTS_TEXT_BUFFER_BOTH("find_string_from_past_end",
                             D_CONTAINER_STATUS_NO,
                             d_tests_text_buffer_storage_find_from(b,
                                                                   "",
                                                                   1));
    D_TESTS_TEXT_BUFFER_BOTH("find_string_from_null",
                             D_CONTAINER_STATUS_NULL_ARGUMENT,
                             d_tests_text_buffer_storage_find_from(b,
                                                                   NULL,
                                                                   0));
    D_TESTS_TEXT_BUFFER_BOTH("contains_string_empty",
                             D_CONTAINER_STATUS_OK,
                             d_text_buffer_contains_string(b,
                                                           ""));
    D_TESTS_TEXT_BUFFER_BOTH("contains_string_null",
                             D_CONTAINER_STATUS_NULL_ARGUMENT,
                             d_text_buffer_contains_string(b,
                                                           NULL));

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

    result = ( (d_tests_text_buffer_without_storage(_suite)) &&
               (result) );
    result = ( (d_tests_text_buffer_storage_searches(_suite)) &&
               (result) );
    result = ( (d_tests_text_buffer_storage_made(_suite)) &&
               (result) );

    return result;
}
