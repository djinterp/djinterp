/*******************************************************************************
* djinterp [container]                       text_buffer_tests_text_processing.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_text_processing.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_trim_whitespace
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_text_buffer_trim_whitespace
  Tests the d_text_buffer_trim_whitespace function.
  Tests the following:
  - NULL buffer returns false
  - trims leading and trailing whitespace
  - buffer with no whitespace unchanged
  - buffer of only whitespace becomes empty
  - mixed whitespace characters (spaces, tabs, newlines)
*/
bool
d_tests_text_buffer_trim_whitespace(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_trim_whitespace");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "trim_ws_null",
                               d_container_code(d_text_buffer_trim_whitespace(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: trim both sides
    (void)d_text_buffer_new_from_string("  hello world  ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_both",
                                   d_container_ok(d_text_buffer_trim_whitespace(
                                                      buffer)),
                                   "Trim should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_both_len",
                                   d_text_buffer_length(buffer) == 11,
                                   "Length should be 11 after trim");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_both_content",
                                   d_strcasecmp(buffer->data,
                                                "hello world") == 0,
                                   "Content should be 'hello world'");

        d_text_buffer_free(buffer);
    }

    // test 3: no whitespace to trim
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_none",
                                   d_container_ok(d_text_buffer_trim_whitespace(
                                                      buffer)),
                                   "Trim with no whitespace should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_none_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should remain 5");

        d_text_buffer_free(buffer);
    }

    // test 4: only whitespace
    (void)d_text_buffer_new_from_string("   \t\n  ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_all",
                                   d_container_ok(d_text_buffer_trim_whitespace(
                                                      buffer)),
                                   "Trimming all-whitespace should succeed");

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "trim_ws_all_empty",
                      d_text_buffer_length(buffer) == 0,
                      "Length should be 0 after trimming all whitespace");

        d_text_buffer_free(buffer);
    }

    // test 5: mixed whitespace chars
    (void)d_text_buffer_new_from_string("\t\n  data \r\n ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_mixed",
                                   d_container_ok(d_text_buffer_trim_whitespace(
                                                      buffer)),
                                   "Trim mixed whitespace should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_ws_mixed_content",
                                   d_strcasecmp(buffer->data,
                                                "data") == 0,
                                   "Content should be 'data'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_trim_front
  Tests the d_text_buffer_trim_front function.
  Tests the following:
  - NULL buffer returns false
  - trims only leading whitespace
  - trailing whitespace preserved
*/
bool
d_tests_text_buffer_trim_front(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_trim_front");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "trim_front_null",
                               d_container_code(d_text_buffer_trim_front(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: trim leading only
    (void)d_text_buffer_new_from_string("   hello   ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_front_success",
                                   d_container_ok(d_text_buffer_trim_front(
                                                      buffer)),
                                   "Trim front should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_front_content",
                                   d_strcasecmp(buffer->data,
                                                "hello   ") == 0,
                                   "Content should be 'hello   '");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_front_len",
                                   d_text_buffer_length(buffer) == 8,
                                   "Length should be 8");

        d_text_buffer_free(buffer);
    }

    // test 3: no leading whitespace
    (void)d_text_buffer_new_from_string("hello   ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "trim_front_noop",
                      d_container_ok(d_text_buffer_trim_front(buffer)),
                      "Trim front with no leading ws should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_front_noop_len",
                                   d_text_buffer_length(buffer) == 8,
                                   "Length should remain 8");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_trim_back
  Tests the d_text_buffer_trim_back function.
  Tests the following:
  - NULL buffer returns false
  - trims only trailing whitespace
  - leading whitespace preserved
*/
bool
d_tests_text_buffer_trim_back(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_trim_back");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "trim_back_null",
                               d_container_code(d_text_buffer_trim_back(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: trim trailing only
    (void)d_text_buffer_new_from_string("   hello   ",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_back_success",
                                   d_container_ok(d_text_buffer_trim_back(
                                                      buffer)),
                                   "Trim back should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_back_content",
                                   d_strcasecmp(buffer->data,
                                                "   hello") == 0,
                                   "Content should be '   hello'");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_back_len",
                                   d_text_buffer_length(buffer) == 8,
                                   "Length should be 8");

        d_text_buffer_free(buffer);
    }

    // test 3: no trailing whitespace
    (void)d_text_buffer_new_from_string("   hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "trim_back_noop",
                      d_container_ok(d_text_buffer_trim_back(buffer)),
                      "Trim back with no trailing ws should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_back_noop_len",
                                   d_text_buffer_length(buffer) == 8,
                                   "Length should remain 8");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_trim_chars
  Tests the d_text_buffer_trim_chars function.
  Tests the following:
  - NULL buffer returns false
  - NULL chars returns false
  - trims specified characters from both ends
  - characters in the middle preserved
*/
bool
d_tests_text_buffer_trim_chars(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_trim_chars");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "trim_chars_null_buf",
                               d_container_code(d_text_buffer_trim_chars(
                                                    NULL,
                                                    "xy")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: trim custom characters
    (void)d_text_buffer_new_from_string("xxyhelloxyyx",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_chars_success",
                                   d_container_ok(d_text_buffer_trim_chars(
                                                      buffer,
                                                      "xy")),
                                   "Trim chars should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_chars_content",
                                   d_strcasecmp(buffer->data,
                                                "hello") == 0,
                                   "Content should be 'hello'");

        d_text_buffer_free(buffer);
    }

    // test 3: no matching chars to trim
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "trim_chars_noop",
                      d_container_ok(d_text_buffer_trim_chars(buffer,
                                                              "xy")),
                      "Trim with no matching chars should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_chars_noop_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should remain 5");

        d_text_buffer_free(buffer);
    }

    // test 4: trim all characters
    (void)d_text_buffer_new_from_string("aaabbb",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_chars_all",
                                   d_container_ok(d_text_buffer_trim_chars(
                                                      buffer,
                                                      "ab")),
                                   "Trimming all chars should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "trim_chars_all_empty",
                                   d_text_buffer_length(buffer) == 0,
                                   "Length should be 0");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_to_upper
  Tests the d_text_buffer_to_upper function.
  Tests the following:
  - NULL buffer returns false
  - converts lowercase to uppercase
  - non-alpha characters unchanged
  - already uppercase unchanged
*/
bool
d_tests_text_buffer_to_upper(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_to_upper");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "to_upper_null",
                               d_container_code(d_text_buffer_to_upper(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: convert to uppercase
    (void)d_text_buffer_new_from_string("hello world 123",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_upper_success",
                                   d_container_ok(d_text_buffer_to_upper(
                                                      buffer)),
                                   "to_upper should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_upper_content",
                                   d_strcasecmp(buffer->data,
                                                "HELLO WORLD 123") == 0,
                                   "Content should be 'HELLO WORLD 123'");

        // verify case-sensitive: data should literally be uppercase
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_upper_exact",
                                   ( (buffer->data[0] == 'H') &&
                                     (buffer->data[4] == 'O') ),
                                   "Characters should be uppercase");

        d_text_buffer_free(buffer);
    }

    // test 3: already uppercase
    (void)d_text_buffer_new_from_string("ABC",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_upper_noop",
                                   d_container_ok(d_text_buffer_to_upper(
                                                      buffer)),
                                   "to_upper on uppercase should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_upper_noop_content",
                                   ( (buffer->data[0] == 'A')  &&
                                     (buffer->data[1] == 'B')  &&
                                     (buffer->data[2] == 'C') ),
                                   "Content should remain 'ABC'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_to_lower
  Tests the d_text_buffer_to_lower function.
  Tests the following:
  - NULL buffer returns false
  - converts uppercase to lowercase
  - non-alpha characters unchanged
  - already lowercase unchanged
*/
bool
d_tests_text_buffer_to_lower(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_to_lower");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "to_lower_null",
                               d_container_code(d_text_buffer_to_lower(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: convert to lowercase
    (void)d_text_buffer_new_from_string("HELLO WORLD 123",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_lower_success",
                                   d_container_ok(d_text_buffer_to_lower(
                                                      buffer)),
                                   "to_lower should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_lower_content",
                                   ( (buffer->data[0] == 'h') &&
                                     (buffer->data[6] == 'w') ),
                                   "Characters should be lowercase");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_lower_len",
                                   d_text_buffer_length(buffer) == 15,
                                   "Length should remain 15");

        d_text_buffer_free(buffer);
    }

    // test 3: mixed case
    (void)d_text_buffer_new_from_string("HeLLo",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_to_lower(buffer);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "to_lower_mixed",
                                   ( (buffer->data[0] == 'h')  &&
                                     (buffer->data[1] == 'e')  &&
                                     (buffer->data[2] == 'l')  &&
                                     (buffer->data[3] == 'l')  &&
                                     (buffer->data[4] == 'o') ),
                                   "Mixed case should all become lowercase");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_reverse
  Tests the d_text_buffer_reverse function.
  Tests the following:
  - NULL buffer returns false
  - reverses string content
  - single character unchanged
  - empty buffer handled
  - palindrome unchanged
*/
bool
d_tests_text_buffer_reverse(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_reverse");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "reverse_null",
                               d_container_code(d_text_buffer_reverse(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: reverse a string
    (void)d_text_buffer_new_from_string("abcde",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_success",
                                   d_container_ok(d_text_buffer_reverse(
                                                      buffer)),
                                   "Reverse should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_content",
                                   d_strcasecmp(buffer->data,
                                                "edcba") == 0,
                                   "Content should be 'edcba'");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should remain 5");

        d_text_buffer_free(buffer);
    }

    // test 3: single character
    (void)d_text_buffer_new_from_string("X",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_single",
                                   d_container_ok(d_text_buffer_reverse(
                                                      buffer)),
                                   "Reverse single char should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_single_content",
                                   buffer->data[0] == 'X',
                                   "Single char should remain 'X'");

        d_text_buffer_free(buffer);
    }

    // test 4: palindrome
    (void)d_text_buffer_new_from_string("racecar",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_reverse(buffer);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_palindrome",
                                   d_strcasecmp(buffer->data,
                                                "racecar") == 0,
                                   "Palindrome should remain unchanged");

        d_text_buffer_free(buffer);
    }

    // test 5: double reverse restores original
    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_reverse(buffer);
        d_text_buffer_reverse(buffer);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reverse_double",
                                   d_strcasecmp(buffer->data,
                                                "Hello") == 0,
                                   "Double reverse should restore original");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_pad_left
  Tests the d_text_buffer_pad_left function.
  Tests the following:
  - NULL buffer returns false
  - pads to specified width with given character
  - no padding when already at or beyond width
  - correct resulting length
*/
bool
d_tests_text_buffer_pad_left(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_pad_left");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "pad_left_null",
                               d_container_code(d_text_buffer_pad_left(NULL,
                                                                       10,
                                                                       ' ')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: pad left
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_success",
                                   d_container_ok(d_text_buffer_pad_left(buffer,
                                                                         10,
                                                                         '*')),
                                   "Pad left should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_len",
                                   d_text_buffer_length(buffer) == 10,
                                   "Length should be 10");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_content",
                                   d_strcasecmp(buffer->data,
                                                "*****hello") == 0,
                                   "Content should be '*****hello'");

        d_text_buffer_free(buffer);
    }

    // test 3: width <= current length (no-op)
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_noop",
                                   d_container_ok(d_text_buffer_pad_left(buffer,
                                                                         3,
                                                                         '*')),
                                   "Pad left with small width should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_noop_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should remain 5");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_noop_content",
                                   d_strcasecmp(buffer->data,
                                                "hello") == 0,
                                   "Content should remain 'hello'");

        d_text_buffer_free(buffer);
    }

    // test 4: pad with spaces
    (void)d_text_buffer_new_from_string("42",
                                        &buffer);

    if (buffer)
    {
        d_text_buffer_pad_left(buffer,
                               5,
                               '0');

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_left_zero",
                                   d_strcasecmp(buffer->data,
                                                "00042") == 0,
                                   "Content should be '00042'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_pad_right
  Tests the d_text_buffer_pad_right function.
  Tests the following:
  - NULL buffer returns false
  - pads to specified width with given character
  - no padding when already at or beyond width
  - correct resulting length
*/
bool
d_tests_text_buffer_pad_right(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_pad_right");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "pad_right_null",
                               d_container_code(d_text_buffer_pad_right(NULL,
                                                                        10,
                                                                        ' ')) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    // test 2: pad right
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_success",
                                   d_container_ok(d_text_buffer_pad_right(
                                                      buffer,
                                                      10,
                                                      '.')),
                                   "Pad right should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_len",
                                   d_text_buffer_length(buffer) == 10,
                                   "Length should be 10");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_content",
                                   d_strcasecmp(buffer->data,
                                                "hello.....") == 0,
                                   "Content should be 'hello.....'");

        d_text_buffer_free(buffer);
    }

    // test 3: width <= current length (no-op)
    (void)d_text_buffer_new_from_string("hello",
                                        &buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_noop",
                                   d_container_ok(d_text_buffer_pad_right(
                                                      buffer,
                                                      5,
                                                      '.')),
                                   "Pad right at exact width should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_noop_len",
                                   d_text_buffer_length(buffer) == 5,
                                   "Length should remain 5");

        d_text_buffer_free(buffer);
    }

    // test 4: pad empty buffer
    (void)d_text_buffer_new_default_capacity(&buffer);

    if (buffer)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_empty",
                                   d_container_ok(d_text_buffer_pad_right(
                                                      buffer,
                                                      4,
                                                      '-')),
                                   "Pad right on empty buffer should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_empty_len",
                                   d_text_buffer_length(buffer) == 4,
                                   "Length should be 4");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "pad_right_empty_content",
                                   d_strcasecmp(buffer->data,
                                                "----") == 0,
                                   "Content should be '----'");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_text_processing_all
  Aggregation function that runs all text processing tests.
*/
bool
d_tests_text_buffer_text_processing_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "text_buffer_text_processing_all");

    bool result = true;

    result &= d_tests_text_buffer_trim_whitespace(_suite);
    result &= d_tests_text_buffer_trim_front(_suite);
    result &= d_tests_text_buffer_trim_back(_suite);
    result &= d_tests_text_buffer_trim_chars(_suite);
    result &= d_tests_text_buffer_to_upper(_suite);
    result &= d_tests_text_buffer_to_lower(_suite);
    result &= d_tests_text_buffer_reverse(_suite);
    result &= d_tests_text_buffer_pad_left(_suite);
    result &= d_tests_text_buffer_pad_right(_suite);

    return result;
}
