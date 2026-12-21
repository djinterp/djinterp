/*******************************************************************************
* djinterp [core]                                               dio_tests_heap.c
*
* The dio suite's heap block: measuring a format's expansion, and formatting
* onto storage made to fit.
*
*
* requires:  C17
* path:      /tests/djinterp/c/dio_tests_heap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dio_tests.h"  // corresponding header

// std
#include <stdarg.h>  // va_list, va_start, va_arg, va_end
#include <stdlib.h>  // free
#include <string.h>  // strcmp
// djinterp
#include "../../../inc/djinterp/c/dio.h"                      // d_vasprintf
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


/**
 * @brief Measures a format through d_vformat_length.
 *
 * @param[in] _format  the format.
 * @param[in] ...      the values.
 * @return the length it gives.
 */
static int
d_internal_measure(
    const char* _format,
    ...
)
{
    va_list arguments;

    va_start(arguments,
             _format);

    const int length = d_vformat_length(_format,
                                        arguments);

    va_end(arguments);

    return length;
}

/**
 * @brief Measures a format through d_vformat_length, then reads the first
 *        argument, which the measure must have left unread.
 *
 * @param[out] _length  receives the length measured.
 * @param[in]  _format  the format, which takes one int.
 * @param[in]  ...      that int.
 * @return the int read after the measure.
 */
static int
d_internal_then_first(
    int*        _length,
    const char* _format,
    ...
)
{
    va_list arguments;

    va_start(arguments,
             _format);

    *_length = d_vformat_length(_format,
                                arguments);

    const int first = va_arg(arguments,
                             int);

    va_end(arguments);

    return first;
}

/*
d_tests_dio_vformat_length
  Measuring a format's expansion.
  Tests the following:
  - the length of an expansion, its terminator left out
  - an empty format, and one that expands to nothing, measure 0
*/
bool
d_tests_dio_vformat_length(void)
{
    D_TEST_EXPECT(d_internal_measure("%d-%s",
                                     1234,
                                     "abc") == 8);
    D_TEST_EXPECT(d_internal_measure("") == 0);
    D_TEST_EXPECT(d_internal_measure("%s",
                                     "") == 0);
    D_TEST_EXPECT(d_internal_measure("%300d",
                                     7) == 300);

    return true;
}

/*
d_tests_dio_asprintf
  Formatting onto the heap.
  Tests the following:
  - the text is the expansion, terminated, and its length is returned
  - an empty expansion gives storage holding the terminator alone
  - a long expansion is whole
*/
bool
d_tests_dio_asprintf(void)
{
    char* text = NULL;

    D_TEST_EXPECT(d_asprintf(&text,
                             "%s=%u",
                             "count",
                             42u) == 8);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "count=42") == 0);
    free(text);

    text = NULL;
    D_TEST_EXPECT(d_asprintf(&text,
                             "%s",
                             "") == 0);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(text[0] == '\0');
    free(text);

    text = NULL;
    D_TEST_EXPECT(d_asprintf(&text,
                             "%1000d|",
                             5) == 1001);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT( (text[998] == ' ')   &&
                   (text[999] == '5')   &&
                   (text[1000] == '|')  &&
                   (text[1001] == '\0') );
    free(text);

    return true;
}

/*
d_tests_dio_vasprintf_arguments
  The arguments stay unread for the caller.
  Tests the following:
  - after d_vformat_length, the caller reads its own arguments from the
    start, as d_vasprintf relies on when it formats after measuring
*/
bool
d_tests_dio_vasprintf_arguments(void)
{
    int length = -1;

    D_TEST_EXPECT(d_internal_then_first(&length,
                                        "[%d]",
                                        77) == 77);
    D_TEST_EXPECT(length == 4);

    return true;
}
