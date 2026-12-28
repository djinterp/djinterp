/*******************************************************************************
* djinterp [test]                                 test_defaults_limits_tests.hpp
*
*   The suite for the time limits the C++ face's runs take when a build opts
* into them: the watchdog, which ends a run whose test hangs, naming it, and
* isolation, which runs each test in a child process, killed at its limit.
* They compile only with D_CFG_TEST_TIMEOUT_WATCHDOG and D_CFG_TEST_ISOLATE,
* so the suite has a leaf of its own that sets them. Isolation runs a test in
* a fork, or in the program run again for it (c/test_child.h), as on Windows,
* where the watchdog's cases, which meet it in a fork, skip.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_defaults_limits_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TEST_DEFAULTS_LIMITS_TESTS_HPP
#define DJINTERP_TEST_DEFAULTS_LIMITS_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"


NS_DJINTERP
NS_TESTING

namespace dt = ::djinterp::test;

// the watchdog
bool tests_limits_watchdog_ends();
bool tests_limits_watchdog_quiet();
// isolation
bool tests_limits_isolate_kills();
bool tests_limits_isolate_crash();
bool tests_limits_isolate_results();
bool tests_limits_isolate_scope();

#ifdef DTEST_SPEC_MODE

// limits_spec
//   the suite's module spec.
inline dt::DModuleSpec limits_spec()
{
    return dt::DModuleSpec{
        "test_defaults_limits",
        "modules/test/cpp: the watchdog and isolation of the C++ face's runs",
        {
            dt::DBlockSpec{
                "watchdog",
                "ending a hung run",
                {
                    { "tests_limits_watchdog_ends",
                      "a test past its limit ends the run, named, with 3",
                      &tests_limits_watchdog_ends },
                    { "tests_limits_watchdog_quiet",
                      "a test within its limit passes; the watchdog is "
                      "freed", &tests_limits_watchdog_quiet },
                }
            },
            dt::DBlockSpec{
                "isolate",
                "a child process a test",
                {
                    { "tests_limits_isolate_kills",
                      "a child past its limit is killed, its test failed; "
                      "on", &tests_limits_isolate_kills },
                    { "tests_limits_isolate_crash",
                      "a child that crashes fails its test, naming the "
                      "signal", &tests_limits_isolate_crash },
                    { "tests_limits_isolate_results",
                      "a child's checks, notes, skips and stop come back, "
                      "and are told", &tests_limits_isolate_results },
                    { "tests_limits_isolate_scope",
                      "a crashed child's directory is removed; its "
                      "cleanups ran", &tests_limits_isolate_scope }
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_DEFAULTS_LIMITS_TESTS_HPP
