/*******************************************************************************
* djinterp [test]                                      test_suite_tests_sink.cpp
*
* test_suite.h from C++, section 4: run_module's check sink. run_test runs a
* test once with the sink installed, so the test's checks, skips and notes
* are counted and kept as a C suite counts and keeps them; the inner tests
* here are run by run_test, whose sink takes their failures, so this test's
* own checks are not affected by them.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_sink.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

/*
sink_inner_two
  An inner test with two requires, both held.
*/
static bool
sink_inner_two()
{
    D_TEST_REQUIRE(1 + 1 == 2);
    D_TEST_REQUIRE(2 * 2 == 4);

    return true;
}

/*
sink_inner_bare
  An inner test with no check, which returns true.
*/
static bool
sink_inner_bare()
{
    return true;
}

/*
sink_inner_false
  An inner test whose require holds, and which returns false.
*/
static bool
sink_inner_false()
{
    D_TEST_REQUIRE(true);

    return false;
}

/*
sink_inner_expects
  An inner test whose second of three expectations fails, with a note; it
returns true.
*/
static bool
sink_inner_expects()
{
    (void)D_TEST_EXPECT(1 == 1);
    (void)D_TEST_EXPECT(1 == 2);
    (void)D_TEST_NOTE("noted %d", 3);
    (void)D_TEST_EXPECT(2 == 2);

    return true;
}

/*
sink_inner_skips
  An inner test that checks once, then skips.
*/
static bool
sink_inner_skips()
{
    D_TEST_REQUIRE(true);
    D_TEST_SKIP("not on this platform");
}

/*
sink_inner_nested
  An inner test that runs a C suite of its own, whose one test fails, then
checks once itself.
*/
static bool
sink_inner_nested()
{
    const struct dj_test_case_spec row = { "fails", "a failed require",
                                           &sink_inner_false };

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));

    return (summary.checks_failed == 1);
}

// sink_runs
//   variable: how many times the counting inner test has run.
static int sink_runs = 0;

/*
sink_inner_counting
  An inner test that counts its runs.
*/
static bool
sink_inner_counting()
{
    ++sink_runs;

    return true;
}

/*
tests_suite_sink_counts
  run_test counts a test's checks as a C suite does.
  Tests the following:
  - two requires held: passed, two checks, none failed, nothing said
  - no check, true returned: passed, one check
  - true required, false returned: failed, two checks, one failed, said so
  - an expectation failed and true returned: failed, three checks, one
    failed; the failure with its file and line, then the note, in order
  - a check, then a skip: skipped, one check, the reason said
  - a C suite run inside: its failure is its own, and the test passes
*/
bool
tests_suite_sink_counts()
{
    namespace dt = ::djinterp::test;

    const dt::DTestRun two     = dt::run_test(D_TEST_CASE(sink_inner_two, ""));
    const dt::DTestRun bare    = dt::run_test(D_TEST_CASE(sink_inner_bare, ""));
    const dt::DTestRun falsely = dt::run_test(
        D_TEST_CASE(sink_inner_false, ""));
    const dt::DTestRun expects = dt::run_test(
        D_TEST_CASE(sink_inner_expects, ""));
    const dt::DTestRun skips  = dt::run_test(D_TEST_CASE(sink_inner_skips, ""));
    const dt::DTestRun nested = dt::run_test(
        D_TEST_CASE(sink_inner_nested, ""));

    D_TEST_REQUIRE(two.status == dt::DTestStatus::passed);
    D_TEST_REQUIRE(two.checks == 2);
    D_TEST_REQUIRE(two.checks_failed == 0);
    D_TEST_REQUIRE(two.said.empty());

    D_TEST_REQUIRE(bare.passed());
    D_TEST_REQUIRE(bare.checks == 1);

    D_TEST_REQUIRE(falsely.status == dt::DTestStatus::failed);
    D_TEST_REQUIRE(falsely.checks == 2);
    D_TEST_REQUIRE(falsely.checks_failed == 1);
    D_TEST_REQUIRE(falsely.said.size() == 1);
    D_TEST_REQUIRE(falsely.said[0] == "FAIL the test returned false");

    D_TEST_REQUIRE(expects.status == dt::DTestStatus::failed);
    D_TEST_REQUIRE(expects.checks == 3);
    D_TEST_REQUIRE(expects.checks_failed == 1);
    D_TEST_REQUIRE(expects.said.size() == 2);
    D_TEST_REQUIRE(expects.said[0].find("test_suite_tests_sink.cpp:") !=
                   std::string::npos);
    D_TEST_REQUIRE(expects.said[0].find(": 1 == 2") != std::string::npos);
    D_TEST_REQUIRE(expects.said[1] == "noted 3");

    D_TEST_REQUIRE(skips.status == dt::DTestStatus::skipped);
    D_TEST_REQUIRE(skips.checks == 1);
    D_TEST_REQUIRE(skips.said.size() == 1);
    D_TEST_REQUIRE(skips.said[0] == "skipped: not on this platform");

    D_TEST_REQUIRE(nested.passed());
    D_TEST_REQUIRE(nested.checks == 1);

    return true;
}

/*
tests_suite_sink_once
  run_module_tests runs each test once, and the report counts its checks.
  Tests the following:
  - a module of two tests, one counting its runs: it ran once
  - the report built from the run counts each test's checks: three checks,
    two passed, in a quiet builder
*/
bool
tests_suite_sink_once()
{
    namespace dt = ::djinterp::test;

    dt::DModuleSpec module;

    module.name       = "inner";
    module.descriptor = "two tests";
    module.blocks.push_back(dt::DBlockSpec{
        "block",
        "two tests",
        { D_TEST_CASE(sink_inner_counting, "counts its runs"),
          D_TEST_CASE(sink_inner_false, "required true, returned false") } });

    sink_runs = 0;

    const dt::DModuleRun run = dt::run_module_tests(module);

    D_TEST_REQUIRE(sink_runs == 1);
    D_TEST_REQUIRE(run.blocks.size() == 1);
    D_TEST_REQUIRE(run.blocks[0].size() == 2);

    dt::DReportBuilder rb;

    rb.set_console(false);
    dt::drive_report(rb, run);

    D_TEST_REQUIRE(sink_runs == 1);
    D_TEST_REQUIRE(rb.report().total_checks() == 3);
    D_TEST_REQUIRE(rb.report().passed_checks() == 2);
    D_TEST_REQUIRE(rb.report().failed_checks() == 1);

    return true;
}

NS_END  // testing
NS_END  // djinterp
