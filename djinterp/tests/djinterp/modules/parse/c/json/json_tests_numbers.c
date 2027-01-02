/*******************************************************************************
* djinterp [parse.json]                                     json_tests_numbers.c
*
* The JSON reader's suite, block "numbers": the grammar and its flags, what
* it refuses and why, and a number's exact integer.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/json/json_tests_numbers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


// dj_tests_json_number_case
//   struct: a number as a text of its own, and its flags.
struct dj_tests_json_number_case
{
    const char* text;
    uint8_t     flags;
};

// dj_tests_json_integer_case
//   struct: a spelling, the status d_parse_json_integer gives it, and for
// EXACT its magnitude and sign.
struct dj_tests_json_integer_case
{
    const char* text;
    int         status;
    uint32_t    high;
    uint32_t    low;
    uint8_t     negative;
};

/*
d_tests_json_numbers_grammar
  Every part of the grammar.
  Tests the following:
  - an integer, a fraction, an exponent with and without a sign, and all
    three, each read whole, its spelling its text
  - the flags say which parts it has
  - a number of any length is read
*/
bool
d_tests_json_numbers_grammar(void)
{
    static const struct dj_tests_json_number_case cases[] =
    {
        { "0",        0u },
        { "-0",       D_PARSE_JSON_FLAG_NEGATIVE },
        { "123",      0u },
        { "1.5",      D_PARSE_JSON_FLAG_FRACTION },
        { "1e5",      D_PARSE_JSON_FLAG_EXPONENT },
        { "1E+5",     D_PARSE_JSON_FLAG_EXPONENT },
        { "1e-5",     D_PARSE_JSON_FLAG_EXPONENT },
        { "-0.0e-0",  D_PARSE_JSON_FLAG_NEGATIVE | D_PARSE_JSON_FLAG_FRACTION |
                      D_PARSE_JSON_FLAG_EXPONENT },
        { "123456789012345678901234567890.123456789e-123456789",
          D_PARSE_JSON_FLAG_FRACTION | D_PARSE_JSON_FLAG_EXPONENT }
    };
    struct dj_tests_json_run run = {0};

    // each case read, as a number with its flags
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        D_TEST_REQUIRE( (d_tests_json_read(&run,
                                           cases[i].text,
                                           0u))                 &&
                        (d_tests_json_event_is(&run,
                                               0u,
                                               D_PARSE_JSON_EVENT_NUMBER,
                                               0u,
                                               cases[i].text))  &&
                        (run.events[0].flags == cases[i].flags) );
    }

    return true;
}

/*
d_tests_json_numbers_refused
  What the grammar refuses.
  Tests the following:
  - a leading zero, a plus sign, a point with no digit on one side, an
    exponent with no digit, a minus sign alone, each with its reason
  - a number cut short by the text's end is a text cut short
  - what follows a number that is no part of one is out of place
*/
bool
d_tests_json_numbers_refused(void)
{
    struct dj_tests_json_run run = {0};

    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[01]",
                                        0u))    &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_NUMBER,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          2u))  &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number may not begin with 0 "
                                             "and another digit")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "+1",
                                        0u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number may not begin with "
                                             "'+'")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[.5]",
                                        0u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number needs a digit before "
                                             "its '.'")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[1.]",
                                        0u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number needs a digit after its "
                                             "'.'")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[1e+]",
                                        0u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number needs a digit in its "
                                             "exponent")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[-a]",
                                        0u)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "a number needs a digit after its "
                                             "'-'")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "1.",
                                        0u))    &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_TRUNCATED,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          1u))  &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the text ends inside a "
                                             "number")) );
    D_TEST_REQUIRE( (!d_tests_json_read(&run,
                                        "[0x10]",
                                        0u)) &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_UNEXPECTED,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          3u)) );

    return true;
}

/**
 * @brief Whether d_parse_json_integer gives a case what it must.
 *
 * @param[in] _case  the case.
 * @return true when it does, false otherwise.
 */
static bool
d_internal_integer_matches(
    const struct dj_tests_json_integer_case* _case
)
{
    struct dj_parse_json_integer value = {0};
    const int status = d_parse_json_integer(_case->text,
                                            (uint32_t)strlen(_case->text),
                                            &value);

    // the status must match
    if (status != _case->status)
    {
        return false;
    }

    return ( (status != (int)D_PARSE_JSON_INTEGER_EXACT) ||
             ( (value.high == _case->high)  &&
               (value.low == _case->low)    &&
               (value.negative == _case->negative) ) );
}

/*
d_tests_json_numbers_integers
  The exact integer, however it is spelled.
  Tests the following:
  - 1, 1.0, 10e-1 and 0.1e1 are each 1; 123.4560000e3 is 123456
  - -0 is 0, not negative
  - a value with a fraction is no integer, however it is spelled
  - what is not a JSON number is malformed
*/
bool
d_tests_json_numbers_integers(void)
{
    static const struct dj_tests_json_integer_case cases[] =
    {
        { "0",             D_PARSE_JSON_INTEGER_EXACT, 0u, 0u, 0u },
        { "-0",            D_PARSE_JSON_INTEGER_EXACT, 0u, 0u, 0u },
        { "-0.000e9",      D_PARSE_JSON_INTEGER_EXACT, 0u, 0u, 0u },
        { "42",            D_PARSE_JSON_INTEGER_EXACT, 0u, 42u, 0u },
        { "-42",           D_PARSE_JSON_INTEGER_EXACT, 0u, 42u, 1u },
        { "1.0",           D_PARSE_JSON_INTEGER_EXACT, 0u, 1u, 0u },
        { "10e-1",         D_PARSE_JSON_INTEGER_EXACT, 0u, 1u, 0u },
        { "0.1e1",         D_PARSE_JSON_INTEGER_EXACT, 0u, 1u, 0u },
        { "1e2",           D_PARSE_JSON_INTEGER_EXACT, 0u, 100u, 0u },
        { "1010",          D_PARSE_JSON_INTEGER_EXACT, 0u, 1010u, 0u },
        { "123.4560000e3", D_PARSE_JSON_INTEGER_EXACT, 0u, 123456u, 0u },
        { "1.5",           D_PARSE_JSON_INTEGER_FRACTION, 0u, 0u, 0u },
        { "15e-1",         D_PARSE_JSON_INTEGER_FRACTION, 0u, 0u, 0u },
        { "0.5e0",         D_PARSE_JSON_INTEGER_FRACTION, 0u, 0u, 0u },
        { "",              D_PARSE_JSON_INTEGER_MALFORMED, 0u, 0u, 0u },
        { "01",            D_PARSE_JSON_INTEGER_MALFORMED, 0u, 0u, 0u },
        { "1x",            D_PARSE_JSON_INTEGER_MALFORMED, 0u, 0u, 0u },
        { "+1",            D_PARSE_JSON_INTEGER_MALFORMED, 0u, 0u, 0u }
    };

    // each case
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        D_TEST_REQUIRE( d_internal_integer_matches(&cases[i]) );
    }

    return true;
}

/*
d_tests_json_numbers_limits
  The ends of 64 bits and of int32_t, and exponents of any length.
  Tests the following:
  - 2^64 - 1 is exact and 2^64 is out of range; 10^19 fits and 10^20 not
  - -2^63 is exact, its sign apart from its magnitude
  - an exponent of 25 digits gives 0, out of range or a fraction, as its
    digits say
  - int32_t takes -2^31 to 2^31 - 1 and no more
*/
bool
d_tests_json_numbers_limits(void)
{
    static const struct dj_tests_json_integer_case cases[] =
    {
        { "18446744073709551615", D_PARSE_JSON_INTEGER_EXACT,
          0xFFFFFFFFu, 0xFFFFFFFFu, 0u },
        { "18446744073709551616", D_PARSE_JSON_INTEGER_RANGE, 0u, 0u, 0u },
        { "1e19",  D_PARSE_JSON_INTEGER_EXACT, 0x8AC72304u, 0x89E80000u, 0u },
        { "1e20",  D_PARSE_JSON_INTEGER_RANGE, 0u, 0u, 0u },
        { "-9223372036854775808", D_PARSE_JSON_INTEGER_EXACT,
          0x80000000u, 0u, 1u },
        { "0e9999999999999999999999999", D_PARSE_JSON_INTEGER_EXACT,
          0u, 0u, 0u },
        { "1e9999999999999999999999999", D_PARSE_JSON_INTEGER_RANGE,
          0u, 0u, 0u },
        { "1e-9999999999999999999999999", D_PARSE_JSON_INTEGER_FRACTION,
          0u, 0u, 0u }
    };
    struct dj_parse_json_integer value = {0};
    int32_t                      i32   = 0;

    // each case
    for (size_t i = 0u; i < (sizeof(cases) / sizeof(cases[0])); ++i)
    {
        D_TEST_REQUIRE( d_internal_integer_matches(&cases[i]) );
    }

    (void)d_parse_json_integer("2147483647",
                               10u,
                               &value);
    D_TEST_REQUIRE( (d_parse_json_integer_i32(&value,
                                              &i32)) &&
                    (i32 == 2147483647) );
    (void)d_parse_json_integer("-2147483648",
                               11u,
                               &value);
    D_TEST_REQUIRE( (d_parse_json_integer_i32(&value,
                                              &i32)) &&
                    (i32 == (-2147483647 - 1)) );
    (void)d_parse_json_integer("2147483648",
                               10u,
                               &value);
    D_TEST_REQUIRE( !d_parse_json_integer_i32(&value,
                                              &i32) );
    (void)d_parse_json_integer("-2147483649",
                               11u,
                               &value);
    D_TEST_REQUIRE( !d_parse_json_integer_i32(&value,
                                              &i32) );

    return true;
}
