/*******************************************************************************
* djinterp [tools]                                    dawk_host_tests_language.c
*
* The dawk host suite's language: what a program computes, seen at the sink,
* where POSIX settles it and gawk, mawk and the one true awk agree. A number
* used as text is written by CONVFMT, whichever builtin uses it; a format that
* is not for a number is never given one; a whole number is printed in full
* while an integer holds it; a special variable takes what it is assigned,
* nothing included; a separator that can match nothing separates where it
* matches something; NF is a function's argument like any number; a field is
* what was assigned to it, and not what that looks like; printf keeps a NUL
* and takes a star's negative; and srand() and system() give what their
* manuals say.
*
*
* requires:  C17
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_language.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <limits.h>  // INT_MAX
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp


/**
 * @brief Runs a program with no input, and says whether it ended well and
 *        wrote exactly what is expected; where it did not, what it wrote is
 *        noted.
 *
 * @param[in] _source    the program.
 * @param[in] _expected  what it must write.
 * @param[in] _length    the bytes of `_expected`, which may hold NULs.
 * @return true when it did.
 */
static
bool
d_internal_computes(
    const char* _source,
    const char* _expected,
    size_t      _length
)
{
    struct dj_tests_dawk_run run = {0};
    bool                     ok  = false;

    // a program that does not parse computes nothing
    if (!d_tests_dawk_open(&run,
                           _source))
    {
        D_TEST_NOTE("does not parse: %s",
                    _source);

        return false;
    }

    ok = ( (d_awk_interp_run(run.interp) == 0)  &&
           (run.out.length == _length)          &&
           (memcmp(run.out.bytes,
                   _expected,
                   _length) == 0) );

    if (!ok)
    {
        D_TEST_NOTE("%s writes %.*s",
                    _source,
                    (int)run.out.length,
                    run.out.bytes);
    }

    d_tests_dawk_close(&run);

    return ok;
}

// D_INTERNAL_COMPUTES
//   macro: d_internal_computes over a literal, a NUL in it counted.
#define D_INTERNAL_COMPUTES(_source, _expected)                               \
    d_internal_computes(_source,                                              \
                        _expected,                                            \
                        sizeof(_expected) - 1u)

/*
d_tests_dawk_language_convfmt
  A number used as text.
  Tests the following:
  - index, length, split, match, substr, toupper and tolower each read it as
    CONVFMT writes it, and so do sub's replacement and a pattern made from it
  - the text follows CONVFMT as it changes, and OFMT does not touch it
  - a whole number is written whole, whatever CONVFMT says
  - a text is the number it has after any space of C's, a line's end among
    them, and one with such spaces around a number is a numeric string
*/
bool
d_tests_dawk_language_convfmt(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { CONVFMT = \"%.2f\"; x = 3.14159265; "
        "print index(x, \"59\"), index(x, \"14\"), length(x), "
        "split(x, a, \".\"), a[2], match(x, /9/), substr(x, 1, 9), "
        "toupper(x) tolower(x) }",
        "0 3 4 2 14 0 3.14 3.143.14\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { CONVFMT = \"%.2f\"; x = 3.14159265; y = \"axb\"; "
        "sub(/x/, x, y); print y, (\"3.14\" ~ x), (\"3.15\" ~ x) }",
        "a3.14b 1 0\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { x = 0.25; OFMT = \"%.1f\"; print x, x \"\"; "
        "CONVFMT = \"%.3f\"; print x \"\"; CONVFMT = \"%.6g\"; "
        "print x \"\"; y = 17; CONVFMT = \"%.2f\"; print y \"\" }",
        "0.2 0.25\n0.250\n0.25\n17\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { print \"\\n7\" + 1, \" \\t\\v\\f\\r8x\" + 1; "
        "FS = \",\"; n = split(\"1,a;\\n2,b;\\r\\n3 ,c\", r, \";\"); "
        "for (i = 1; i <= n; i++) { $0 = r[i]; s += $1; t = t ($1 == i) } "
        "print s, t }",
        "8 9\n6 111\n"));

    return true;
}

/*
d_tests_dawk_language_formats
  A CONVFMT or an OFMT that is not one conversion of a double, which POSIX
leaves unspecified.
  Tests the following:
  - %s, %n, %c, %x, two conversions, a star and a conversion cut short: the
    number is written by the default format, and nothing else is read or
    written for it
  - %d and %i write its whole part, as gawk and mawk have it, 0 without a
    sign among them
  - text around the conversion, a %% and a format of text alone stand
*/
bool
d_tests_dawk_language_formats(void)
{
    static const char* const others[] =
    {
        "%s", "%n", "%c", "%x", "%ld", "%.2f%.2f", "%*f", "%5", "%"
    };
    char source[128] = {0};

    for (size_t i = 0u; i < (sizeof(others) / sizeof(others[0])); ++i)
    {
        (void)snprintf(source,
                       sizeof(source),
                       "BEGIN { CONVFMT = OFMT = \"%s\"; x = 3.7; "
                       "print x; print x \"\" }",
                       others[i]);
        D_TEST_EXPECT(D_INTERNAL_COMPUTES(source,
                                          "3.7\n3.7\n"));
    }

    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { CONVFMT = \"%d\"; print (3.7 \"\"), (-3.7 \"\"), "
        "(-0.5 \"\"); CONVFMT = \"<%4i>\"; print (3.7 \"\") }",
        "3 -3 0\n<   3>\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { OFMT = \"%.1f%%\"; print 3.75; OFMT = \"text\"; "
        "print 3.75, 4 }",
        "3.8%\ntext 4\n"));

    return true;
}

/*
d_tests_dawk_language_whole
  A whole number's text.
  Tests the following:
  - 2^63 and what is above it, to below 2^64, in full and positive; -2^63 too
  - past 2^64, by the format
*/
bool
d_tests_dawk_language_whole(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { print 2^53, 2^63 - 1024, 2^63, -2^63, 2^64 - 2048 }",
        "9007199254740992 9223372036854774784 9223372036854775808 "
        "-9223372036854775808 18446744073709549568\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { print 2^64, 1e300, -2^64 }",
        "1.84467e+19 1e+300 -1.84467e+19\n"));

    return true;
}

/*
d_tests_dawk_language_specials
  A special variable assigned a variable that was never set.
  Tests the following:
  - ORS and OFS so assigned write nothing, and SUBSEP joins with nothing
  - FS so assigned splits a record into its characters, as "" does
*/
bool
d_tests_dawk_language_specials(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { ORS = unset; print 1, 2; OFS = unset; print 3, 4; "
        "SUBSEP = unset; a[\"x\", \"y\"] = 1; print (\"xy\" in a) }",
        "1 2341"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { FS = unset; $0 = \"abc\"; print NF, $2 }",
        "3 b\n"));

    return true;
}

/*
d_tests_dawk_language_separators
  A separator that can match nothing.
  Tests the following:
  - split's pattern, and FS, separate at each match that is not empty: at the
    text's start, within it and at its end
  - one that matches nothing but the empty string leaves the text whole
*/
bool
d_tests_dawk_language_separators(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { n = split(\"abxb\", a, /b*/); "
        "print n, a[1], a[2], \"<\" a[3] \">\"; "
        "n = split(\"bbab\", a, /b*/); print n, \"<\" a[1] \">\", a[2]; "
        "n = split(\"a,b;,c\", a, \"[,;]*\"); "
        "print n, a[1], a[2], a[3] }",
        "3 a x <>\n3 <> a\n3 a b c\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { FS = \" *\"; $0 = \"x y  z\"; print NF, $1, $2, $3; "
        "FS = \"q*\"; $0 = \"x y\"; print NF, $1 }",
        "3 x y z\n1 x y\n"));

    return true;
}

/*
d_tests_dawk_language_arguments
  A function's arguments.
  Tests the following:
  - NF, which is computed when it is read, is passed as the number it is, 0
    among them, and stays what it was
  - a name that holds nothing still becomes the array its function makes of
    it, and one the function only reads is nothing
*/
bool
d_tests_dawk_language_arguments(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "function last(n) { return $n } function same(v) { return v } "
        "BEGIN { $0 = \"a b c\"; print last(NF), same(NF), NF; "
        "$0 = \"\"; print same(NF), NF }",
        "c 3 3\n0 0\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "function fill(t) { t[\"k\"] = 7 } function same(v) { return v } "
        "BEGIN { fill(made); print made[\"k\"]; "
        "print \"<\" same(unset) \">\" }",
        "7\n<>\n"));

    return true;
}

/*
d_tests_dawk_language_fields
  What an assigned field, and an assigned $0, are compared and tested as.
  Tests the following:
  - a string constant that looks like a number stays a string, in a field, in
    $0, and from sub: "3.0" is not 3, and "0" is true
  - a number stays the number it is, past the digits its text has, and $0
    takes the text; one never set stays nothing
  - a field copied from one that was input is input still, and so is what an
    assigned $0 is split into; a $0 made again from its fields is a string
*/
bool
d_tests_dawk_language_fields(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { $0 = \"a b\"; $1 = \"3.0\"; $3 = \"0\"; "
        "print ($1 == 3), ($3) ? \"true\" : \"false\"; "
        "$0 = \"3.0\"; print ($0 == 3), ($1 == 3); "
        "$0 = \"8 8\"; sub(/8/, \"9.0\", $1); print ($1 == 9), ($2 == 8) }",
        "0 true\n0 1\n0 1\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { $0 = \"a b\"; $1 = 3.14159265; "
        "print ($1 == 3.14159265), ($1 == 3.14159), $0; "
        "$0 = 3.14159265; print ($0 == 3.14159265), ($1 == 3.14159265); "
        "$0 = unset; print ($0 == 0), ($0 == \"\"), NF }",
        "1 0 3.14159 b\n1 0\n1 1 0\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { $0 = \"5.0 7\"; $3 = $1; print ($1 == 5), ($3 == 5); "
        "$0 = \"5.0\"; $1 = $1; print ($1 == 5), ($0 == 5) }",
        "1 1\n1 0\n"));

    return true;
}

/*
d_tests_dawk_language_printf
  printf's %s and its stars.
  Tests the following:
  - a text with a NUL in it is written whole, and measured whole for its
    width, its precision and where it stands
  - a precision given by a star below 0 is no precision; a width so given is
    to the left
*/
bool
d_tests_dawk_language_printf(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { printf \"%s|%5s|%-5s|%.2s|%5.2s|%s|\", \"a\\0b\", "
        "\"c\\0d\", \"e\\0f\", \"g\\0h\", \"i\\0j\", \"\" }",
        "a\0b|  c\0d|e\0f  |g\0|   i\0||"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { printf \"%.*d|%.*s|%.*f|%*s|%-*s|%*.*f|\", -1, 5, "
        "-1, \"abc\", -1, 2.5, -4, \"x\", -4, \"y\", 6, 2, 3.14159 }",
        "5|abc|2.500000|x   |y   |  3.14|"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { printf \"%05s|%+3s|%10.3s|\", \"a\", \"b\", \"cdefg\" }",
        "    a|  b|       cde|"));

    return true;
}

/*
d_tests_dawk_language_calls
  What srand and system give, and what substr and exit make of a number no
integer holds.
  Tests the following:
  - srand() with no seed takes the time of day, and gives the seed before it
  - the same seed gives the same numbers
  - a seed comes back as it was given, below 0 and past 2^32 too
  - a start before a text is its first character, and the length is counted
    from there, each a whole number; one far past its end gives nothing, and
    one that is no number the whole text; a status past an int's range is the
    greatest
  - system gives the command's exit status, and 256 and the signal for one
    that a signal ended
*/
bool
d_tests_dawk_language_calls(void)
{
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { srand(7); print srand(); print (srand() > 1000000000); "
        "srand(5); x = rand(); srand(5); print (x == rand()) }",
        "7\n1\n1\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { srand(-1); print srand(2^32 + 1), srand(1e20), srand(0) }",
        "-1 4294967297 1e+20\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { nan = log(-1); print substr(\"abc\", 1e20) \"|\" "
        "substr(\"abc\", nan) \"|\" substr(\"abc\", 2, nan) \"|\" "
        "substr(\"abc\", 2, 1e300) }",
        "|abc||bc\n"));
    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { print substr(\"hello\", 0, 3), substr(\"hello\", -1, 4), "
        "substr(\"hello\", 0.4, 2), substr(\"hello\", -3), "
        "substr(\"hello\", 1.6, 2.5), substr(\"hello\", 1.5, 0.6) \"|\" }",
        "hel hell he hello he |\n"));

    struct dj_tests_dawk_run run = {0};

    D_TEST_REQUIRE(d_tests_dawk_open(&run,
                                     "BEGIN { exit 1e20 }"));
    D_TEST_EXPECT(d_awk_interp_run(run.interp) == INT_MAX);
    d_tests_dawk_close(&run);

    D_TEST_EXPECT(D_INTERNAL_COMPUTES(
        "BEGIN { print system(\"exit 3\"), system(\"true\"), "
        "system(\"kill -9 $$\") }",
        "3 0 265\n"));

    return true;
}
