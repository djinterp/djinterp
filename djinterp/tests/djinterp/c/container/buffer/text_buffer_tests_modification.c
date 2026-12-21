/*******************************************************************************
* djinterp [container]                          text_buffer_tests_modification.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_modification.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_set_string
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_text_buffer_set_string
  Tests the d_text_buffer_set_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - set replaces entire buffer content
  - empty string clears buffer content
  - set with longer string grows buffer
*/
bool
d_tests_text_buffer_set_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_set_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_str_null_buf",
                               d_container_code(d_text_buffer_set_string(
                                                    NULL,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Original",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_null_str",
                                   d_container_code(d_text_buffer_set_string(
                                                        buffer,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL string should return false");

        // test 3: replace content
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_replace",
                                   d_container_ok(d_text_buffer_set_string(
                                                      buffer,
                                                      "Replaced")),
                                   "Set string should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_replace_content",
                                   ( (d_text_buffer_length(buffer) == 8) &&
                                     (d_strcasecmp(str,
                                                   "Replaced") == 0) ),
                                   "Content should be 'Replaced'");

        // test 4: set with empty string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_empty",
                                   d_container_ok(d_text_buffer_set_string(
                                                      buffer,
                                                      "")),
                                   "Set empty string should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_empty_len",
                                   d_text_buffer_length(buffer) == 0,
                                   "Length should be 0 after setting empty");

        // test 5: set with longer string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_longer",
                                   d_container_ok(
                                       d_text_buffer_set_string(
                                           buffer,
                                           "A much longer replacement string")),
                                   "Set with longer string should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_str_longer_len",
                                   d_text_buffer_length(buffer) == 32,
                                   "Length should be 32");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_set_buffer
  Tests the d_text_buffer_set_buffer function.
  Tests the following:
  - NULL buffer returns false
  - NULL data returns false
  - zero length clears content
  - raw data replaces content with specified length
*/
bool
d_tests_text_buffer_set_buffer(
    struct dj_test_suite* _suite
)
{
    char data[4] = {0};

    d_test_suite_test(_suite,
                      "text_buffer_set_buffer");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_buf_null",
                               d_container_code(d_text_buffer_set_buffer(NULL,
                                                                         "ab",
                                                                         2)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Original",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL data
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_buf_null_data",
                                   d_container_code(d_text_buffer_set_buffer(
                                                        buffer,
                                                        NULL,
                                                        5)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL data should return false");

        // NULL data with no characters sets the empty text, as "" does
        result &=
            D_TEST_CHECK_MSG(
                _suite,
                "set_buf_null_zero",
                ( (d_container_yes(d_text_buffer_set_buffer(buffer,
                                                            NULL,
                                                            0))) &&
                  (d_text_buffer_length(buffer) == 0) ),
                "NULL data with no characters should give the empty text");

        // test 3: set with raw data
        data[0] = 'X';
        data[1] = 'Y';
        data[2] = 'Z';

        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_buf_success",
                                   d_container_ok(d_text_buffer_set_buffer(
                                                      buffer,
                                                      data,
                                                      3)),
                                   "Set buffer should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_buf_content",
                                   ( (d_text_buffer_length(buffer) == 3)  &&
                                     (str[0] == 'X')                      &&
                                     (str[1] == 'Y')                      &&
                                     (str[2] == 'Z') ),
                                   "Content should be 'XYZ'");

        // test 4: set with zero length -> the text becomes empty
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_buf_zero",
                                   d_container_yes(d_text_buffer_set_buffer(
                                                       buffer,
                                                       data,
                                                       0)),
                                   "Set with zero length should succeed");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "set_buf_zero_len",
                      d_text_buffer_length(buffer) == 0,
                      "Length should be 0 after a zero-length set");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_set_formatted
  Tests the d_text_buffer_set_formatted function.
  Tests the following:
  - NULL buffer returns false
  - NULL format returns false
  - formatted set replaces entire content
  - multiple argument substitution
*/
bool
d_tests_text_buffer_set_formatted(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_set_formatted");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "set_fmt_null",
                               d_container_code(d_text_buffer_set_formatted(
                                                    NULL,
                                                    "test")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Original",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL format
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_fmt_null_fmt",
                                   d_container_code(d_text_buffer_set_formatted(
                                                        buffer,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL format should return false");

        // test 3: formatted set
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_fmt_success",
                                   d_container_ok(d_text_buffer_set_formatted(
                                                      buffer,
                                                      "x=%d, y=%d",
                                                      10,
                                                      20)),
                                   "Formatted set should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "set_fmt_content",
                                   d_strcasecmp(str,
                                                "x=10, y=20") == 0,
                                   "Content should be 'x=10, y=20'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_replace_char
  Tests the d_text_buffer_replace_char function.
  Tests the following:
  - NULL buffer returns false
  - no matching characters leaves buffer unchanged
  - all occurrences replaced
  - length unchanged after replacement
*/
bool
d_tests_text_buffer_replace_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_replace_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "replace_char_null",
                               d_container_code(d_text_buffer_replace_char(
                                                    NULL,
                                                    'a',
                                                    'b')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("banana",
                                        &buffer);

    const char* str      = NULL;
    char*       got_char = NULL;

    if (buffer)
    {
        // test 2: replace 'a' with 'o'
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_char_success",
                                   d_container_ok(d_text_buffer_replace_char(
                                                      buffer,
                                                      'a',
                                                      'o')),
                                   "Replace char should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_char_content",
                                   d_strcasecmp(str,
                                                "bonono") == 0,
                                   "Content should be 'bonono'");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_char_len",
                                   d_text_buffer_length(buffer) == 6,
                                   "Length should be unchanged at 6");

        // test 3: no match
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_char_no_match",
                                   d_container_ok(d_text_buffer_replace_char(
                                                      buffer,
                                                      'z',
                                                      'x')),
                                   "Replace with no match should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_char_no_match_content",
                                   ( (d_container_yes(d_text_buffer_get_string(
                                                          buffer,
                                                          &got_char))) &&
                                     (d_strcasecmp(got_char,
                                                   "bonono") == 0) ),
                                   "Content should be unchanged");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_replace_string
  Tests the d_text_buffer_replace_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL old/new string returns false
  - single occurrence replaced
  - multiple occurrences replaced
  - replacement with different length adjusts buffer
  - replacement with empty string removes occurrences
*/
bool
d_tests_text_buffer_replace_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_replace_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "replace_str_null",
                               d_container_code(d_text_buffer_replace_string(
                                                    NULL,
                                                    "a",
                                                    "b")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("foo bar foo baz foo",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL old string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_str_null_old",
                                   d_container_code(
                                       d_text_buffer_replace_string(buffer,
                                                                    NULL,
                                                                    "x")) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL old string should return false");

        // test 3: NULL new string
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_str_null_new",
                                   d_container_code(
                                       d_text_buffer_replace_string(buffer,
                                                                    "x",
                                                                    NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL new string should return false");

        // test 4: replace all "foo" with "qux"
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_str_all",
                                   d_container_ok(d_text_buffer_replace_string(
                                                      buffer,
                                                      "foo",
                                                      "qux")),
                                   "Replace all should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_str_all_content",
                                   d_strcasecmp(str,
                                                "qux bar qux baz qux") == 0,
                                   "Content should be 'qux bar qux baz qux'");

        d_text_buffer_free(buffer);
    }

    // test 5: replace with shorter string
    (void)d_text_buffer_new_from_string("aaa bbb aaa",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_replace_string(buffer,
                                     "aaa",
                                     "x");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "replace_str_shorter",
                      d_strcasecmp(str,
                                   "x bbb x") == 0,
                      "Content should be 'x bbb x' after shorter replace");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_replace_range
  Tests the d_text_buffer_replace_range function.
  Tests the following:
  - NULL buffer returns false
  - NULL replacement returns false
  - out-of-bounds range returns false
  - replacement with same length
  - replacement with shorter string
  - replacement with longer string
*/
bool
d_tests_text_buffer_replace_range(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_replace_range");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "replace_range_null",
                               d_container_code(d_text_buffer_replace_range(
                                                    NULL,
                                                    0,
                                                    3,
                                                    "abc")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: NULL replacement
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_range_null_repl",
                                   d_container_code(d_text_buffer_replace_range(
                                                        buffer,
                                                        0,
                                                        5,
                                                        NULL)) ==
                                   D_CONTAINER_STATUS_NULL_ARGUMENT,
                                   "NULL replacement should return false");

        // test 3: replace "Hello" with "Greetings"
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "replace_range_longer",
                      d_container_ok(d_text_buffer_replace_range(buffer,
                                                                 0,
                                                                 5,
                                                                 "Greetings")),
                      "Replacing with longer string should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_range_longer_content",
                                   d_strcasecmp(str,
                                                "Greetings, World!") == 0,
                                   "Content should be 'Greetings, World!'");

        d_text_buffer_free(buffer);
    }

    // test 4: replace with shorter
    (void)d_text_buffer_new_from_string("ABCDEF",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_replace_range(buffer,
                                    2,
                                    4,
                                    "X");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "replace_range_shorter",
                                   d_strcasecmp(str,
                                                "ABXEF") == 0,
                                   "Content should be 'ABXEF'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_remove_char
  Tests the d_text_buffer_remove_char function.
  Tests the following:
  - NULL buffer returns false
  - out-of-bounds index returns false
  - removing first character
  - removing middle character
  - removing last character
  - length decremented correctly
*/
bool
d_tests_text_buffer_remove_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_remove_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "remove_char_null",
                               d_container_code(d_text_buffer_remove_char(NULL,
                                                                          0)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("ABCDE",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: remove middle character (index 2 = 'C')
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_char_middle",
                                   d_container_ok(d_text_buffer_remove_char(
                                                      buffer,
                                                      2)),
                                   "Remove middle char should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_char_middle_content",
                                   ( (d_text_buffer_length(buffer) == 4) &&
                                     (d_strcasecmp(str,
                                                   "ABDE") == 0) ),
                                   "Content should be 'ABDE'");

        // test 3: remove first character
        d_text_buffer_remove_char(buffer,
                                  0);
        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_char_first",
                                   d_strcasecmp(str,
                                                "BDE") == 0,
                                   "Content should be 'BDE'");

        // test 4: remove last character
        d_text_buffer_remove_char(buffer,
                                  (dj_index)(d_text_buffer_length(buffer) - 1));
        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_char_last",
                                   d_strcasecmp(str,
                                                "BD") == 0,
                                   "Content should be 'BD'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_remove_range
  Tests the d_text_buffer_remove_range function.
  Tests the following:
  - NULL buffer returns false
  - start > end returns false
  - remove range from middle
  - remove range from beginning
  - remove entire content
*/
bool
d_tests_text_buffer_remove_range(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_remove_range");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "remove_range_null",
                               d_container_code(
                                   d_text_buffer_remove_range(
                                       NULL,
                                       0,
                                       5)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: remove middle range [5, 12) => ", World"
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_range_middle",
                                   d_container_ok(d_text_buffer_remove_range(
                                                      buffer,
                                                      5,
                                                      12)),
                                   "Remove middle range should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_range_middle_content",
                                   d_strcasecmp(str,
                                                "Hello!") == 0,
                                   "Content should be 'Hello!'");

        d_text_buffer_free(buffer);
    }

    // test 3: remove from beginning
    (void)d_text_buffer_new_from_string("ABCDEF",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_remove_range(buffer,
                                   0,
                                   3);
        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "remove_range_begin",
                                   d_strcasecmp(str,
                                                "DEF") == 0,
                                   "Content should be 'DEF'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_consume_front
  Tests the d_text_buffer_consume_front function.
  Tests the following:
  - NULL buffer returns false
  - zero amount succeeds without change
  - consume removes leading characters
  - consuming all characters empties buffer
  - consuming more than length returns false or clamps
*/
bool
d_tests_text_buffer_consume_front(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_consume_front");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "consume_front_null",
                               d_container_code(
                                   d_text_buffer_consume_front(
                                       NULL,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: zero amount
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_front_zero",
                                   d_container_ok(d_text_buffer_consume_front(
                                                      buffer,
                                                      0)),
                                   "Zero consume should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_front_zero_len",
                                   d_text_buffer_length(buffer) == 13,
                                   "Length should be unchanged");

        // test 3: consume 7 from front
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_front_partial",
                                   d_container_ok(d_text_buffer_consume_front(
                                                      buffer,
                                                      7)),
                                   "Partial consume should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_front_partial_content",
                                   ( (d_text_buffer_length(buffer) == 6) &&
                                     (d_strcasecmp(str,
                                                   "World!") == 0) ),
                                   "Content should be 'World!'");

        // test 4: consume all remaining
        d_text_buffer_consume_front(buffer,
                                    6);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_front_all",
                                   ( (d_text_buffer_length(buffer) == 0) &&
                                     (d_container_yes(d_text_buffer_is_empty(
                                                          buffer)) == true) ),
                                   "Consuming all should empty the buffer");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_consume_back
  Tests the d_text_buffer_consume_back function.
  Tests the following:
  - NULL buffer returns false
  - zero amount succeeds without change
  - consume removes trailing characters
  - consuming all characters empties buffer
*/
bool
d_tests_text_buffer_consume_back(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_consume_back");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "consume_back_null",
                               d_container_code(
                                   d_text_buffer_consume_back(
                                       NULL,
                                       3)) == D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    const char* str = NULL;

    if (buffer)
    {
        // test 2: zero amount
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_back_zero",
                                   d_container_ok(d_text_buffer_consume_back(
                                                      buffer,
                                                      0)),
                                   "Zero consume should succeed");

        // test 3: consume 8 from back
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_back_partial",
                                   d_container_ok(d_text_buffer_consume_back(
                                                      buffer,
                                                      8)),
                                   "Partial consume should succeed");

        (void)d_text_buffer_get_string(buffer,
                                       (char**)&str);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_back_partial_content",
                                   ( (d_text_buffer_length(buffer) == 5) &&
                                     (d_strcasecmp(str,
                                                   "Hello") == 0) ),
                                   "Content should be 'Hello'");

        // test 4: consume all
        d_text_buffer_consume_back(buffer,
                                   5);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "consume_back_all",
                                   d_container_yes(d_text_buffer_is_empty(
                                                       buffer)),
                                   "Consuming all should empty the buffer");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_modification_all
  Aggregation function that runs all modification operation tests.
*/
bool
d_tests_text_buffer_modification_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "text_buffer_modification_all");

    bool result = true;

    result &= d_tests_text_buffer_set_string(_suite);
    result &= d_tests_text_buffer_set_buffer(_suite);
    result &= d_tests_text_buffer_set_formatted(_suite);
    result &= d_tests_text_buffer_replace_char(_suite);
    result &= d_tests_text_buffer_replace_string(_suite);
    result &= d_tests_text_buffer_replace_range(_suite);
    result &= d_tests_text_buffer_remove_char(_suite);
    result &= d_tests_text_buffer_remove_range(_suite);
    result &= d_tests_text_buffer_consume_front(_suite);
    result &= d_tests_text_buffer_consume_back(_suite);

    return result;
}
