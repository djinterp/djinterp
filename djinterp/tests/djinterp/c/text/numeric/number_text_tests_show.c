/*******************************************************************************
* djinterp [text]                                       number_text_tests_show.c
*
* The number_text suite, block "show": a number in full, and in a few letters.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_text_tests_show.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./number_text_tests.h"  // corresponding header

// std
#include <math.h>     // HUGE_VAL, nan
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memset, strchr, strcmp, strlen, strncmp, strstr
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MAX,
                                                          // INT64_MIN


/**
 * @brief Whether a number is shown as a text, and as long as it says it is.
 *
 * @param[in] _how     how it is shown.
 * @param[in] _value   the number.
 * @param[in] _wanted  the text.
 * @return true if so.
 */
static
bool
d_internal_number_text_is(
    const struct dj_number_text* _how,
    double                       _value,
    const char*                  _wanted
)
{
    char         text[D_NUMBER_TEXT_MAX];  // filled before it is read
    const size_t size = d_number_text_write(_how,
                                            _value,
                                            text);

    return ( (size == strlen(text)) &&
             (strcmp(text,
                     _wanted) == 0) );
}

/**
 * @brief Whether a number in a few letters is a text.
 *
 * @param[in] _how     how its digits are written.
 * @param[in] _value   the number.
 * @param[in] _wanted  the text.
 * @return true if so.
 */
static
bool
d_internal_number_text_short_is(
    const struct dj_number_text* _how,
    double                       _value,
    const char*                  _wanted
)
{
    const struct dj_number_large words = d_number_large_plain();
    // filled before it is read
    char                         text[D_NUMBER_TEXT_MAX];
    const size_t                 size  = d_number_text_write_short(_how,
                                                                   &words,
                                                                   _value,
                                                                   text);

    return ( (size == strlen(text)) &&
             (strcmp(text,
                     _wanted) == 0) );
}

/*
d_tests_number_text_decimals
  - as many decimals as are asked for, rounded, and none for 0
  - a number that is to be trimmed has no zeros at its end, and no mark
  - nothing is not less than nothing, whichever way it is written
  - what is not a number, and the infinities, are words, and no marks go between
    their letters
*/
bool
d_tests_number_text_decimals(void)
{
    struct dj_number_text how = d_number_text_plain();

    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1.5,
                                            "1.500"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -2.0,
                                            "-2.000"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            0.0004,
                                            "0.000"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            0.0006,
                                            "0.001"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -0.0004,
                                            "0.000"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -0.0,
                                            "0.000"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -0.0006,
                                            "-0.001"));
    how.precision = 0;
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1234.4,
                                            "1234"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1234.6,
                                            "1235"));
    how.precision = 3;
    how.trim      = true;
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1.5,
                                            "1.5"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            2.0,
                                            "2"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1200.0,
                                            "1200"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -0.0,
                                            "0"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -0.0001,
                                            "0"));
    how.group = ",";

    char text[D_NUMBER_TEXT_MAX];  // filled before it is read

    D_TEST_EXPECT(d_number_text_write(&how,
                                      HUGE_VAL,
                                      text) > 0u);
    D_TEST_EXPECT( (strstr(text,
                           "inf") != NULL) &&
                   (strchr(text,
                           ',') == NULL) );
    D_TEST_EXPECT(d_number_text_write(&how,
                                      nan(""),
                                      text) > 0u);
    D_TEST_EXPECT( (strstr(text,
                           "nan") != NULL) &&
                   (strchr(text,
                           ',') == NULL) );

    return true;
}

/*
d_tests_number_text_marks
  - the marks are any texts, one byte or more, or none
  - thousands are parted from the decimals leftward, below 0 as above it
  - a unit stands after a space; none leaves no space
  - a unit that is too long for the room is cut, and the text still ends
*/
bool
d_tests_number_text_marks(void)
{
    struct dj_number_text how = d_number_text_plain();

    how.precision = 1;
    how.mark      = ",";
    how.group     = ".";
    how.unit      = "km";
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            1234567.25,
                                            "1.234.567,2 km"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -123.0,
                                            "-123,0 km"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -1234.0,
                                            "-1.234,0 km"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            100000.0,
                                            "100.000,0 km"));

    // a thin space is three bytes
    how.group = "\xE2\x80\xAF";
    how.unit  = "";
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            12345.0,
                                            "12\xE2\x80\xAF" "345,0"));

    char long_unit[600];  // filled before it is read
    char text[D_NUMBER_TEXT_MAX];

    memset(long_unit,
           'x',
           sizeof(long_unit) - 1u);
    long_unit[sizeof(long_unit) - 1u] = '\0';
    how.unit                          = long_unit;
    D_TEST_EXPECT(d_number_text_write(&how,
                                      1.0,
                                      text) == (D_NUMBER_TEXT_MAX - 1u));
    D_TEST_EXPECT(strlen(text) == (D_NUMBER_TEXT_MAX - 1u));
    D_TEST_EXPECT(strncmp(text,
                          "1,0 xxx",
                          7u) == 0);

    return true;
}

/*
d_tests_number_text_powers
  - only where it is asked for, and only from a million on, or below a ten
    thousandth
  - the power is taken from the number, which is then between 1 and 10
  - 0 has none
*/
bool
d_tests_number_text_powers(void)
{
    struct dj_number_text how = d_number_text_plain();

    how.precision = 2;
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            2500000.0,
                                            "2500000.00"));
    how.scientific = true;
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            2500000.0,
                                            "2.50e6"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            -2500000.0,
                                            "-2.50e6"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            999999.0,
                                            "999999.00"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            0.00005,
                                            "5.00e-5"));
    D_TEST_EXPECT(d_internal_number_text_is(&how,
                                            0.0,
                                            "0.00"));

    return true;
}

/*
d_tests_number_text_whole
  - every digit is there, with the marks between thousands and the unit
  - the least and the most a 64-bit number holds
*/
bool
d_tests_number_text_whole(void)
{
    struct dj_number_text how = d_number_text_plain();
    char                  text[D_NUMBER_TEXT_MAX];  // filled before it is read

    how.group = ",";
    D_TEST_EXPECT(d_number_text_write_integer(&how,
                                              0,
                                              text) == 1u);
    D_TEST_EXPECT(strcmp(text,
                         "0") == 0);
    D_TEST_EXPECT(d_number_text_write_integer(&how,
                                              1234,
                                              text) == 5u);
    D_TEST_EXPECT(strcmp(text,
                         "1,234") == 0);
    D_TEST_EXPECT(d_number_text_write_integer(&how,
                                              INT64_MAX,
                                              text) == 25u);
    D_TEST_EXPECT(strcmp(text,
                         "9,223,372,036,854,775,807") == 0);
    how.unit = "B";
    D_TEST_EXPECT(d_number_text_write_integer(&how,
                                              INT64_MIN,
                                              text) == 28u);
    D_TEST_EXPECT(strcmp(text,
                         "-9,223,372,036,854,775,808 B") == 0);

    return true;
}

/*
d_tests_number_text_short
  - below ten thousand a number is as it is
  - three figures of a large one, in thousands, millions or billions, and no
    zeros at the end
  - the words are the program's, and no unit is written
  - nothing at all has no word after it, whatever it is counted in
  - what no word is for, or is a row of zeros, is in powers of ten
*/
bool
d_tests_number_text_short(void)
{
    struct dj_number_text how = d_number_text_plain();

    how.precision = 0;
    how.unit      = "km";
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  9999.0,
                                                  "9999"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  12900.0,
                                                  "12.9K"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  -12000.0,
                                                  "-12K"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  123456.0,
                                                  "123K"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  1234567.0,
                                                  "1.23M"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  5.6e10,
                                                  "56B"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  9.99e14,
                                                  "999000B"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  1.5e30,
                                                  "1.5e30"));
    D_TEST_EXPECT(d_internal_number_text_short_is(&how,
                                                  -2e-9,
                                                  "-2e-9"));

    struct dj_number_large words  = d_number_large_plain();
    const char*            suffix = NULL;
    char                   text[D_NUMBER_TEXT_MAX];  // filled before it is read

    words.thousand = " Tsd.";
    D_TEST_EXPECT(d_number_large_of(&words,
                                    12000.0,
                                    &suffix) == 1e3);
    D_TEST_EXPECT(strcmp(suffix,
                         " Tsd.") == 0);
    D_TEST_EXPECT(d_number_large_of(&words,
                                    9999.0,
                                    &suffix) == 1.0);
    D_TEST_EXPECT(suffix[0] == '\0');
    d_number_text_write_in(&how,
                           25000.0,
                           1e3,
                           "K",
                           text);
    D_TEST_EXPECT(strcmp(text,
                         "25K") == 0);
    d_number_text_write_in(&how,
                           0.0,
                           1e3,
                           "K",
                           text);
    D_TEST_EXPECT(strcmp(text,
                         "0") == 0);

    return true;
}

/**
 * @brief Whether numbers in a row are written as they are to be.
 *
 * @param[in] _step   how far one is from the next, the first of them 0.
 * @param[in] _count  how many there are, 8 at the most.
 * @param[in] _texts  what each is written as.
 * @return true if every one is.
 */
static
bool
d_internal_number_text_row_is(
    double             _step,
    uint32_t           _count,
    const char* const* _texts
)
{
    const struct dj_number_large words  = d_number_large_plain();
    struct dj_number_text        how    = d_number_text_plain();
    const char*                  suffix = NULL;
    const double                 divide =
        d_number_text_row(&how,
                          &words,
                          -_step * (double)(_count - 1u),
                          _step,
                          &suffix);
    bool                         same   = true;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        char text[D_NUMBER_TEXT_MAX];  // filled before it is read

        d_number_text_write_in(&how,
                               _step * (double)at,
                               divide,
                               suffix,
                               text);
        same = ( (same) &&
                 (strcmp(text,
                         _texts[at]) == 0) );
    }

    return same;
}

/*
d_tests_number_text_row
  - all have the decimals that tell each from the next
  - all are counted in what the largest is, and where that has no word each is
    in powers of ten
  - a scientific way of writing is taken back where it is not needed
  - farther apart than any number can say, they have no decimals
*/
bool
d_tests_number_text_row(void)
{
    static const char* const PARTS[4] = { "0.00", "0.25", "0.50", "0.75" };
    static const char* const WHOLE[3] = { "0", "20", "40" };
    static const char* const LARGE[5] = { "0.0", "2.5K", "5.0K", "7.5K",
                                          "10.0K" };
    static const char* const PAST[4]  = { "0", "5e29", "1e30", "1.5e30" };
    static const char* const UNDER[3] = { "0", "2e-7", "4e-7" };

    D_TEST_EXPECT(d_internal_number_text_row_is(0.25,
                                                4u,
                                                PARTS));
    D_TEST_EXPECT(d_internal_number_text_row_is(20.0,
                                                3u,
                                                WHOLE));
    D_TEST_EXPECT(d_internal_number_text_row_is(2500.0,
                                                5u,
                                                LARGE));
    D_TEST_EXPECT(d_internal_number_text_row_is(5e29,
                                                4u,
                                                PAST));
    D_TEST_EXPECT(d_internal_number_text_row_is(2e-7,
                                                3u,
                                                UNDER));

    struct dj_number_large words  = d_number_large_plain();
    struct dj_number_text  how    = d_number_text_plain();
    const char*            suffix = NULL;

    (void)d_number_text_row(&how,
                            &words,
                            1e30,
                            1e29,
                            &suffix);
    D_TEST_EXPECT( (how.scientific) &&
                   (suffix[0] == '\0') );
    D_TEST_EXPECT(d_number_text_row(&how,
                                    &words,
                                    3e6,
                                    1e6,
                                    &suffix) == 1e6);
    D_TEST_EXPECT( (!how.scientific)     &&
                   (how.precision == 0)  &&
                   (strcmp(suffix,
                           "M") == 0) );

    // farther from one to the next than the greatest number there is
    how = d_number_text_plain();
    (void)d_number_text_row(&how,
                            &words,
                            HUGE_VAL,
                            HUGE_VAL,
                            &suffix);
    D_TEST_EXPECT(how.precision == 0);

    return true;
}
