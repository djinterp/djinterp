/*******************************************************************************
* djinterp [cpp][test]                                 test_suite_tests_text.cpp
*
* test_suite.h from C++, section 3: text checks on C++'s strings, and a text
* check made under C++'s run_module, where no C suite is running and its check
* sink takes the check.
*
*
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_text.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.15
*                                                            revised: 2026.11.22
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <string>  // std::string
// djinterp
#include "../../../../../inc/djinterp/modules/test/cpp/test_text.hpp"  // d_test_suite_check_text


NS_DJINTERP
NS_TESTING


/*
suite_inner_text
  An inner test that compares a std::string's bytes, CRLF and all, with an LF
text, then with one that differs.
*/
static bool
suite_inner_text()
{
    const std::string written("frame   2  shell\r\n");

    D_TEST_REQUIRE_TEXT(d_test_text_buffer(written.data(),
                                           written.size()),
                        d_test_text_cstr("frame   2  shell\n"));
    D_TEST_REQUIRE_TEXT(d_test_text_buffer(written.data(),
                                           written.size()),
                        d_test_text_cstr("frame  2  shell\n"));

    return true;
}

/*
tests_suite_text_in_cpp
  D_TEST_REQUIRE_TEXT on a std::string's bytes.
  Tests the following:
  - the first check holds, a CR before the LF ignored; the second fails and
    its note is the agreed example, word for word
*/
bool
tests_suite_text_in_cpp()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_text,
                                                     "two text checks");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(summary.checks == 2);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(report.find(": line 1 differs, at column 8\n"
                               "                 got:  "
                               "\"frame   2  shell\"\n"
                               "                 want: "
                               "\"frame  2  shell\"\n") != std::string::npos);

    return true;
}

// text_sink_tally
//   struct: what the text test's own sink was given.
struct text_sink_tally
{
    int         checks;
    int         failed;
    std::string note;
};

/*
text_sink_check
  The text test's sink's check function.
*/
static void
text_sink_check(
    void*       _context,
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    text_sink_tally* const tally = static_cast<text_sink_tally*>(_context);

    (void)_text;
    (void)_message;
    (void)_file;
    (void)_line;
    ++tally->checks;

    if (!_result)
    {
        ++tally->failed;
    }

    return;
}

/*
text_sink_note
  The text test's sink's note function.
*/
static void
text_sink_note(
    void*       _context,
    const char* _text
)
{
    static_cast<text_sink_tally*>(_context)->note += (_text) ? _text : "";

    return;
}

/*
tests_suite_text_no_suite
  A text check with a NULL suite goes to the check sink installed: run_module
installs one, and this test installs its own over it, so its expected
failures are counted there and not against this test. With no sink, and no C
suite running, it answers by its return alone and writes a failure to stderr.
  Tests the following:
  - under its own sink: the same texts, then texts that differ: two checks,
    one failed, and the note says where, after the check
  - with no sink: the same texts: true; texts that differ, and a file that is
    not there: false (two lines on stderr say so, named as expected failures)
  - run_module's sink is installed again after
*/
bool
tests_suite_text_no_suite()
{
    text_sink_tally                 tally = { 0, 0, std::string() };
    const struct dj_test_check_sink sink  = { &text_sink_check,
                                              NULL,
                                              &text_sink_note,
                                              &tally };

    const struct dj_test_check_sink* const outer =
        d_test_suite_set_check_sink(&sink);

    const bool same   = d_test_suite_check_text(NULL,
                                                "same",
                                                d_test_text_cstr("a\r\nb\r\n"),
                                                d_test_text_cstr("a\nb\n"));
    const bool differ = d_test_suite_check_text(NULL,
                                                "differs",
                                                d_test_text_cstr("a\n"),
                                                d_test_text_cstr("b\n"));

    // no sink: the return alone, and stderr
    (void)d_test_suite_set_check_sink(NULL);

    const bool alone   = d_test_suite_check_text(NULL,
                                                 "same",
                                                 d_test_text_cstr("a\n"),
                                                 d_test_text_cstr("a\n"));
    const bool failure = d_test_suite_check_text(NULL,
                                                 "an expected failure",
                                                 d_test_text_cstr("a\n"),
                                                 d_test_text_cstr("b\n"));
    const bool missing = d_test_suite_check_text(NULL,
                                                 "an expected failure",
                                                 d_test_text_cstr("a\n"),
                                                 d_test_text_file(
                                                     "test_suite_not_there"));

    const struct dj_test_check_sink* const none =
        d_test_suite_set_check_sink(outer);

    // run_module's sink is back: this test's own checks
    D_TEST_REQUIRE(outer != NULL);
    D_TEST_REQUIRE(none == NULL);
    D_TEST_REQUIRE(same);
    D_TEST_REQUIRE(!differ);
    D_TEST_REQUIRE(tally.checks == 2);
    D_TEST_REQUIRE(tally.failed == 1);
    D_TEST_REQUIRE(tally.note.find("differs: line 1 differs") == 0);
    D_TEST_REQUIRE(alone);
    D_TEST_REQUIRE(!failure);
    D_TEST_REQUIRE(!missing);

    return true;
}


// the parity cases: each compared once through the C face and once through
// check_text, each side in a different form
static int text_parity_case = 0;

static const std::string text_parity_crlf("frame   2  shell\r\n");
static const std::string text_parity_nul("a\0b\n", 4);
static const std::string text_parity_short("one\ntwo\n");

/*
text_parity_inner_c
  An inner test that makes the case's check through the C face.
*/
static bool
text_parity_inner_c()
{
    switch (text_parity_case)
    {
        case 0:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_buffer(text_parity_crlf.data(),
                                   text_parity_crlf.size()),
                d_test_text_cstr("frame   2  shell\n"));
        case 1:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_buffer("frame  2  shell\n", 16),
                d_test_text_cstr("frame   2  shell\n"));
        case 2:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_cstr("one\n"),
                d_test_text_buffer(text_parity_short.data(),
                                   text_parity_short.size()));
        case 3:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_buffer(text_parity_nul.data(),
                                   text_parity_nul.size()),
                d_test_text_buffer("a\0c\n", 4));
        case 4:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_buffer(text_parity_short.data(),
                                   text_parity_short.size()),
                d_test_text_file("test_text_parity_not_there"));
        default:
            return d_test_suite_check_text(
                NULL, "the case",
                d_test_text_cstr(NULL),
                d_test_text_cstr("x\n"));
    }
}

/*
text_parity_inner_cpp
  The same check through check_text, each side as a C++ test holds it.
*/
static bool
text_parity_inner_cpp()
{
    switch (text_parity_case)
    {
        case 0:
            // a std::string, and a C string
            return ::djinterp::test::check_text(
                "the case", text_parity_crlf, "frame   2  shell\n");
        case 1:
            // a pointer and a length, or a std::string_view
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
            return ::djinterp::test::check_text(
                "the case",
                std::string_view("frame  2  shell\n", 16),
                "frame   2  shell\n");
#else
            return ::djinterp::test::check_text(
                "the case",
                ::djinterp::test::text_arg("frame  2  shell\n", 16),
                "frame   2  shell\n");
#endif
        case 2:
            // a dj_test_text, and a std::string
            return ::djinterp::test::check_text(
                "the case", d_test_text_cstr("one\n"), text_parity_short);
        case 3:
            // a std::string holding a NUL, and a pointer and a length
            return ::djinterp::test::check_text(
                "the case",
                text_parity_nul,
                ::djinterp::test::text_arg("a\0c\n", 4));
        case 4:
            // a file, and a name built in a temporary that the check copies
            return ::djinterp::test::check_text(
                std::string("the ") + "case",
                text_parity_short,
                ::djinterp::test::text_file("test_text_parity_not_there"));
        default:
            // no text
            return ::djinterp::test::check_text(
                "the case", static_cast<const char*>(NULL), "x\n");
    }
}

/*
text_parity_rename
  Replaces every _from in _report with _to.
*/
static void
text_parity_rename(
    std::string& _report,
    const char*  _from,
    const char*  _to
)
{
    const std::string            from(_from);
    const std::string            to(_to);
    std::string::size_type       at = 0;

    while ( (at = _report.find(from, at)) != std::string::npos )
    {
        _report.replace(at, from.size(), to);
        at += to.size();
    }
}

/*
tests_suite_text_parity
  check_text gives the C face's verdict and note, case for case.
  Tests the following:
  - six cases, each run as a one-test module through the C face and through
    check_text: the same texts with a CR before the LF; texts that differ at a
    column; one side shorter; a NUL inside a line; a file that is not there;
    and no text
  - each pair has the same verdict, the same counts, and the same report,
    byte for byte
  - the two cases that should hold, hold (the first), and the rest fail
*/
bool
tests_suite_text_parity()
{
    const struct dj_test_case_spec c_row   = D_TEST_CASE(text_parity_inner_c,
                                                         "the C face");
    const struct dj_test_case_spec cpp_row = D_TEST_CASE(
                                                 text_parity_inner_cpp,
                                                 "check_text");
    bool                           all     = true;

    for (text_parity_case = 0; text_parity_case < 6; ++text_parity_case)
    {
        struct dj_test_summary c_summary   = {};
        struct dj_test_summary cpp_summary = {};
        int                    c_code      = 0;
        int                    cpp_code    = 0;
        std::string            c_report;
        std::string            cpp_report;

        D_TEST_REQUIRE(suite_run_row(c_row, c_summary, c_code, c_report));
        D_TEST_REQUIRE(suite_run_row(cpp_row, cpp_summary, cpp_code,
                                     cpp_report));

        // the rows' own names and descriptions are the only bytes that may
        // differ
        text_parity_rename(c_report, "text_parity_inner_c", "the row");
        text_parity_rename(c_report, "the C face", "the row's text");
        text_parity_rename(cpp_report, "text_parity_inner_cpp", "the row");
        text_parity_rename(cpp_report, "check_text", "the row's text");

        all = D_TEST_EXPECT(c_summary.checks == cpp_summary.checks) && all;
        all = D_TEST_EXPECT(c_summary.checks_failed ==
                            cpp_summary.checks_failed) && all;
        all = D_TEST_EXPECT(c_code == cpp_code) && all;
        all = D_TEST_EXPECT(c_report == cpp_report) && all;
        all = D_TEST_EXPECT(c_summary.checks == 1) && all;
        all = D_TEST_EXPECT(c_summary.checks_failed ==
                            ((text_parity_case == 0) ? 0u : 1u)) && all;
    }

    return all;
}


NS_END  // testing
NS_END  // djinterp
