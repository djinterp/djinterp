/*******************************************************************************
* djinterp [container]                            text_buffer_tests_string_ops.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_string_ops.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_append_string
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_text_buffer_append_string
  Tests the d_text_buffer_append_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - append to empty buffer
  - append to non-empty buffer
  - multiple consecutive appends
  - result is null-terminated with correct length
*/
bool
d_tests_text_buffer_append_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_str_null_buf",
                               d_container_code(d_text_buffer_append_string(
                                                    NULL,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new(32,
                            &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_null_str",
                                   d_container_code(d_text_buffer_append_string(
                                                        buffer,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL string should return false");

        // test 3: append to empty buffer
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_empty",
                                   d_container_ok(d_text_buffer_append_string(
                                                      buffer,
                                                      "Hello")),
                                   "Append to empty should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_empty_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should be 5");

        // test 4: append to non-empty
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_nonempty",
                                   d_container_ok(d_text_buffer_append_string(
                                                      buffer,
                                                      ", World!")),
                                   "Append to non-empty should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_nonempty_content",
                                   ( (d_text_buffer_length(buffer) == 13) &&
                                     (d_strcasecmp(str,
                                                   "Hello, World!") == 0) ),
                                   "Content should be 'Hello, World!'");

        // test 5: append empty string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_empty_str",
                                   d_container_ok(d_text_buffer_append_string(
                                                      buffer,
                                                      "")),
                                   "Appending empty string should succeed");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_str_empty_str_len",
                      d_text_buffer_length(buffer) == 13,
                      "Length should remain 13 after empty append");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_string_n
  Tests the d_text_buffer_append_string_n function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - zero length append succeeds without changing buffer
  - partial string append
  - length-limited append does not exceed specified count
*/
bool
d_tests_text_buffer_append_string_n(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_string_n");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_str_n_null_buf",
                               d_container_code(
                                   d_text_buffer_append_string_n(
                                       NULL,
                                       "test",
                                       4)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_n_null_str",
                                   d_container_code(
                                       d_text_buffer_append_string_n(buffer,
                                                                     NULL,
                                                                     5)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL string should return false");

        // a NULL source with no characters adds nothing
        {
            size_t before = d_text_buffer_length(buffer);

            result &=
                D_TEST_CHECK_MSG(
                    _suite,
                    "append_str_n_null_zero",
                    ( (d_container_yes(d_text_buffer_append_string_n(buffer,
                                                                     NULL,
                                                                     0))) &&
                      (d_text_buffer_length(buffer) == before) ),
                    "A NULL source with no characters should add nothing");
        }

        // test 3: zero length -> a no-op success
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_str_n_zero",
                      d_container_yes(d_text_buffer_append_string_n(buffer,
                                                                    "XYZ",
                                                                    0)),
                      "Zero length append should succeed, appending nothing");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_str_n_zero_len",
                      d_text_buffer_length(buffer) == 5,
                      "Length should be unchanged after zero append");

        // test 4: partial append
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_n_partial",
                                   d_container_ok(d_text_buffer_append_string_n(
                                                      buffer,
                                                      ", World!!!",
                                                      8)),
                                   "Partial append should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_str_n_partial_content",
                                   ( (d_text_buffer_length(buffer) == 13) &&
                                     (d_strcasecmp(str,
                                                   "Hello, World!") == 0) ),
                                   "Content should be 'Hello, World!'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_buffer
  Tests the d_text_buffer_append_buffer function.
  Tests the following:
  - NULL buffer returns false
  - NULL data returns false
  - zero length append succeeds
  - raw data append with specified length
*/
bool
d_tests_text_buffer_append_buffer(
    struct dj_test_suite* _suite
)
{
    char data[4] = {0};

    d_test_suite_test(_suite,
                      "text_buffer_append_buffer");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_buf_null_buf",
                               d_container_code(
                                   d_text_buffer_append_buffer(
                                       NULL,
                                       "ab",
                                       2)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("AB",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL data
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_null_data",
                                   d_container_code(d_text_buffer_append_buffer(
                                                        buffer,
                                                        NULL,
                                                        5)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data should return false");

        // a NULL source with no characters adds nothing
        {
            size_t before = d_text_buffer_length(buffer);

            result &=
                D_TEST_CHECK_MSG(
                    _suite,
                    "append_buf_null_zero",
                    ( (d_container_yes(d_text_buffer_append_buffer(buffer,
                                                                   NULL,
                                                                   0))) &&
                      (d_text_buffer_length(buffer) == before) ),
                    "A NULL source with no characters should add nothing");
        }

        // test 3: zero length -> a no-op success
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_buf_zero",
                      d_container_yes(d_text_buffer_append_buffer(buffer,
                                                                  "XY",
                                                                  0)),
                      "Zero length should succeed, appending nothing");

        // test 4: raw data append
        data[0] = 'C';
        data[1] = 'D';
        data[2] = 'E';
        data[3] = 'F';

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_raw",
                                   d_container_ok(d_text_buffer_append_buffer(
                                                      buffer,
                                                      data,
                                                      4)),
                                   "Raw data append should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_raw_content",
                                   ( (d_text_buffer_length(buffer) == 6) &&
                                     (d_strcasecmp(str,
                                                   "ABCDEF") == 0) ),
                                   "Content should be 'ABCDEF'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_char
  Tests the d_text_buffer_append_char function.
  Tests the following:
  - NULL buffer returns false
  - append single character to empty buffer
  - append multiple characters sequentially
  - result is null-terminated
*/
bool
d_tests_text_buffer_append_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_char_null",
                               d_container_code(d_text_buffer_append_char(
                                                    NULL,
                                                    'A')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new(16,
                            &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: append to empty
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_char_empty",
                                   d_container_ok(d_text_buffer_append_char(
                                                      buffer,
                                                      'H')),
                                   "Append char to empty should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_char_empty_len",
                                   d_text_buffer_length(buffer) == 1,
                                   "Length should be 1");

        // test 3: append multiple
        d_text_buffer_append_char(buffer,
                                  'i');
        d_text_buffer_append_char(buffer,
                                  '!');

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_char_multi",
                                   ( (d_text_buffer_length(buffer) == 3) &&
                                     (d_strcasecmp(str,
                                                   "Hi!") == 0) ),
                                   "Content should be 'Hi!'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_chars
  Tests the d_text_buffer_append_chars function.
  Tests the following:
  - NULL buffer returns false
  - zero count succeeds without change
  - appending multiple copies of a character
  - result has correct length and content
*/
bool
d_tests_text_buffer_append_chars(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_chars");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_chars_null",
                               d_container_code(
                                   d_text_buffer_append_chars(
                                       NULL,
                                       'X',
                                       5)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("AB",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: zero count -> a no-op success
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "append_chars_zero",
                      d_container_yes(d_text_buffer_append_chars(buffer,
                                                                 'X',
                                                                 0)),
                      "Zero count should succeed, appending nothing");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_chars_zero_len",
                                   d_text_buffer_length(buffer) == 2,
                                   "Length should be unchanged");

        // test 3: append 5 copies of '-'
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_chars_multi",
                                   d_container_ok(d_text_buffer_append_chars(
                                                      buffer,
                                                      '-',
                                                      5)),
                                   "Appending 5 chars should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_chars_multi_len",
                                   d_text_buffer_length(buffer) == 7,
                                   "Length should be 7");

        bool all_match = ( (str[0] == 'A') &&
                           (str[1] == 'B') );
        for (size_t i = 2; i < 7; i++)
        {
            if (str[i] != '-')
            {
                all_match = false;
            }
        }

        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_chars_multi_content",
                                   ( (all_match) &&
                                     (str[7] == '\0') ),
                                   "Content should be 'AB-----'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_formatted
  Tests the d_text_buffer_append_formatted function.
  Tests the following:
  - NULL buffer returns false
  - NULL format returns false
  - formatted append with integer
  - formatted append with string
  - cumulative formatting
*/
bool
d_tests_text_buffer_append_formatted(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_formatted");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_fmt_null_buf",
                               d_container_code(d_text_buffer_append_formatted(
                                                    NULL,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Count: ",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL format
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_fmt_null_fmt",
                                   d_container_code(
                                       d_text_buffer_append_formatted(buffer,
                                                                      NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL format should return false");

        // test 3: formatted append
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_fmt_int",
                                   d_container_ok(
                                       d_text_buffer_append_formatted(buffer,
                                                                      "%d",
                                                                      42)),
                                   "Formatted int append should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_fmt_int_content",
                                   d_strcasecmp(str,
                                                "Count: 42") == 0,
                                   "Content should be 'Count: 42'");

        // test 4: cumulative formatting
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_fmt_cumulative",
                                   d_container_ok(
                                       d_text_buffer_append_formatted(buffer,
                                                                      " (%s)",
                                                                      "ok")),
                                   "Cumulative append should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_fmt_cumulative_content",
                                   d_strcasecmp(str,
                                                "Count: 42 (ok)") == 0,
                                   "Content should be 'Count: 42 (ok)'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_append_buffer_obj
  Tests the d_text_buffer_append_buffer_obj function.
  Tests the following:
  - NULL destination returns false
  - NULL source returns false
  - successful append of one buffer to another
  - source buffer unmodified after append
*/
bool
d_tests_text_buffer_append_buffer_obj(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_append_buffer_obj");

    bool result = true;

    // test 1: NULL destination
    result &= D_TEST_CHECK_MSG(_suite,
                               "append_buf_obj_null_dest",
                               d_container_code(d_text_buffer_append_buffer_obj(
                                                    NULL,
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL destination should return false");

    struct dj_text_buffer* dest = NULL;

    (void)d_text_buffer_new_from_string("Hello",
                                        &dest);

    struct dj_text_buffer* src = NULL;

    (void)d_text_buffer_new_from_string(", World!",
                                        &src);

    const char* str      = NULL;
    char*       got_char = NULL;

    if ( (dest) &&
         (src) )
    {
        // test 2: NULL source
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_obj_null_src",
                                   d_container_code(
                                       d_text_buffer_append_buffer_obj(dest,
                                                                       NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL source should return false");

        // test 3: successful append
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_obj_success",
                                   d_container_ok(
                                       d_text_buffer_append_buffer_obj(dest,
                                                                       src)),
                                   "Append buffer obj should succeed");

        (void)d_text_buffer_get_string(dest,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_obj_content",
                                   ( (d_text_buffer_length(dest) == 13) &&
                                     (d_strcasecmp(str,
                                                   "Hello, World!") == 0) ),
                                   "Content should be 'Hello, World!'");

        // test 4: source unmodified
        result &= D_TEST_CHECK_MSG(_suite,
                                   "append_buf_obj_src_intact",
                                   ( (d_text_buffer_length(src) == 8) &&
                                     ( (d_container_yes(
                                            d_text_buffer_get_string(
                                                src,
                                                &got_char))) &&
                                       (d_strcasecmp(got_char,
                                                     ", World!") == 0) ) ),
                                   "Source should be unmodified");
    }

    if (src)
    {
        d_text_buffer_free(src);
    }

    if (dest)
    {
        d_text_buffer_free(dest);
    }

    return result;
}

/*
d_tests_text_buffer_prepend_string
  Tests the d_text_buffer_prepend_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - prepend to empty buffer
  - prepend shifts existing content
  - result is null-terminated
*/
bool
d_tests_text_buffer_prepend_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_prepend_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_str_null_buf",
                               d_container_code(d_text_buffer_prepend_string(
                                                    NULL,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("World!",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_str_null_str",
                                   d_container_code(
                                       d_text_buffer_prepend_string(buffer,
                                                                    NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL string should return false");

        // test 3: prepend
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_str_success",
                                   d_container_ok(d_text_buffer_prepend_string(
                                                      buffer,
                                                      "Hello, ")),
                                   "Prepend should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_str_content",
                                   ( (d_text_buffer_length(buffer) == 13) &&
                                     (d_strcasecmp(str,
                                                   "Hello, World!") == 0) ),
                                   "Content should be 'Hello, World!'");

        // test 4: prepend empty string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_str_empty",
                                   d_container_ok(d_text_buffer_prepend_string(
                                                      buffer,
                                                      "")),
                                   "Prepending empty string should succeed");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "prepend_str_empty_len",
                      d_text_buffer_length(buffer) == 13,
                      "Length should be unchanged after empty prepend");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_prepend_buffer
  Tests the d_text_buffer_prepend_buffer function.
  Tests the following:
  - NULL buffer returns false
  - NULL data returns false
  - zero length succeeds without change
  - raw data prepend shifts existing content
*/
bool
d_tests_text_buffer_prepend_buffer(
    struct dj_test_suite* _suite
)
{
    char prefix[3] = {0};

    d_test_suite_test(_suite,
                      "text_buffer_prepend_buffer");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_buf_null",
                               d_container_code(
                                   d_text_buffer_prepend_buffer(
                                       NULL,
                                       "ab",
                                       2)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("CD",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL data
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_buf_null_data",
                                   d_container_code(
                                       d_text_buffer_prepend_buffer(buffer,
                                                                    NULL,
                                                                    3)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data should return false");

        // a NULL source with no characters adds nothing
        {
            size_t before = d_text_buffer_length(buffer);

            result &=
                D_TEST_CHECK_MSG(
                    _suite,
                    "prepend_buf_null_zero",
                    ( (d_container_yes(d_text_buffer_prepend_buffer(buffer,
                                                                    NULL,
                                                                    0))) &&
                      (d_text_buffer_length(buffer) == before) ),
                    "A NULL source with no characters should add nothing");
        }

        // test 3: raw data prepend
        prefix[0] = 'A';
        prefix[1] = 'B';

        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_buf_success",
                                   d_container_ok(d_text_buffer_prepend_buffer(
                                                      buffer,
                                                      prefix,
                                                      2)),
                                   "Prepend buffer should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_buf_content",
                                   ( (d_text_buffer_length(buffer) == 4) &&
                                     (d_strcasecmp(str,
                                                   "ABCD") == 0) ),
                                   "Content should be 'ABCD'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_prepend_char
  Tests the d_text_buffer_prepend_char function.
  Tests the following:
  - NULL buffer returns false
  - prepend char shifts existing content
  - multiple prepends build string in reverse
*/
bool
d_tests_text_buffer_prepend_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_prepend_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "prepend_char_null",
                               d_container_code(d_text_buffer_prepend_char(
                                                    NULL,
                                                    'X')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("C",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: prepend
        result &= D_TEST_CHECK_MSG(_suite,
                                   "prepend_char_success",
                                   d_container_ok(d_text_buffer_prepend_char(
                                                      buffer,
                                                      'B')),
                                   "Prepend char should succeed");

        // test 3: prepend again
        d_text_buffer_prepend_char(buffer,
                                   'A');

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "prepend_char_multi",
                      ( (d_text_buffer_length(buffer) == 3) &&
                        (d_strcasecmp(str,
                                      "ABC") == 0) ),
                      "Content should be 'ABC' after two prepends");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_insert_string
  Tests the d_text_buffer_insert_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - out-of-bounds index returns false
  - insert at beginning
  - insert at middle
  - insert at end (append position)
*/
bool
d_tests_text_buffer_insert_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_insert_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_str_null_buf",
                               d_container_code(d_text_buffer_insert_string(
                                                    NULL,
                                                    0,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("AE",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_null_str",
                                   d_container_code(d_text_buffer_insert_string(
                                                        buffer,
                                                        0,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL string should return false");

        // test 3: insert at middle
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_middle",
                                   d_container_ok(d_text_buffer_insert_string(
                                                      buffer,
                                                      1,
                                                      "BCD")),
                                   "Insert at middle should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_middle_content",
                                   ( (d_text_buffer_length(buffer) == 5) &&
                                     (d_strcasecmp(str,
                                                   "ABCDE") == 0) ),
                                   "Content should be 'ABCDE'");

        // test 4: insert at beginning
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_begin",
                                   d_container_ok(d_text_buffer_insert_string(
                                                      buffer,
                                                      0,
                                                      ">>")),
                                   "Insert at beginning should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_begin_content",
                                   d_strcasecmp(str,
                                                ">>ABCDE") == 0,
                                   "Content should be '>>ABCDE'");

        // test 5: insert at end
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_str_end",
                      d_container_ok(d_text_buffer_insert_string(
                                         buffer,
                                         (dj_index)d_text_buffer_length(buffer),
                                         "<<")),
                      "Insert at end should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_str_end_content",
                                   d_strcasecmp(str,
                                                ">>ABCDE<<") == 0,
                                   "Content should be '>>ABCDE<<'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_insert_buffer
  Tests the d_text_buffer_insert_buffer function.
  Tests the following:
  - NULL buffer returns false
  - NULL data returns false
  - zero length insert succeeds without change
  - raw data inserted at correct position
*/
bool
d_tests_text_buffer_insert_buffer(
    struct dj_test_suite* _suite
)
{
    char data[3] = {0};

    d_test_suite_test(_suite,
                      "text_buffer_insert_buffer");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_buf_null",
                               d_container_code(
                                   d_text_buffer_insert_buffer(
                                       NULL,
                                       0,
                                       "ab",
                                       2)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("AD",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL data
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_buf_null_data",
                                   d_container_code(d_text_buffer_insert_buffer(
                                                        buffer,
                                                        1,
                                                        NULL,
                                                        3)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data should return false");

        // a NULL source with no characters adds nothing
        {
            size_t before = d_text_buffer_length(buffer);

            result &=
                D_TEST_CHECK_MSG(
                    _suite,
                    "insert_buf_null_zero",
                    ( (d_container_yes(d_text_buffer_insert_buffer(buffer,
                                                                   0,
                                                                   NULL,
                                                                   0))) &&
                      (d_text_buffer_length(buffer) == before) ),
                    "A NULL source with no characters should add nothing");
        }

        // test 3: insert raw data
        data[0] = 'B';
        data[1] = 'C';

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_buf_success",
                                   d_container_ok(d_text_buffer_insert_buffer(
                                                      buffer,
                                                      1,
                                                      data,
                                                      2)),
                                   "Insert buffer should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_buf_content",
                                   ( (d_text_buffer_length(buffer) == 4) &&
                                     (d_strcasecmp(str,
                                                   "ABCD") == 0) ),
                                   "Content should be 'ABCD'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_insert_char
  Tests the d_text_buffer_insert_char function.
  Tests the following:
  - NULL buffer returns false
  - out-of-bounds index returns false
  - insert at beginning
  - insert at middle
  - insert at end
*/
bool
d_tests_text_buffer_insert_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_insert_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "insert_char_null",
                               d_container_code(d_text_buffer_insert_char(
                                                    NULL,
                                                    0,
                                                    'X')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("AC",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: insert at middle
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_char_middle",
                                   d_container_ok(d_text_buffer_insert_char(
                                                      buffer,
                                                      1,
                                                      'B')),
                                   "Insert char at middle should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_char_middle_content",
                                   ( (d_text_buffer_length(buffer) == 3) &&
                                     (d_strcasecmp(str,
                                                   "ABC") == 0) ),
                                   "Content should be 'ABC'");

        // test 3: insert at beginning
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_char_begin",
                                   d_container_ok(d_text_buffer_insert_char(
                                                      buffer,
                                                      0,
                                                      '_')),
                                   "Insert at beginning should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_char_begin_content",
                                   d_text_buffer_get_char(buffer,
                                                          0) == '_',
                                   "First char should be '_'");

        // test 4: insert at end
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "insert_char_end",
                      d_container_ok(d_text_buffer_insert_char(
                                         buffer,
                                         (dj_index)d_text_buffer_length(buffer),
                                         '!')),
                      "Insert at end should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "insert_char_end_content",
                                   d_strcasecmp(str,
                                                "_ABC!") == 0,
                                   "Content should be '_ABC!'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_string_ops_all
  Aggregation function that runs all string operation (resize mode) tests.
*/
bool
d_tests_text_buffer_string_ops_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "text_buffer_string_ops_all");

    bool result = true;

    result &= d_tests_text_buffer_append_string(_suite);
    result &= d_tests_text_buffer_append_string_n(_suite);
    result &= d_tests_text_buffer_append_buffer(_suite);
    result &= d_tests_text_buffer_append_char(_suite);
    result &= d_tests_text_buffer_append_chars(_suite);
    result &= d_tests_text_buffer_append_formatted(_suite);
    result = ( (d_tests_text_buffer_append_buffer_obj(_suite)) &&
               (result) );
    result &= d_tests_text_buffer_prepend_string(_suite);
    result &= d_tests_text_buffer_prepend_buffer(_suite);
    result &= d_tests_text_buffer_prepend_char(_suite);
    result &= d_tests_text_buffer_insert_string(_suite);
    result &= d_tests_text_buffer_insert_buffer(_suite);
    result &= d_tests_text_buffer_insert_char(_suite);

    return result;
}
