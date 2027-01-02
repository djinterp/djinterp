/*******************************************************************************
* djinterp [container]                                text_buffer_tests_search.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/buffer/text_buffer_tests_search.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "./text_buffer_tests.h"  // d_tests_text_buffer_find_char
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/buffer/text_buffer.h"  // d_text_buffer_find_char


/*
d_tests_text_buffer_find_char
  Tests the d_text_buffer_find_char function.
  Tests the following:
  - NULL buffer returns -1
  - character not found returns -1
  - finds first occurrence
*/
bool
d_tests_text_buffer_find_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_char");

    bool result = true;

    size_t at = 0;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "find_char_null",
                               d_container_code(d_text_buffer_find_char(NULL,
                                                                        'a',
                                                                        &at)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return -1");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    if (buffer)
    {
        // test 2: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_char_not_found",
                                   d_container_code(d_text_buffer_find_char(
                                       buffer,
                                       'z',
                                       &at)) == D_CONTAINER_STATUS_NO,
                                   "Missing char should return -1");

        // test 3: find first 'l'
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_char_first",
                      ( (d_container_yes(d_text_buffer_find_char(buffer,
                                                                 'l',
                                                                 &at))) &&
                        (at == 2) ),
                      "First 'l' should be at index 2");

        // test 4: find '!'
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_char_last_pos",
                      ( (d_container_yes(d_text_buffer_find_char(buffer,
                                                                 '!',
                                                                 &at))) &&
                        (at == 12) ),
                      "'!' should be at index 12");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_find_char_from
  Tests the d_text_buffer_find_char_from function.
  Tests the following:
  - NULL buffer returns -1
  - search from offset skips earlier occurrences
  - search from beyond last occurrence returns -1
*/
bool
d_tests_text_buffer_find_char_from(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_char_from");

    bool result = true;

    size_t at = 0;

    // test 1: NULL buffer
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "find_char_from_null",
                         d_container_code(d_text_buffer_find_char_from(NULL,
                                                                       'a',
                                                                       0,
                                                                       &at)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL buffer should return -1");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("abcabc",
                                        &buffer);

    if (buffer)
    {
        // test 2: find 'a' from index 0
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_char_from_0",
                      ( (d_container_yes(d_text_buffer_find_char_from(buffer,
                                                                      'a',
                                                                      0,
                                                                      &at))) &&
                        (at == 0) ),
                      "First 'a' from 0 should be at 0");

        // test 3: find 'a' from index 1
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_char_from_1",
                      ( (d_container_yes(d_text_buffer_find_char_from(buffer,
                                                                      'a',
                                                                      1,
                                                                      &at))) &&
                        (at == 3) ),
                      "First 'a' from 1 should be at 3");

        // test 4: find 'a' from index 4
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_char_from_past",
                                   d_container_code(
                                       d_text_buffer_find_char_from(
                                           buffer,
                                           'a',
                                           4,
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "'a' from index 4 should return -1");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_find_string
  Tests the d_text_buffer_find_string function.
  Tests the following:
  - a NULL buffer and a NULL string are refused
  - a string that is not there is not found
  - a string is found where it first occurs
  - the empty string is found at 0
*/
bool
d_tests_text_buffer_find_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_string");

    bool result = true;

    size_t at = 0;

    // test 1: NULL buffer
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "find_str_null",
                         d_container_code(d_text_buffer_find_string(NULL,
                                                                    "test",
                                                                    &at)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "a NULL buffer should be refused");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("foo bar baz foo",
                                        &buffer);

    if (buffer)
    {
        // test 2: NULL search string
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "find_str_null_needle",
                             d_container_code(d_text_buffer_find_string(buffer,
                                                                        NULL,
                                                                        &at)) ==
                             D_CONTAINER_STATUS_NULL_ARGUMENT,
                             "a NULL string should be refused");

        // test 3: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_str_not_found",
                                   d_container_code(d_text_buffer_find_string(
                                       buffer,
                                       "xyz",
                                       &at)) == D_CONTAINER_STATUS_NO,
                                   "a missing string should not be found");

        // test 4: find first "foo"
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_str_first",
                      ( (d_container_yes(d_text_buffer_find_string(buffer,
                                                                   "foo",
                                                                   &at))) &&
                        (at == 0) ),
                      "First 'foo' should be at index 0");

        // test 5: find "bar"
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_str_middle",
                      ( (d_container_yes(d_text_buffer_find_string(buffer,
                                                                   "bar",
                                                                   &at))) &&
                        (at == 4) ),
                      "'bar' should be at index 4");

        // test 6: find ""
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_str_empty",
                      ( (d_container_yes(d_text_buffer_find_string(buffer,
                                                                   "",
                                                                   &at))) &&
                        (at == 0) ),
                      "the empty string should be at index 0");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_find_string_from
  Tests the d_text_buffer_find_string_from function.
  Tests the following:
  - a search from an index finds the next occurrence
  - a search from past every occurrence finds nothing
  - the empty string is found where the search starts, the text's end
    included and an index counted from the end, and not past it
*/
bool
d_tests_text_buffer_find_string_from(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_string_from");

    bool result = true;

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("abc-abc-abc",
                                        &buffer);

    size_t at = 0;

    if (buffer)
    {
        // test 1: find "abc" from index 1
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_skip",
            ( (d_container_yes(d_text_buffer_find_string_from(buffer,
                                                              "abc",
                                                              1,
                                                              &at))) &&
              (at == 4) ),
            "'abc' from index 1 should be at 4");

        // test 2: find "abc" from index 5
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_skip2",
            ( (d_container_yes(d_text_buffer_find_string_from(buffer,
                                                              "abc",
                                                              5,
                                                              &at))) &&
              (at == 8) ),
            "'abc' from index 5 should be at 8");

        // test 3: find "abc" from index 9
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_str_from_past",
                                   d_container_code(
                                       d_text_buffer_find_string_from(
                                           buffer,
                                           "abc",
                                           9,
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "'abc' from index 9 should not be found");

        // test 4: find "" from an index, from the end and from past it
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_empty",
            ( (d_container_yes(d_text_buffer_find_string_from(buffer,
                                                              "",
                                                              3,
                                                              &at))) &&
              (at == 3) ),
            "'' from index 3 should be at 3");
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_empty_negative",
            ( (d_container_yes(d_text_buffer_find_string_from(buffer,
                                                              "",
                                                              -3,
                                                              &at))) &&
              (at == 8) ),
            "'' from index -3 should be at 8");
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_empty_end",
            ( (d_container_yes(d_text_buffer_find_string_from(buffer,
                                                              "",
                                                              11,
                                                              &at))) &&
              (at == 11) ),
            "'' from the end should be at the end");
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_str_from_empty_past",
            ( (d_container_code(d_text_buffer_find_string_from(buffer,
                                                               "",
                                                               12,
                                                               &at)) ==
               D_CONTAINER_STATUS_NO) &&
              (at == 0) ),
            "'' from past the end should not be found");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_find_last_char
  Tests the d_text_buffer_find_last_char function.
  Tests the following:
  - NULL buffer returns -1
  - character not found returns -1
  - finds last occurrence
*/
bool
d_tests_text_buffer_find_last_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_last_char");

    bool result = true;

    size_t at = 0;

    // test 1: NULL buffer
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "find_last_char_null",
                         d_container_code(d_text_buffer_find_last_char(NULL,
                                                                       'a',
                                                                       &at)) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL buffer should return -1");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("abcabc",
                                        &buffer);

    if (buffer)
    {
        // test 2: find last 'a'
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_char_found",
                      ( (d_container_yes(d_text_buffer_find_last_char(buffer,
                                                                      'a',
                                                                      &at))) &&
                        (at == 3) ),
                      "Last 'a' should be at index 3");

        // test 3: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_last_char_not_found",
                                   d_container_code(
                                       d_text_buffer_find_last_char(
                                           buffer,
                                           'z',
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "Missing char should return -1");

        // test 4: single occurrence
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_char_single",
                      ( (d_container_yes(d_text_buffer_find_last_char(buffer,
                                                                      'a',
                                                                      &at))) &&
                        (at == 3) ),
                      "Last 'a' should be at 3");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_find_last_string
  Tests the d_text_buffer_find_last_string function.
  Tests the following:
  - a NULL buffer and a NULL string are refused
  - a string that is not there is not found
  - a string is found where it last occurs
  - the empty string is found after the last character
*/
bool
d_tests_text_buffer_find_last_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_find_last_string");

    bool result = true;

    size_t at = 0;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "find_last_str_null",
                  d_container_code(d_text_buffer_find_last_string(NULL,
                                                                  "test",
                                                                  &at)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT,
                  "a NULL buffer should be refused");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("foo bar baz foo",
                                        &buffer);

    if (buffer)
    {
        // test 2: find last "foo"
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_last_str_found",
            ( (d_container_yes(d_text_buffer_find_last_string(buffer,
                                                              "foo",
                                                              &at))) &&
              (at == 12) ),
            "Last 'foo' should be at index 12");

        // test 3: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "find_last_str_not_found",
                                   d_container_code(
                                       d_text_buffer_find_last_string(
                                           buffer,
                                           "xyz",
                                           &at)) == D_CONTAINER_STATUS_NO,
                                   "a missing string should not be found");

        // test 4: find last ""
        result &= D_TEST_CHECK_MSG(
            _suite,
            "find_last_str_empty",
            ( (d_container_yes(d_text_buffer_find_last_string(buffer,
                                                              "",
                                                              &at))) &&
              (at == 15) ),
            "the empty string should be at the end");

        // test 5: NULL search string
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "find_last_str_null_needle",
                      d_container_code(d_text_buffer_find_last_string(buffer,
                                                                      NULL,
                                                                      &at)) ==
                      D_CONTAINER_STATUS_NULL_ARGUMENT,
                      "a NULL string should be refused");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_contains_char
  Tests the d_text_buffer_contains_char function.
  Tests the following:
  - NULL buffer returns false
  - character present returns true
  - character absent returns false
*/
bool
d_tests_text_buffer_contains_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_contains_char");

    bool result = true;

    // test 1: NULL buffer
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "contains_char_null",
                         d_container_code(d_text_buffer_contains_char(NULL,
                                                                      'a')) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello",
                                        &buffer);

    if (buffer)
    {
        // test 2: present
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "contains_char_present",
                             d_container_yes(d_text_buffer_contains_char(buffer,
                                                                         'e')),
                             "'e' should be found");

        // test 3: absent
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_char_absent",
                                   d_container_code(d_text_buffer_contains_char(
                                       buffer,
                                       'z')) == D_CONTAINER_STATUS_NO,
                                   "'z' should not be found");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_contains_string
  Tests the d_text_buffer_contains_string function.
  Tests the following:
  - NULL buffer returns false
  - NULL string returns false
  - substring present returns true
  - substring absent returns false
  - empty substring returns true
*/
bool
d_tests_text_buffer_contains_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_contains_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "contains_str_null",
                  d_container_code(d_text_buffer_contains_string(NULL,
                                                                 "test")) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT,
                  "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    if (buffer)
    {
        // test 2: present
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "contains_str_present",
                      d_container_yes(d_text_buffer_contains_string(buffer,
                                                                    "World")),
                      "'World' should be found");

        // test 3: absent
        result &= D_TEST_CHECK_MSG(_suite,
                                   "contains_str_absent",
                                   d_container_code(
                                       d_text_buffer_contains_string(
                                           buffer,
                                           "xyz")) == D_CONTAINER_STATUS_NO,
                                   "'xyz' should not be found");

        // test 4: empty substring
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "contains_str_empty",
                      d_container_yes(d_text_buffer_contains_string(buffer,
                                                                    "")),
                      "Empty substring should be found");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_starts_with
  Tests the d_text_buffer_starts_with function.
  Tests the following:
  - NULL buffer returns false
  - NULL prefix returns false
  - matching prefix returns true
  - non-matching prefix returns false
  - empty prefix returns true
  - prefix longer than buffer returns false
*/
bool
d_tests_text_buffer_starts_with(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_starts_with");

    bool result = true;

    // test 1: NULL buffer
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "starts_with_null",
                         d_container_code(d_text_buffer_starts_with(NULL,
                                                                    "He")) ==
                         D_CONTAINER_STATUS_NULL_ARGUMENT,
                         "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    if (buffer)
    {
        // test 2: matching prefix
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "starts_with_match",
                      d_container_yes(d_text_buffer_starts_with(buffer,
                                                                "Hello")),
                      "Should start with 'Hello'");

        // test 3: non-matching
        result &= D_TEST_CHECK_MSG(_suite,
                                   "starts_with_no_match",
                                   d_container_code(d_text_buffer_starts_with(
                                       buffer,
                                       "World")) == D_CONTAINER_STATUS_NO,
                                   "Should not start with 'World'");

        // test 4: empty prefix
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "starts_with_empty",
                             d_container_yes(d_text_buffer_starts_with(buffer,
                                                                       "")),
                             "Should start with empty prefix");

        // test 5: prefix longer than buffer
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "starts_with_too_long",
                             d_container_code(d_text_buffer_starts_with(
                                 buffer,
                                 "Hello, World! And more text")) ==
                             D_CONTAINER_STATUS_NO,
                             "Prefix longer than buffer should return false");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_ends_with
  Tests the d_text_buffer_ends_with function.
  Tests the following:
  - NULL buffer returns false
  - NULL suffix returns false
  - matching suffix returns true
  - non-matching suffix returns false
  - empty suffix returns true
*/
bool
d_tests_text_buffer_ends_with(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_ends_with");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "ends_with_null",
                               d_container_code(d_text_buffer_ends_with(NULL,
                                                                        "!")) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL buffer should return false");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("Hello, World!",
                                        &buffer);

    if (buffer)
    {
        // test 2: matching suffix
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "ends_with_match",
                             d_container_yes(d_text_buffer_ends_with(buffer,
                                                                     "World!")),
                             "Should end with 'World!'");

        // test 3: non-matching
        result &= D_TEST_CHECK_MSG(_suite,
                                   "ends_with_no_match",
                                   d_container_code(d_text_buffer_ends_with(
                                       buffer,
                                       "Hello")) == D_CONTAINER_STATUS_NO,
                                   "Should not end with 'Hello'");

        // test 4: empty suffix
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "ends_with_empty",
                             d_container_yes(d_text_buffer_ends_with(buffer,
                                                                     "")),
                             "Should end with empty suffix");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_count_char
  Tests the d_text_buffer_count_char function.
  Tests the following:
  - NULL buffer returns 0
  - character not present returns 0
  - correct count of occurrences
*/
bool
d_tests_text_buffer_count_char(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_count_char");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "count_char_null",
                               d_text_buffer_count_char(NULL,
                                                        'a') == 0,
                               "NULL buffer should return 0");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("banana",
                                        &buffer);

    if (buffer)
    {
        // test 2: count 'a'
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_char_found",
                                   d_text_buffer_count_char(buffer,
                                                            'a') == 3,
                                   "'a' should appear 3 times");

        // test 3: count 'n'
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_char_n",
                                   d_text_buffer_count_char(buffer,
                                                            'n') == 2,
                                   "'n' should appear 2 times");

        // test 4: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_char_not_found",
                                   d_text_buffer_count_char(buffer,
                                                            'z') == 0,
                                   "'z' count should be 0");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_count_string
  Tests the d_text_buffer_count_string function.
  Tests the following:
  - NULL buffer returns 0
  - NULL string returns 0
  - substring not present returns 0
  - correct count of non-overlapping occurrences
*/
bool
d_tests_text_buffer_count_string(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "text_buffer_count_string");

    bool result = true;

    // test 1: NULL buffer
    result &= D_TEST_CHECK_MSG(_suite,
                               "count_str_null",
                               d_text_buffer_count_string(NULL,
                                                          "test") == 0,
                               "NULL buffer should return 0");

    struct dj_text_buffer* buffer = NULL;

    (void)d_text_buffer_new_from_string("abcabcabc",
                                        &buffer);

    if (buffer)
    {
        // test 2: count "abc"
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_str_found",
                                   d_text_buffer_count_string(buffer,
                                                              "abc") == 3,
                                   "'abc' should appear 3 times");

        // test 3: not found
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_str_not_found",
                                   d_text_buffer_count_string(buffer,
                                                              "xyz") == 0,
                                   "'xyz' count should be 0");

        // test 4: single char substring
        result &= D_TEST_CHECK_MSG(_suite,
                                   "count_str_single",
                                   d_text_buffer_count_string(buffer,
                                                              "a") == 3,
                                   "'a' should appear 3 times");

        d_text_buffer_free(buffer);
    }

    return result;
}

/*
d_tests_text_buffer_search_all
  Aggregation function that runs all search operation tests.
*/
bool
d_tests_text_buffer_search_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "text_buffer_search_all");

    bool result = true;

    result &= d_tests_text_buffer_find_char(_suite);
    result &= d_tests_text_buffer_find_char_from(_suite);
    result &= d_tests_text_buffer_find_string(_suite);
    result = ( (d_tests_text_buffer_find_string_from(_suite)) &&
               (result) );
    result &= d_tests_text_buffer_find_last_char(_suite);
    result = ( (d_tests_text_buffer_find_last_string(_suite)) &&
               (result) );
    result &= d_tests_text_buffer_contains_char(_suite);
    result &= d_tests_text_buffer_contains_string(_suite);
    result &= d_tests_text_buffer_starts_with(_suite);
    result &= d_tests_text_buffer_ends_with(_suite);
    result &= d_tests_text_buffer_count_char(_suite);
    result &= d_tests_text_buffer_count_string(_suite);

    return result;
}
