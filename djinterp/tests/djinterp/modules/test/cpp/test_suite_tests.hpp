/*******************************************************************************
* djinterp [test]                                           test_suite_tests.hpp
*
* DTest's C face, test_suite.h, as C++ suites use it: its check macros in C++
* test functions, and D_TEST_CASE writing rows of C++'s tables as well as C's.
*   The C face's own suite (tests/djinterp/modules/test/c) holds its behaviour;
* this one holds what only C++ can show: a template's comma inside a check, a
* row of C++'s DTestSpec, a text check made under C++'s run_module, where no
* C suite is running, and run_module's check sink, which counts its tests'
* checks. Each check of a C suite's counts runs that suite as
* an inner one, reporting to a temporary file, as the C face's suite does.
*   The suite's own rows are written with D_TEST_CASE, and its runner hands
* them to run_module, so the suite runs only if those rows are right.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.15
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
    1.  Inner suites
2.  TESTS
    -----
    1.  Checks
    2.  Rows
    3.  Text
    4.  The check sink
    5.  C linkage
    6.  Exceptions
    7.  Endings
    8.  Values
    9.  The assertion kit
    10. Marks and tags
    11. Cases from a table
    12. Snapshots
    13. Tolerances and matchers
    14. Retries and quarantine
    15. Fakes
    16. Fixtures
    17. Probes
    18. Jobs
    19. Mocks
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_CPP_MODULES_TEST_TEST_SUITE_TESTS_HPP
#define DJINTERP_TESTS_CPP_MODULES_TEST_TEST_SUITE_TESTS_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, std::tmpfile, tmpfile_s, std::rewind,
                    // std::fread
#include <string>   // std::string
// djinterp
#include "djinterp/cpp/djinterp.hpp"                     // framework root
#include "djinterp/modules/test/c/test_suite.h"          // under test
#ifdef DTEST_SPEC_MODE
    #include "djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  FIXTURES
//==============================================================================
#ifndef DTEST_SPEC_MODE

// 1.1    Inner suites
//------------------------------------------------------------------------------
// suite_scratch
//   function: the C library's own anonymous temporary file, or nullptr.
// Microsoft's runtime is given tmpfile_s: it deprecates tmpfile (C4996),
// which /sdl makes an error.
inline
std::FILE*
suite_scratch()
{
#if defined(_MSC_VER)
    std::FILE* stream = nullptr;

    // tmpfile_s answers with the reason; the stream is nullptr on failure
    if (::tmpfile_s(&stream) != 0)
    {
        return nullptr;
    }

    return stream;
#else
    return std::tmpfile();
#endif  // _MSC_VER
}

// suite_run_row
//   function: runs one C row as a one-block module in an inner suite that
// reports to a temporary file, and gives back its counts, exit code and
// report. Returns false when the inner suite could not be made.
inline
bool
suite_run_row(
    const struct dj_test_case_spec& _row,
    struct dj_test_summary&         _summary,
    int&                            _code,
    std::string&                    _report
)
{
    const struct dj_test_block_spec  block  = { "inner_block",
                                                "the inner block",
                                                &_row,
                                                1,
                                                nullptr,
                                                nullptr,
                                                nullptr,
                                                nullptr,
                                                nullptr };
    const struct dj_test_module_spec module = { "inner",
                                                "the inner module",
                                                &block,
                                                1,
                                                nullptr,
                                                nullptr,
                                                nullptr };
    struct dj_test_suite_options     options = {};
    std::FILE* const                 stream  = suite_scratch();
    struct dj_test_suite* const      suite   = d_test_suite_new();

    _report.clear();

    // both made, or neither kept
    if ( (!stream) ||
         (!suite) )
    {
        // the stream, when it was made
        if (stream)
        {
            std::fclose(stream);
        }

        d_test_suite_free(suite);

        return false;
    }

    d_test_suite_options_init(&options);
    options.table  = false;
    options.stream = stream;
    d_test_suite_set_options(suite,
                             &options);
    d_test_suite_add_module(suite,
                            &module);
    _code = d_test_suite_run(suite,
                             &_summary);
    d_test_suite_free(suite);
    std::rewind(stream);

    char        buffer[512] = {0};
    std::size_t got         = 0;

    // the report, read back whole
    while ( (got = std::fread(buffer,
                              1,
                              sizeof(buffer),
                              stream)) != 0 )
    {
        _report.append(buffer,
                       got);
    }

    std::fclose(stream);

    return true;
}

#endif  // !DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Checks
//------------------------------------------------------------------------------
bool tests_suite_require_commas();

bool tests_suite_expect_commas();

// 2.2    Rows
//------------------------------------------------------------------------------
bool tests_suite_case_c_row();

bool tests_suite_case_cpp_row();

// 2.3    Text
//------------------------------------------------------------------------------
bool tests_suite_text_in_cpp();

bool tests_suite_text_no_suite();

bool tests_suite_text_parity();

// 2.4    The check sink
//------------------------------------------------------------------------------
bool tests_suite_sink_counts();

bool tests_suite_sink_once();

// 2.5    C linkage
//------------------------------------------------------------------------------
bool tests_suite_linkage_options();

bool tests_suite_linkage_cvar();

// 2.6    Exceptions
//------------------------------------------------------------------------------
bool tests_suite_throws_pass();

bool tests_suite_throws_fail();

bool tests_suite_throws_require();

bool tests_suite_throws_cpp_run();

bool tests_suite_throws_in_suite();

// 2.7    Endings
//------------------------------------------------------------------------------
bool tests_suite_endings_capture();

bool tests_suite_endings_hold();

bool tests_suite_endings_throw();

bool tests_suite_endings_cpp_run();

// 2.8    Values
//------------------------------------------------------------------------------
bool tests_suite_compare_text();

bool tests_suite_compare_fail();

bool tests_suite_compare_pass();

bool tests_suite_compare_split();

bool tests_suite_compare_cpp_run();

bool tests_suite_compare_in_suite();

// 2.9    The assertion kit
//------------------------------------------------------------------------------
bool tests_suite_kit_cpp_run();

bool tests_suite_kit_static();

// 2.10   Marks and tags
//------------------------------------------------------------------------------
bool tests_suite_marks_cpp_run();

bool tests_suite_marks_cpp_verdicts();

bool tests_suite_marks_cpp_words();

bool tests_suite_marks_cpp_tags();

// 2.11   Cases from a table
//------------------------------------------------------------------------------
bool tests_suite_each_cpp_of();

bool tests_suite_each_cpp_run();

bool tests_suite_each_cpp_made();

// 2.12   Snapshots
//------------------------------------------------------------------------------
bool tests_suite_snapshot_cpp_run();

// 2.13   Tolerances and matchers
//------------------------------------------------------------------------------
bool tests_suite_match_cpp_matchers();

bool tests_suite_match_cpp_run();

// 2.14   Retries and quarantine
//------------------------------------------------------------------------------
bool tests_suite_flaky_cpp_retries();

bool tests_suite_flaky_cpp_quarantine();

// 2.15   Fakes
//------------------------------------------------------------------------------
bool tests_suite_fake_cpp_calls();

bool tests_suite_fake_cpp_runner();

// 2.16   Fixtures
//------------------------------------------------------------------------------
bool tests_suite_fixture_cpp_scopes();

// 2.17   Probes
//------------------------------------------------------------------------------
bool tests_suite_probe_cpp_tests();

// 2.18   Jobs
//------------------------------------------------------------------------------
bool tests_suite_jobs_cpp_options();

bool tests_suite_jobs_cpp_pool();

bool tests_suite_jobs_cpp_child();

bool tests_suite_jobs_cpp_threads();

// 2.19   Mocks
//------------------------------------------------------------------------------
bool tests_suite_mock_cpp_calls();

bool tests_suite_mock_cpp_runner();

bool tests_suite_mock_cpp_class_met();

bool tests_suite_mock_cpp_class_runner();


//==============================================================================
// 3.  SPEC
//==============================================================================
#ifdef DTEST_SPEC_MODE

// 3.1    The provider
//------------------------------------------------------------------------------
// suite_spec
//   function: the suite's spec, every row written by D_TEST_CASE.
inline
::djinterp::test::DModuleSpec
suite_spec()
{
    return ::djinterp::test::DModuleSpec{
        "test_suite",
        "test_suite.h, DTest's C face, from C++: its check macros and rows",
        {
            ::djinterp::test::DBlockSpec{
                "checks",
                "D_TEST_REQUIRE and D_TEST_EXPECT with a template's comma",
                {
                    D_TEST_CASE(tests_suite_require_commas,
                                "REQUIRE takes is_same<A, B>, unwrapped"),
                    D_TEST_CASE(tests_suite_expect_commas,
                                "EXPECT takes it too, and goes on")
                }
            },
            ::djinterp::test::DBlockSpec{
                "rows",
                "D_TEST_CASE, in a C table and in a C++ one",
                {
                    D_TEST_CASE(tests_suite_case_c_row,
                                "a dj_test_case_spec row, from C++"),
                    D_TEST_CASE(tests_suite_case_cpp_row,
                                "a DTestSpec row, named after its function")
                }
            },
            ::djinterp::test::DBlockSpec{
                "text",
                "text checks from C++",
                {
                    D_TEST_CASE(tests_suite_text_in_cpp,
                                "REQUIRE_TEXT on std::string's bytes"),
                    D_TEST_CASE(tests_suite_text_no_suite,
                                "a text check goes to the sink, or "
                                "answers alone"),
                    D_TEST_CASE(tests_suite_text_parity,
                                "check_text gives the C face's "
                                "verdict and note")
                }
            },
            ::djinterp::test::DBlockSpec{
                "sink",
                "run_module's check sink",
                {
                    D_TEST_CASE(tests_suite_sink_counts,
                                "run_test counts checks as a C suite does"),
                    D_TEST_CASE(tests_suite_sink_once,
                                "each test runs once; the report counts checks")
                }
            },
            ::djinterp::test::DBlockSpec{
                "linkage",
                "DTest's C headers called from C++",
                {
                    D_TEST_CASE(tests_suite_linkage_options,
                                "test_options.h's functions link from C++"),
                    D_TEST_CASE(tests_suite_linkage_cvar,
                                "test_cvar.h's functions link from C++")
                }
            },
            ::djinterp::test::DBlockSpec{
                "throws",
                "test_throws.hpp's exception checks",
                {
                    D_TEST_CASE(tests_suite_throws_pass,
                                "each form holds for what it asks"),
                    D_TEST_CASE(tests_suite_throws_fail,
                                "each fails, saying what it found"),
                    D_TEST_CASE(tests_suite_throws_require,
                                "REQUIRE returns from the test"),
                    D_TEST_CASE(tests_suite_throws_cpp_run,
                                "run_test counts them through its sink"),
                    D_TEST_CASE(tests_suite_throws_in_suite,
                                "CHECK records in the suite given")
                }
            },
            ::djinterp::test::DBlockSpec{
                "endings",
                "a test's output, and how an expression ends, from C++",
                {
                    D_TEST_CASE(tests_suite_endings_capture,
                                "std::cout and std::cerr are captured"),
                    D_TEST_CASE(tests_suite_endings_hold,
                                "std::exit and std::abort, judged in a child"),
                    D_TEST_CASE(tests_suite_endings_throw,
                                "a throw ends the child; the check says so"),
                    D_TEST_CASE(tests_suite_endings_cpp_run,
                                "run_test counts them through its sink")
                }
            },
            ::djinterp::test::DBlockSpec{
                "compare",
                "cpp/test_compare.hpp's checks that keep both values",
                {
                    D_TEST_CASE(tests_suite_compare_text,
                                "to_test_text for each kind, a type's own"),
                    D_TEST_CASE(tests_suite_compare_fail,
                                "each side's value shown beneath a check"),
                    D_TEST_CASE(tests_suite_compare_pass,
                                "strings by strcmp; REQUIRE_THAT holds"),
                    D_TEST_CASE(tests_suite_compare_split,
                                "REQUIRE_THAT's labels from its text"),
                    D_TEST_CASE(tests_suite_compare_cpp_run,
                                "run_test says each value's line"),
                    D_TEST_CASE(tests_suite_compare_in_suite,
                                "CHECK records in the suite given")
                }
            },
            ::djinterp::test::DBlockSpec{
                "kit",
                "test_kit.h's checks under run_test",
                {
                    D_TEST_CASE(tests_suite_kit_cpp_run,
                                "eventually, a plan and a change, by sink"),
                    D_TEST_CASE(tests_suite_kit_static,
                                "static checks count, through the sink")
                }
            },
            ::djinterp::test::DBlockSpec{
                "marks",
                "test_marks.h's marks and tags under run_test",
                {
                    D_TEST_CASE(tests_suite_marks_cpp_run,
                                "xfail, xpass and unsupported, by sink"),
                    D_TEST_CASE(tests_suite_marks_cpp_verdicts,
                                "a run's status and word, in the C face's "
                                "order"),
                    D_TEST_CASE(tests_suite_marks_cpp_words,
                                "the marks' statuses, table words and "
                                "counts in a module's run"),
                    D_TEST_CASE(tests_suite_marks_cpp_tags,
                                "a spec's tags, and the filter's tag:")
                }
            },
            ::djinterp::test::DBlockSpec{
                "each",
                "test_each.hpp's sources under run_test and the run",
                {
                    D_TEST_CASE(tests_suite_each_cpp_of,
                                "containers and arrays as sources"),
                    D_TEST_CASE(tests_suite_each_cpp_run,
                                "every case in one test, or one alone"),
                    D_TEST_CASE(tests_suite_each_cpp_made,
                                "each case a test of its own, name[case]")
                }
            },
            ::djinterp::test::DBlockSpec{
                "snapshot",
                "test_snapshot.h under run_test, named by the sink",
                {
                    D_TEST_CASE(tests_suite_snapshot_cpp_run,
                                "new, check and pending, by the test's name")
                }
            },
            ::djinterp::test::DBlockSpec{
                "match",
                "test_match.hpp's matchers, and their checks",
                {
                    D_TEST_CASE(tests_suite_match_cpp_matchers,
                                "each matcher's verdict and description"),
                    D_TEST_CASE(tests_suite_match_cpp_run,
                                "a failing match's line and value")
                }
            },
            ::djinterp::test::DBlockSpec{
                "flaky",
                "retries, flaky tests and quarantine under the runner",
                {
                    D_TEST_CASE(tests_suite_flaky_cpp_retries,
                                "a failing test run again, its hooks too"),
                    D_TEST_CASE(tests_suite_flaky_cpp_quarantine,
                                "a failure in quarantine, told as skipped")
                }
            },
            ::djinterp::test::DBlockSpec{
                "fake",
                "test_fake.h's fakes from C++, and the runner's resets",
                {
                    D_TEST_CASE(tests_suite_fake_cpp_calls,
                                "the C macros' fakes, from C++"),
                    D_TEST_CASE(tests_suite_fake_cpp_runner,
                                "every fake new for each test")
                }
            },
            ::djinterp::test::DBlockSpec{
                "fixture",
                "test_fixture.h's fixtures under the runner",
                {
                    D_TEST_CASE(tests_suite_fixture_cpp_scopes,
                                "fixtures in their scopes, and unresolved")
                }
            },
            ::djinterp::test::DBlockSpec{
                "probe",
                "test_probe.h's probes under the runner",
                {
                    D_TEST_CASE(tests_suite_probe_cpp_tests,
                                "tests a probe keeps from running")
                }
            },
            ::djinterp::test::DBlockSpec{
                "jobs",
                "c/test_jobs.h's jobs under the runner",
                {
                    D_TEST_CASE(tests_suite_jobs_cpp_options,
                                "the options, both ways"),
                    D_TEST_CASE(tests_suite_jobs_cpp_pool,
                                "a pool: verdicts, crashes, limits, "
                                "teardowns"),
                    D_TEST_CASE(tests_suite_jobs_cpp_child,
                                "a child for each test, and a stop"),
                    D_TEST_CASE(tests_suite_jobs_cpp_threads,
                                "worker threads: verdicts, each thread's "
                                "own, refusals")
                }
            },
            ::djinterp::test::DBlockSpec{
                "mock",
                "test_mock.h's mocks from C++, test_mock.hpp's classes",
                {
                    D_TEST_CASE(tests_suite_mock_cpp_calls,
                                "the C macros' mocks, from C++"),
                    D_TEST_CASE(tests_suite_mock_cpp_runner,
                                "each test's own mocks, checked as its "
                                "body returns"),
                    D_TEST_CASE(tests_suite_mock_cpp_class_met,
                                "a mock class's expectations met and "
                                "answered"),
                    D_TEST_CASE(tests_suite_mock_cpp_class_runner,
                                "a mock class's failures, kinds and "
                                "checks")
                }
            }
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_MODULES_TEST_TEST_SUITE_TESTS_HPP
