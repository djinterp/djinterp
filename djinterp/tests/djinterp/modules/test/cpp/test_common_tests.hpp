/*******************************************************************************
* djinterp [test]                                          test_common_tests.hpp
*
*   Declarations, shared check helper, and the authored suite spec for the
* test_common.hpp unit suite.  Two faces, selected by DTEST_SPEC_MODE:
*   - normal mode (the four section TUs): includes the header under test and
*     exposes the check helper; the TUs define the tests_* bodies.
*   - spec mode (the runner): includes the authoring surface and exposes
*     common_spec(), the DModuleSpec provider the runner hands to run_module.
* The tests_* declarations are visible in both modes.  (Same shape as
* test_options / test_callable / DTestContext.)
*
*   Sections -> one translation unit each:
*   - test_common_tests_type_id.cpp    -> I.   Test type identification
*   - test_common_tests_status.cpp     -> II.  Status classification
*   - test_common_tests_event.cpp      -> III. Event system
*   - test_common_tests_constexpr.cpp  -> IV.  Constexpr support macros
*
* NOTE
* ----
*   The entities under test live in djinterp::test; the tests themselves live,
* flat, in djinterp::testing.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_common_tests.hpp
* link(s):   TBA
* author(s): DTest contributors                              created: 2026.06.22
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef DJINTERP_TEST_COMMON_TESTS_
#define DJINTERP_TEST_COMMON_TESTS_ 1

// std
#include <cstdio>  // std::printf
// djinterp
// djinterp  - framework header first, then mode-gated.
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/modules/test/cpp/test_common.hpp"  // NS_TESTING
#endif
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // spec mode:
                                                        // DModuleSpec +
                                                        // run_module
#endif

NS_DJINTERP
NS_TESTING

// dt names the entities under test (djinterp::test); the tests live here in
// djinterp::testing.  (Spec mode also uses it for dt::DModuleSpec /
// run_module.)
namespace dt = ::djinterp::test;

#ifndef DTEST_SPEC_MODE  // check helper: normal (section-file) mode only

// test_common_check
//   function: reports the result of a single check.  When _condition is
// false, prints the stringized expression with its source location to stdout;
// always returns _condition so the caller can fold it into a running result.
inline
bool test_common_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n", _file, _line, _expression);
    }

    return _condition;
}

#endif  // !DTEST_SPEC_MODE

// =========================================================================
//  test declarations (visible in both modes; defined in the section TUs)
// =========================================================================

// I.   TEST TYPE IDENTIFICATION
bool tests_test_type_id();

bool tests_test_callable_id();

bool tests_k_no_callable();

// II.  STATUS CLASSIFICATION
bool tests_test_status();

bool tests_test_status_families();

// III. EVENT SYSTEM
bool tests_test_event_id();

bool tests_test_event();

// IV.  CONSTEXPR SUPPORT MACROS
bool tests_d_test_constexpr();

bool tests_d_test_static_constexpr();

#ifdef DTEST_SPEC_MODE

// =========================================================================
//  suite spec provider (spec mode)
//    The suite as data: one block per section, one { name, descriptor, &fn }
//  row per test.  References only the declarations above; no fixtures needed.
// =========================================================================

inline
dt::DModuleSpec common_spec()
{
    return dt::DModuleSpec{
        "test_common",
        "Foundational test types, status classification, and events - the "
        "DTest common header the rest of the framework is built on.",
        {
            dt::DBlockSpec{
                "type_id",
                "The node-identity types: the kind id, the callable id, and "
                "the no-callable sentinel.",
                {
                    { "tests_test_type_id",
                      "test_type_id is the unsigned id type that tags "
                      "a node's kind",
                      &tests_test_type_id },
                    { "tests_test_callable_id",
                      "test_callable_id is the 1-based id keying a node's "
                      "deferred callable",
                      &tests_test_callable_id },
                    { "tests_k_no_callable",
                      "k_no_callable is the sentinel id (0) meaning 'no "
                      "callable bound'",
                      &tests_k_no_callable },
                }
            },
            dt::DBlockSpec{
                "status",
                "Status classification: the terminal-state enum.",
                {
                    { "tests_test_status",
                      "DTestStatus enumerates the terminal states (passed / "
                      "failed / skipped / pending / error, then xfail / "
                      "xpass / flaky / quarantined / unresolved) with their "
                      "documented underlying values",
                      &tests_test_status },
                    { "tests_test_status_families",
                      "test_status_skips and test_status_passes sort each "
                      "status into the skips or the passes, or neither",
                      &tests_test_status_families },
                }
            },
            dt::DBlockSpec{
                "event",
                "The event system's identity and record types.",
                {
                    { "tests_test_event_id",
                      "test_event_id is the identifier type "
                      "distinguishing event tags",
                      &tests_test_event_id },
                    { "tests_test_event",
                      "test_event is the event record pairing an id "
                      "with its payload",
                      &tests_test_event },
                }
            },
            dt::DBlockSpec{
                "constexpr",
                "The constexpr-support macros that adapt to the "
                "language level.",
                {
                    { "tests_d_test_constexpr",
                      "D_TEST_CONSTEXPR expands to constexpr on standards "
                      "that allow it",
                      &tests_d_test_constexpr },
                    { "tests_d_test_static_constexpr",
                      "D_TEST_STATIC_CONSTEXPR is the static constexpr "
                      "companion macro",
                      &tests_d_test_static_constexpr },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

// D_TC_CHECK
//   macro: evaluates its argument exactly once and routes it through
// test_common_check, capturing the expression text and source location.
// Variadic so a top-level comma (e.g. std::is_same<A, B>::value) passes
// through.
#define D_TC_CHECK(...)                                                       \
    ::djinterp::testing::test_common_check(                                   \
        (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)


#endif  // DJINTERP_TEST_COMMON_TESTS_
