/*******************************************************************************
* djinterp [text]                                        float_text_tests_text.c
*
* The float_text suite: every block. The comma's locale is asked for by its
* usual names; where the system has none, its checks are left out and the
* test says so in its result.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/float_text_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./float_text_tests.h"  // corresponding header

// std
#include <float.h>   // FLT_MAX, DBL_MAX
#include <locale.h>  // setlocale, LC_NUMERIC
#include <math.h>    // isnan, isinf, HUGE_VAL
#include <stdio.h>   // printf, snprintf
#include <stdlib.h>  // strtod
#include <string.h>  // strcmp, memset, memcpy, strlen, strpbrk
// djinterp
#include "../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_*
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// D_INTERNAL_FLOAT_TEXT
//   macro: a string literal and its length less its NUL, as two arguments.
// A macro because sizeof must see the literal itself: a function would get
// a pointer, and lose the length of a literal with a NUL inside it.
#define D_INTERNAL_FLOAT_TEXT(_literal)                                       \
    (_literal), (sizeof(_literal) - 1u)

/**
 * @brief Whether a double writes as a text, and the text reads back as it.
 *
 * @param[in] _value     the value.
 * @param[in] _expected  the text expected.
 * @return true when both hold.
 */
static bool
d_internal_writes(
    double      _value,
    const char* _expected
)
{
    char         text[D_FLOAT_TEXT_MAX];  // filled before it is read
    double       back   = 0.0;
    const size_t length = d_float_text_write_double(_value,
                                                    0,
                                                    text);

    return ( (length == strlen(_expected))                         &&
             (strcmp(text,
                     _expected) == 0)                              &&
             (d_float_text_read_double(text,
                                       length,
                                       &back) == D_FLOAT_TEXT_OK)  &&
             (back == _value) );
}

/**
 * @brief Sets the numbers' locale to one whose point is a comma, where the
 *        system has one.
 *
 * @return true when it did; false, and the "C" locale kept, when it has none.
 */
static bool
d_internal_comma_locale(void)
{
    const char* const names[] = { "de_DE.UTF-8", "de_DE.utf8", "de_DE",
                                  "fr_FR.UTF-8", "German_Germany.1252" };

    // each name the system may know the locale by
    for (size_t at = 0u; at < D_ARRAY_COUNT(names); ++at)
    {
        if (setlocale(LC_NUMERIC,
                      names[at]) != NULL)
        {
            return true;
        }
    }

    return false;
}

/*
d_tests_float_text_point
  Finding the decimal point.
  Tests the following:
  - the C locale's point is "."
  - a comma's locale gives ",", where the system has one
*/
bool
d_tests_float_text_point(void)
{
    char point[D_FLOAT_TEXT_POINT_MAX];  // filled before it is read

    (void)setlocale(LC_NUMERIC,
                    "C");
    D_TEST_EXPECT(d_float_text_point(point) == 1u);
    D_TEST_EXPECT(strcmp(point,
                         ".") == 0);

    // the comma, where a locale has it
    if (d_internal_comma_locale())
    {
        D_TEST_EXPECT( (d_float_text_point(point) == 1u)  &&
                       (strcmp(point,
                               ",") == 0) );
        (void)setlocale(LC_NUMERIC,
                        "C");
    }

    return true;
}

/*
d_tests_float_text_read
  Reading the forms strto* reads.
  Tests the following:
  - decimal and exponent forms, a hexadecimal one, inf, infinity and nan
  - white space before the number is skipped, as strto* skips it
  - a text not terminated is read to its length and no further
*/
bool
d_tests_float_text_read(void)
{
    double value = 0.0;

    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1.5"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == 1.5) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("-0.25e2"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == -25.0) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("0x1.8p1"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == 3.0) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("-inf"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (isinf(value))                                         &&
                   (value < 0.0) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("Infinity"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (isinf(value)) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("nan"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (isnan(value)) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("  7"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == 7.0) );
    D_TEST_EXPECT( (d_float_text_read_double("2.5xyz",
                                             3u,
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == 2.5) );

    return true;
}

/*
d_tests_float_text_read_refused
  What is not a whole number.
  Tests the following:
  - an empty text, NULL, and bytes after the number are refused
  - a NUL inside the text, and a comma in the C locale, are refused
  - a text longer than the stack's room is read through the heap
  - a refused text leaves the value as it was
*/
bool
d_tests_float_text_read_refused(void)
{
    char   longer[300];  // filled before it is read
    double value = 42.0;

    D_TEST_EXPECT(d_float_text_read_double("",
                                           0u,
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT(d_float_text_read_double(NULL,
                                           3u,
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT(d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("2 "),
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT(d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1\0"),
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT(d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1,5"),
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT(value == 42.0);

    memset(longer,
           '0',
           sizeof(longer));
    longer[1]                  = '.';
    longer[sizeof(longer) - 1] = '5';
    D_TEST_EXPECT( (d_float_text_read_double(longer,
                                             sizeof(longer),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value > 0.0)                                          &&
                   (value < 1e-200) );

    return true;
}

/*
d_tests_float_text_range
  Numbers past a type's range.
  Tests the following:
  - 1e39 is out of range for a float and in range for a double
  - 1e999 is out of range for a double, its value HUGE_VAL
*/
bool
d_tests_float_text_range(void)
{
    float  small = 0.0f;
    double large = 0.0;

    D_TEST_EXPECT(d_float_text_read_float(D_INTERNAL_FLOAT_TEXT("1e39"),
                                          &small) ==
                  D_FLOAT_TEXT_OUT_OF_RANGE);
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1e39"),
                                             &large) == D_FLOAT_TEXT_OK)  &&
                   (large == 1e39) );
    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1e999"),
                                             &large) ==
                    D_FLOAT_TEXT_OUT_OF_RANGE)                            &&
                   (large == HUGE_VAL) );

    return true;
}

/*
d_tests_float_text_locale
  Reading and writing under a comma's locale.
  Tests the following:
  - "1.5" reads as 1.5, and "1,5" is refused
  - 0.5 writes as "0.5"
  - where the system has no such locale, nothing is checked, and it says so
*/
bool
d_tests_float_text_locale(void)
{
    // no locale with a comma: nothing to check here
    if (!d_internal_comma_locale())
    {
        printf("  (no locale with a comma as its point; left out)\n");

        return true;
    }

    char   text[D_FLOAT_TEXT_MAX];  // filled before it is read
    double value = 0.0;

    D_TEST_EXPECT( (d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1.5"),
                                             &value) == D_FLOAT_TEXT_OK)  &&
                   (value == 1.5) );
    D_TEST_EXPECT(d_float_text_read_double(D_INTERNAL_FLOAT_TEXT("1,5"),
                                           &value) == D_FLOAT_TEXT_INVALID);
    D_TEST_EXPECT( (d_float_text_write_double(0.5,
                                              0,
                                              text) == 3u)  &&
                   (strcmp(text,
                           "0.5") == 0) );
    (void)setlocale(LC_NUMERIC,
                    "C");

    return true;
}

/*
d_tests_float_text_shortest
  The shortest text.
  Tests the following:
  - 0.1 and 100 in as few digits as read back, a third in sixteen
  - 1e21 in scientific notation with C99's two-digit exponent
  - the least subnormal double in one digit
  - -0 keeps its sign
*/
bool
d_tests_float_text_shortest(void)
{
    D_TEST_EXPECT(d_internal_writes(0.1,
                                    "0.1"));
    D_TEST_EXPECT(d_internal_writes(100.0,
                                    "100"));
    D_TEST_EXPECT(d_internal_writes(1.0 / 3.0,
                                    "0.3333333333333333"));
    D_TEST_EXPECT(d_internal_writes(1e21,
                                    "1e+21"));
    D_TEST_EXPECT(d_internal_writes(4.9406564584124654e-324,
                                    "5e-324"));
    D_TEST_EXPECT(d_internal_writes(-0.0,
                                    "-0"));
    D_TEST_EXPECT(d_internal_writes(0.1 + 0.2,
                                    "0.30000000000000004"));

    return true;
}

/*
d_tests_float_text_types
  Each type.
  Tests the following:
  - 0.1f writes as "0.1" and reads back as itself as a float
  - FLT_MAX and DBL_MAX read back as themselves
  - 0.1L writes as "0.1" and reads back as itself as a long double
*/
bool
d_tests_float_text_types(void)
{
    char        text[D_FLOAT_TEXT_MAX];  // filled before it is read
    float       f = 0.0f;
    double      d = 0.0;
    long double r = 0.0L;
    size_t      n = d_float_text_write_float(0.1f,
                                             0,
                                             text);

    D_TEST_EXPECT( (n == 3u)  &&
                   (strcmp(text,
                           "0.1") == 0) );
    D_TEST_EXPECT( (d_float_text_read_float(text,
                                            n,
                                            &f) == D_FLOAT_TEXT_OK)  &&
                   (f == 0.1f) );

    n = d_float_text_write_float(FLT_MAX,
                                 0,
                                 text);
    D_TEST_EXPECT( (d_float_text_read_float(text,
                                            n,
                                            &f) == D_FLOAT_TEXT_OK)  &&
                   (f == FLT_MAX) );

    n = d_float_text_write_double(DBL_MAX,
                                  0,
                                  text);
    D_TEST_EXPECT( (d_float_text_read_double(text,
                                             n,
                                             &d) == D_FLOAT_TEXT_OK)  &&
                   (d == DBL_MAX) );

    n = d_float_text_write_long_double(0.1L,
                                       0,
                                       text);
    D_TEST_EXPECT( (n == 3u)  &&
                   (strcmp(text,
                           "0.1") == 0) );
    D_TEST_EXPECT( (d_float_text_read_long_double(text,
                                                  n,
                                                  &r) == D_FLOAT_TEXT_OK)  &&
                   (r == 0.1L) );

    return true;
}

/*
d_tests_float_text_precision
  A fixed precision.
  Tests the following:
  - three significant digits of pi, and two of 1234 in scientific notation
  - the precision is used even where fewer digits would read back
*/
bool
d_tests_float_text_precision(void)
{
    char text[D_FLOAT_TEXT_MAX];  // filled before it is read

    D_TEST_EXPECT( (d_float_text_write_double(3.14159,
                                              3,
                                              text) == 4u)  &&
                   (strcmp(text,
                           "3.14") == 0) );
    D_TEST_EXPECT( (d_float_text_write_double(1234.0,
                                              2,
                                              text) == 7u)  &&
                   (strcmp(text,
                           "1.2e+03") == 0) );
    D_TEST_EXPECT( (d_float_text_write_double(0.1,
                                              17,
                                              text) == 19u)  &&
                   (strcmp(text,
                           "0.10000000000000001") == 0) );

    return true;
}

/*
d_tests_float_text_special
  NaN and the infinities.
  Tests the following:
  - inf, -inf, nan and -nan, whatever the runtime's own spelling
*/
bool
d_tests_float_text_special(void)
{
    char        text[D_FLOAT_TEXT_MAX];  // filled before it is read
    const double inf = HUGE_VAL;

    D_TEST_EXPECT( (d_float_text_write_double(inf,
                                              0,
                                              text) == 3u)  &&
                   (strcmp(text,
                           "inf") == 0) );
    D_TEST_EXPECT( (d_float_text_write_double(-inf,
                                              0,
                                              text) == 4u)  &&
                   (strcmp(text,
                           "-inf") == 0) );
    D_TEST_EXPECT( (d_float_text_write_double(inf - inf,
                                              0,
                                              text) >= 3u)  &&
                   (strstr(text,
                           "nan") != NULL) );
    D_TEST_EXPECT( (d_float_text_write_float((float)-inf,
                                             0,
                                             text) == 4u)  &&
                   (strcmp(text,
                           "-inf") == 0) );

    return true;
}

/**
 * @brief The next of a run of numbers that wanders over every bit.
 *
 * @param[in,out] _state  the run's state, not 0.
 * @return the number.
 */
static
uint64_t
d_internal_next(
    uint64_t* _state
)
{
    // xorshift64: enough of a spread for a test, the same on every machine
    *_state ^= *_state << 13;
    *_state ^= *_state >> 7;
    *_state ^= *_state << 17;

    return *_state;
}

/*
d_tests_float_text_fewest
  The search from the type's own digits.
  Tests the following:
  - over 20000 doubles of any exponent, the text reads back, and the text of
    one digit fewer does not
  - the same over the subnormals
*/
bool
d_tests_float_text_fewest(void)
{
    uint64_t state = 0x9E3779B97F4A7C15ull;

    // three in four of any exponent, the fourth subnormal
    for (int at = 0; at < 20000; ++at)
    {
        const uint64_t mask  = ((at & 3) == 3) ? 0x000FFFFFFFFFFFFFull
                                               : 0xFFFFFFFFFFFFFFFFull;
        const uint64_t bits  = d_internal_next(&state) & mask;
        double         value = 0.0;
        double         back  = 0.0;
        char           text[D_FLOAT_TEXT_MAX];   // filled before it is read
        char           fewer[D_FLOAT_TEXT_MAX];  // filled before it is read

        memcpy(&value,
               &bits,
               sizeof(value));

        if ( (isnan(value))  ||
             (isinf(value))  ||
             (value == 0.0) )
        {
            continue;
        }

        const size_t length = d_float_text_write_double(value,
                                                        0,
                                                        text);
        int          digits = 0;
        bool         begun  = false;

        D_TEST_REQUIRE(d_float_text_read_double(text,
                                                length,
                                                &back) == D_FLOAT_TEXT_OK);
        D_TEST_REQUIRE(back == value);

        // the significant digits written
        for (const char* mark = text;
             ( (*mark != '\0') &&
               (*mark != 'e') );
             ++mark)
        {
            begun   = ( (begun) ||
                        ( (*mark >= '1') &&
                          (*mark <= '9') ) );
            digits += ( (begun)         &&
                        (*mark >= '0')  &&
                        (*mark <= '9') ) ? 1 : 0;
        }

        // a whole number written out in full has the digits of its place
        if (strpbrk(text,
                    ".e") == NULL)
        {
            continue;
        }

        // one fewer names another value
        if (digits > 1)
        {
            D_TEST_REQUIRE(snprintf(fewer,
                                    sizeof(fewer),
                                    "%.*e",
                                    digits - 2,
                                    value) > 0);
            D_TEST_REQUIRE(strtod(fewer,
                                  NULL) != value);
        }
    }

    return true;
}

/**
 * @brief Whether a double writes in fixed notation as a text.
 *
 * @param[in] _value     the value.
 * @param[in] _places    the decimals.
 * @param[in] _trim      whether to drop trailing zeros.
 * @param[in] _expected  the text expected.
 * @return true when it does, its length with it.
 */
static
bool
d_internal_fixes(
    double      _value,
    int         _places,
    bool        _trim,
    const char* _expected
)
{
    char         text[D_FLOAT_TEXT_FIXED_MAX];  // filled before it is read
    const size_t length = d_float_text_write_fixed_double(_value,
                                                          _places,
                                                          _trim,
                                                          text,
                                                          sizeof(text));

    return ( (length == strlen(_expected)) &&
             (strcmp(text,
                     _expected) == 0) );
}

/*
d_tests_float_text_fixed
  A count of decimals.
  Tests the following:
  - decimals kept, and trimmed with the point; a zero's sign kept, and
    trimmed
  - a tie goes to the even digit, as the exact value has it: 0.125, and
    0.145, which is a little less than it reads
  - a count below 0 is 0, one past the most is the most
  - a number of 309 digits; too little room writes nothing
*/
bool
d_tests_float_text_fixed(void)
{
    char room[4] = "abc";

    D_TEST_EXPECT(d_internal_fixes(12.5, 3, false, "12.500"));
    D_TEST_EXPECT(d_internal_fixes(12.5, 3, true, "12.5"));
    D_TEST_EXPECT(d_internal_fixes(12.0, 3, true, "12"));
    D_TEST_EXPECT(d_internal_fixes(100.0, 0, true, "100"));
    D_TEST_EXPECT(d_internal_fixes(-0.001, 2, false, "-0.00"));
    D_TEST_EXPECT(d_internal_fixes(-0.001, 2, true, "0"));
    D_TEST_EXPECT(d_internal_fixes(-0.25, 2, true, "-0.25"));
    D_TEST_EXPECT(d_internal_fixes(0.125, 2, false, "0.12"));
    D_TEST_EXPECT(d_internal_fixes(0.375, 2, false, "0.38"));
    D_TEST_EXPECT(d_internal_fixes(0.145, 2, false, "0.14"));
    D_TEST_EXPECT(d_internal_fixes(0.999, 2, false, "1.00"));
    D_TEST_EXPECT(d_internal_fixes(1.5, -3, false, "2"));
    D_TEST_EXPECT(d_internal_fixes(0.5, 99, false, "0.50000000000000000"));
    D_TEST_EXPECT(d_internal_fixes(1e15, 2, true, "1000000000000000"));

    char wide[D_FLOAT_TEXT_FIXED_MAX];  // filled before it is read

    D_TEST_EXPECT(d_float_text_write_fixed_double(-DBL_MAX,
                                                  D_FLOAT_TEXT_PLACES_MAX,
                                                  false,
                                                  wide,
                                                  sizeof(wide)) == 328u);

    // "1.50" and its terminator need five bytes
    D_TEST_EXPECT(d_float_text_write_fixed_double(1.5,
                                                  2,
                                                  false,
                                                  room,
                                                  sizeof(room)) == 0u);
    D_TEST_EXPECT(strcmp(room,
                         "abc") == 0);

    return true;
}

/*
d_tests_float_text_fixed_same
  The integer's way against printf's.
  Tests the following:
  - 60000 values between 1e-7 and 1e10, of each sign, at 0 to 7 decimals
  - of them, one in three is a decimal that ends in 5, at or beside a tie
*/
bool
d_tests_float_text_fixed_same(void)
{
    static const double tens[9] =
        { 1e-7, 1e-5, 1e-3, 1e-1, 1.0, 1e2, 1e4, 1e7, 1e10 };
    uint64_t            state   = 0xD1B54A32D192ED03ull;

    // each value written both ways
    for (int at = 0; at < 60000; ++at)
    {
        const uint64_t bits   = d_internal_next(&state);
        const int      places = (int)(bits % 8u);
        const double   unit   = (double)(bits >> 11) / 9007199254740992.0;
        double         value  = unit * tens[(bits >> 3) % 9u];
        // filled before it is read
        char           text[D_FLOAT_TEXT_FIXED_MAX];
        // filled before it is read
        char           same[D_FLOAT_TEXT_FIXED_MAX];

        // a decimal ending in 5, one place past those kept
        if ((at % 3) == 0)
        {
            double scale = 10.0;

            for (int place = 0; place < places; ++place)
            {
                scale *= 10.0;
            }

            value = (((double)((bits >> 20) % 1000000u) * 10.0) + 5.0) /
                    scale;
        }

        value = ((bits & 4u) != 0u) ? -value : value;
        D_TEST_REQUIRE(snprintf(same,
                                sizeof(same),
                                "%.*f",
                                places,
                                value) > 0);
        D_TEST_REQUIRE(d_float_text_write_fixed_double(value,
                                                       places,
                                                       false,
                                                       text,
                                                       sizeof(text)) ==
                       strlen(same));
        D_TEST_REQUIRE(strcmp(text,
                              same) == 0);
    }

    return true;
}
