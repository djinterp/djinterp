/*******************************************************************************
* djinterp [test]                                     test_suite_tests_probe.cpp
*
* test_suite.h from C++, section 17: test_probe.h's probes under the C++
* face's runner, as the C face's suite has them: a test a probe it asks for
* does not hold for is unsupported, by a tag before its body runs or by
* D_TEST_REQUIRES_PROBE in it, and the run's forced answers change which
* tests run.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_probe.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstdio>  // std::snprintf
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


// suite_inner_probe_runs
//   variable: the inner tests that ran their bodies.
static unsigned suite_inner_probe_runs = 0u;

static bool
suite_inner_probe_away(
    void*       _context,
    char*       _why,
    std::size_t _size
)
{
    (void)_context;
    (void)std::snprintf(_why,
                        _size,
                        "%s",
                        "it is away");

    return false;
}

D_TEST_PROBE(tests_suite_probe_away, suite_inner_probe_away, nullptr,
             "a capability that is not here")

NS_DJINTERP
NS_TESTING

using ::djinterp::test::DBlockSpec;
using ::djinterp::test::DModuleRun;
using ::djinterp::test::DModuleSpec;
using ::djinterp::test::DTestOptionSet;
using ::djinterp::test::DTestRunControl;
using ::djinterp::test::DTestSpec;
using ::djinterp::test::DTestStatus;
using ::djinterp::test::default_test_options;
using ::djinterp::test::run_module_tests;

static bool
suite_inner_probe_body()
{
    ++suite_inner_probe_runs;
    D_TEST_EXPECT(true);

    return true;
}

static bool
suite_inner_probe_asks()
{
    D_TEST_REQUIRES_PROBE(tests_suite_probe_away);
    ++suite_inner_probe_runs;
    D_TEST_EXPECT(true);

    return true;
}

/**
 * @brief Runs the inner module under a set of options, every answer
 *        forgotten first.
 *
 * @param[in] _opts  the options.
 * @return the module's run.
 */
static DModuleRun
suite_inner_probe_run(
    const DTestOptionSet& _opts
)
{
    DTestSpec       tagged;
    DTestSpec       negated;
    DTestSpec       asks;
    DBlockSpec      block;
    DModuleSpec     module;
    DTestRunControl control;

    tagged.name   = "tagged";
    tagged.fn     = &suite_inner_probe_body;
    tagged.tags   = "requires:tests_suite_probe_away";
    negated.name  = "negated";
    negated.fn    = &suite_inner_probe_body;
    negated.tags  = "requires:!tests_suite_probe_away";
    asks.name     = "asks";
    asks.fn       = &suite_inner_probe_asks;
    block.name    = "b";
    block.tests   = { tagged, negated, asks };
    module.name   = "m";
    module.blocks = { block };
    suite_inner_probe_runs = 0u;
    d_test_probes_forget();

    return run_module_tests(module,
                            _opts,
                            control);
}

/*
tests_suite_probe_cpp_tests
  Probes under the C++ face's runner.
  Tests the following:
  - a requires: tag that does not hold makes its test unsupported, skipped,
    its reason the probe's, and its body does not run; requires:!NAME runs
  - D_TEST_REQUIRES_PROBE in a body ends it, unsupported
  - the options' assume list makes them run, and turns the negated one
    unsupported
*/
bool
tests_suite_probe_cpp_tests()
{
    DTestOptionSet opts = default_test_options();

    const DModuleRun run = suite_inner_probe_run(opts);

    D_TEST_REQUIRE(run.blocks.size() == 1u);
    D_TEST_REQUIRE(run.blocks[0].size() == 3u);
    D_TEST_EXPECT(suite_inner_probe_runs == 1u);
    D_TEST_EXPECT(run.blocks[0][0].status == DTestStatus::skipped);
    D_TEST_EXPECT(run.blocks[0][0].outcome == D_TEST_OUTCOME_UNSUPPORTED);
    D_TEST_EXPECT(run.blocks[0][0].skip_reason ==
                  "unsupported: requires tests_suite_probe_away: it is "
                  "away");
    D_TEST_EXPECT(run.blocks[0][1].status == DTestStatus::passed);
    D_TEST_EXPECT(run.blocks[0][2].status == DTestStatus::skipped);
    D_TEST_EXPECT(run.blocks[0][2].outcome == D_TEST_OUTCOME_UNSUPPORTED);

    opts.assume = "tests_suite_probe_away";

    const DModuleRun assumed = suite_inner_probe_run(opts);

    D_TEST_REQUIRE(assumed.blocks.size() == 1u);
    D_TEST_REQUIRE(assumed.blocks[0].size() == 3u);
    D_TEST_EXPECT(suite_inner_probe_runs == 2u);
    D_TEST_EXPECT(assumed.blocks[0][0].status == DTestStatus::passed);
    D_TEST_EXPECT(assumed.blocks[0][1].status == DTestStatus::skipped);
    D_TEST_EXPECT(assumed.blocks[0][1].skip_reason ==
                  "unsupported: requires !tests_suite_probe_away: --assume "
                  "names it");
    D_TEST_EXPECT(assumed.blocks[0][2].status == DTestStatus::passed);

    (void)d_test_probes_configure(nullptr,
                                  nullptr,
                                  false);

    return true;
}

NS_END  // testing
NS_END  // djinterp
