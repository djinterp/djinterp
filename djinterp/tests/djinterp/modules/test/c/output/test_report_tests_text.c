/*******************************************************************************
* djinterp [test.output]                                test_report_tests_text.c
*
* The text block of test_report_tests.h: the pass rates and ratios, and the
* file names, given a date and time and from the clock.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_tests.h"  // corresponding header
// std
#include <ctype.h>   // isdigit
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp, strlen


/*
d_internal_tests_test_report_name
  The file name a pattern gives at the fixed moment 20261212 103000, into
`_out`, which is emptied first; whether it is `_expected`.
*/
static bool
d_internal_tests_test_report_name(
    struct dj_string* _out,
    const char*       _pattern,
    const char*       _module,
    size_t            _index,
    const char*       _title,
    const char*       _ext,
    const char*       _expected
)
{
    d_string_clear(_out);

    return ( (d_test_report_file_name_at(_pattern,
                                         _module,
                                         _index,
                                         _title,
                                         _ext,
                                         "20261212",
                                         "103000",
                                         _out)) &&
             (strcmp(d_test_report_text(_out),
                     _expected) == 0) );
}

/*
d_tests_test_report_rates
  A zero total gives 0.00%; rates round to two places, 100.00% for all, and
more than all is more than 100; ratios read passed/total; both append.
*/
bool
d_tests_test_report_rates(void)
{
    struct dj_string s = { 0, NULL, 0 };

    D_TEST_REQUIRE(d_test_report_pass_rate(0u,
                                           0u,
                                           &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "0.00%") == 0);

    d_string_clear(&s);
    D_TEST_REQUIRE(d_test_report_pass_rate(2u,
                                           3u,
                                           &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "66.67%") == 0);

    d_string_clear(&s);
    D_TEST_REQUIRE(d_test_report_pass_rate(1u,
                                           8u,
                                           &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "12.50%") == 0);

    d_string_clear(&s);
    D_TEST_REQUIRE(d_test_report_pass_rate(93u,
                                           93u,
                                           &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "100.00%") == 0);

    d_string_clear(&s);
    D_TEST_REQUIRE(d_test_report_pass_rate(3u,
                                           2u,
                                           &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "150.00%") == 0);

    // a ratio, appended after a rate
    D_TEST_REQUIRE(d_test_report_ratio(80u,
                                       93u,
                                       &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "150.00%80/93") == 0);

    d_string_free_contents(&s);

    return true;
}

/*
d_tests_test_report_file_names
  An empty pattern is {module}.{ext}; each placeholder takes its fact, as
often as it appears; the module and title are cleaned and the extension is
not; literals and folders stay; an unknown placeholder stays; a value that
holds a placeholder is not read again; NULLs are empty; the name appends;
the clock's date is eight digits.
*/
bool
d_tests_test_report_file_names(void)
{
    struct dj_string s = { 0, NULL, 0 };
    size_t           i = 0;

    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "",
                                                     "core",
                                                     0u,
                                                     "T",
                                                     "pdf",
                                                     "core.pdf"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     NULL,
                                                     "core",
                                                     0u,
                                                     "T",
                                                     "pdf",
                                                     "core.pdf"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(
                       &s,
                       "out/{title}_{index}_{module}_"
                       "{date}{time}.{ext}",
                       "parse",
                       7u,
                       "nightly",
                       "html",
                       "out/nightly_7_parse_"
                       "20261212103000.html"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{module}-{module}",
                                                     "m",
                                                     0u,
                                                     "",
                                                     "",
                                                     "m-m"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{module}.{ext}",
                                                     "a/b c:d*e",
                                                     0u,
                                                     "",
                                                     "p/f",
                                                     "a_b_c_d_e.p/f"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{title}",
                                                     "m",
                                                     0u,
                                                     "x\ty|z",
                                                     "",
                                                     "x_y_z"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{nope}.{ext}",
                                                     "m",
                                                     0u,
                                                     "",
                                                     "txt",
                                                     "{nope}.txt"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{module",
                                                     "m",
                                                     0u,
                                                     "",
                                                     "",
                                                     "{module"));

    // a value that holds a placeholder stays literal
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{module}.{ext}",
                                                     "{title}",
                                                     0u,
                                                     "SECRET",
                                                     "pdf",
                                                     "{title}.pdf"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{module}.{ext}",
                                                     "{ext}",
                                                     0u,
                                                     "T",
                                                     "pdf",
                                                     "{ext}.pdf"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "{title}",
                                                     "m",
                                                     0u,
                                                     "{module}",
                                                     "pdf",
                                                     "{module}"));
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "x.{ext}",
                                                     "m",
                                                     0u,
                                                     "",
                                                     "{module}",
                                                     "x.{module}"));

    // NULL facts read as empty
    D_TEST_REQUIRE(d_internal_tests_test_report_name(&s,
                                                     "[{module}|{title}|{ext}]",
                                                     NULL,
                                                     0u,
                                                     NULL,
                                                     NULL,
                                                     "[||]"));

    // the name appends
    d_string_clear(&s);
    D_TEST_REQUIRE(d_string_assign_cstr(&s,
                                        "dir/"));
    D_TEST_REQUIRE(d_test_report_file_name_at("{module}",
                                              "m",
                                              0u,
                                              NULL,
                                              NULL,
                                              NULL,
                                              NULL,
                                              &s));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&s),
                          "dir/m") == 0);

    // the clock's date: eight digits, this century
    d_string_clear(&s);
    D_TEST_REQUIRE(d_test_report_file_name("{date}",
                                           NULL,
                                           0u,
                                           NULL,
                                           NULL,
                                           &s));
    D_TEST_REQUIRE(strlen(d_test_report_text(&s)) == 8u);

    // each character a digit
    for (i = 0; i < 8u; ++i)
    {
        D_TEST_REQUIRE(isdigit((unsigned char)s.text[i]) != 0);
    }

    D_TEST_REQUIRE( (s.text[0] == '2') &&
                    (s.text[1] == '0') );

    d_string_free_contents(&s);

    return true;
}
