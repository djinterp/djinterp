/*******************************************************************************
* djinterp [text]                                 str_interp_tests_convenience.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/str_interp_tests_convenience.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.02.26
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./str_interp_tests.h"                                  // corresponding header
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../inc/djinterp/c/text/str_interp.h"          // dj_str_interp_error
#include "../../../../inc/djinterp/c/string_fn.h"                // d_strequals


/******************************************************************************
 * CONVENIENCE FUNCTION TESTS
 *****************************************************************************/

/*
d_tests_str_interp_quick
  Tests d_str_interp_quick for single-call interpolation.
  Tests the following:
  - replaces specifiers from parallel name/value arrays
  - handles multiple name-value pairs
  - handles empty name/value arrays (null-terminated at index 0)
  - returns ERROR_NULL_PARAM for NULL buffer
  - returns ERROR_NULL_PARAM for NULL input
  - returns ERROR_NULL_PARAM for NULL names
  - returns ERROR_NULL_PARAM for NULL values
  - returns ERROR_BUFFER_TOO_SMALL when buffer is insufficient
  - handles no match (arrays have entries but nothing matches)
  - result matches expected string
*/
bool
d_tests_str_interp_quick(
    struct dj_test_suite* _suite
)
{
    /* --- single name-value pair --- */
    enum dj_str_interp_error err              = D_STR_INTERP_SUCCESS;
    char buf[D_TEST_INTERP_BUFFER_SIZE];  // filled before it is read
    bool                     test_single_pair = false;
    {
        const char* names[]  = { "NAME", NULL };
        const char* values[] = { "Bob",  NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "Hi NAME",
                                 names,
                                 values);
        test_single_pair = ( (err == D_STR_INTERP_SUCCESS) &&
                             (d_strequals(buf,
                                          d_strnlen(buf,
                                                    sizeof(buf)),
                                          "Hi Bob",
                                          6)) );
    }

    /* --- multiple pairs --- */
    bool test_multi_pair = false;
    {
        const char* names[]  = { "CITY", "YEAR", NULL };
        const char* values[] = { "Paris", "2026", NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "CITY in YEAR",
                                 names,
                                 values);
        test_multi_pair = ( (err == D_STR_INTERP_SUCCESS) &&
                            (d_strequals(buf,
                                         d_strnlen(buf,
                                                   sizeof(buf)),
                                         "Paris in 2026",
                                         13)) );
    }

    /* --- empty arrays (immediate NULL terminator) --- */
    bool test_empty_arrays = false;
    {
        const char* names[]  = { NULL };
        const char* values[] = { NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "nothing changes",
                                 names,
                                 values);
        test_empty_arrays = ( (err == D_STR_INTERP_SUCCESS) &&
                              (d_strequals(buf,
                                           d_strnlen(buf,
                                                     sizeof(buf)),
                                           "nothing changes",
                                           15)) );
    }

    /* --- NULL buffer --- */
    bool test_null_buf = false;
    {
        const char* names[]  = { "K", NULL };
        const char* values[] = { "V", NULL };

        err = d_str_interp_quick(NULL,
                                 100,
                                 "test",
                                 names,
                                 values);
        test_null_buf = (err == D_STR_INTERP_ERROR_NULL_PARAM);
    }

    /* --- NULL input --- */
    bool test_null_input = false;
    {
        const char* names[]  = { "K", NULL };
        const char* values[] = { "V", NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 NULL,
                                 names,
                                 values);
        test_null_input = (err == D_STR_INTERP_ERROR_NULL_PARAM);
    }

    /* --- NULL names array --- */
    bool test_null_names = false;
    {
        const char* values[] = { "V", NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "test",
                                 NULL,
                                 values);
        test_null_names = (err == D_STR_INTERP_ERROR_NULL_PARAM);
    }

    /* --- NULL values array --- */
    bool test_null_values = false;
    {
        const char* names[] = { "K", NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "test",
                                 names,
                                 NULL);
        test_null_values = (err == D_STR_INTERP_ERROR_NULL_PARAM);
    }

    /* --- buffer too small --- */
    bool test_buf_small = false;
    {
        const char* names[]  = { "X", NULL };
        const char* values[] = { "a very long replacement string", NULL };

        err = d_str_interp_quick(buf,
                                 5,
                                 "X",
                                 names,
                                 values);
        test_buf_small = (err == D_STR_INTERP_ERROR_BUFFER_TOO_SMALL);
    }

    /* --- no match (keys present but don't appear in input) --- */
    bool test_no_match = false;
    {
        const char* names[]  = { "ZZZ", NULL };
        const char* values[] = { "nope", NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "abc",
                                 names,
                                 values);
        test_no_match = ( (err == D_STR_INTERP_SUCCESS) &&
                          (d_strequals(buf,
                                       d_strnlen(buf,
                                                 sizeof(buf)),
                                       "abc",
                                       3)) );
    }

    /* --- verify a more complex interpolation result --- */
    bool test_result = false;
    {
        const char* names[]  = { "GREETING", "TARGET", NULL };
        const char* values[] = { "Hola",     "Mundo",  NULL };

        err = d_str_interp_quick(buf,
                                 sizeof(buf),
                                 "GREETING TARGET!",
                                 names,
                                 values);
        test_result = ( (err == D_STR_INTERP_SUCCESS) &&
                        (d_strequals(buf,
                                     d_strnlen(buf,
                                               sizeof(buf)),
                                     "Hola Mundo!",
                                     11)) );
    }

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "d_str_interp_quick");

    D_TEST_CHECK_MSG(_suite,
                     "single_pair",
                     test_single_pair,
                     "single name-value pair works");
    D_TEST_CHECK_MSG(_suite,
                     "multi_pair",
                     test_multi_pair,
                     "multiple pairs work");
    D_TEST_CHECK_MSG(_suite,
                     "empty_arrays",
                     test_empty_arrays,
                     "empty arrays pass through");
    D_TEST_CHECK_MSG(_suite,
                     "null_buf",
                     test_null_buf,
                     "ERROR_NULL_PARAM for NULL buffer");
    D_TEST_CHECK_MSG(_suite,
                     "null_input",
                     test_null_input,
                     "ERROR_NULL_PARAM for NULL input");
    D_TEST_CHECK_MSG(_suite,
                     "null_names",
                     test_null_names,
                     "ERROR_NULL_PARAM for NULL names");
    D_TEST_CHECK_MSG(_suite,
                     "null_values",
                     test_null_values,
                     "ERROR_NULL_PARAM for NULL values");
    D_TEST_CHECK_MSG(_suite,
                     "buf_small",
                     test_buf_small,
                     "ERROR_BUFFER_TOO_SMALL on overflow");
    D_TEST_CHECK_MSG(_suite,
                     "no_match",
                     test_no_match,
                     "no match passes through");
    D_TEST_CHECK_MSG(_suite,
                     "result",
                     test_result,
                     "complex interpolation correct");

    return true;
}

/*
d_tests_str_interp_convenience_all
  Runs all convenience function tests.
  Tests the following:
  - d_str_interp_quick
*/
bool
d_tests_str_interp_convenience_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Convenience Functions");

    d_tests_str_interp_quick(_suite);

    return true;
}
