/*******************************************************************************
* djinterp [test]                                      test_suite_limits_tests.h
*
* DTest's suite for the time limits a build opts into, section 3.9 of
* test_suite.h: the watchdog, which ends a run whose test hangs, naming it,
* and isolation, which runs each test in a child process, killed at its
* limit.
*   They compile only with D_CFG_TEST_TIMEOUT_WATCHDOG and D_CFG_TEST_ISOLATE,
* so the suite has a leaf of its own that sets them, where fork exists;
* built without one, its tests skip.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_limits_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The watchdog
    2.  Isolation
    3.  Breaking into a debugger
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_SUITE_LIMITS_TESTS_H
#define DJINTERP_TESTS_C_TEST_SUITE_LIMITS_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The watchdog
//------------------------------------------------------------------------------
bool
d_tests_test_suite_limits_watchdog_ends(void);

bool
d_tests_test_suite_limits_watchdog_quiet(void);

// 1.2    Isolation
//------------------------------------------------------------------------------
bool
d_tests_test_suite_limits_isolate_kills(void);

bool
d_tests_test_suite_limits_isolate_crash(void);

bool
d_tests_test_suite_limits_isolate_results(void);

bool
d_tests_test_suite_limits_isolate_scope(void);

bool
d_tests_test_suite_limits_isolate_leaks(void);

// 1.3    Breaking into a debugger
//------------------------------------------------------------------------------
bool
d_tests_test_suite_limits_break_always(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_suite_limits_watchdog_rows
//   constant: the watchdog block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_limits_watchdog_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_limits_watchdog_ends,
                "a test past its limit ends the run, named, with 3"),
    D_TEST_CASE(d_tests_test_suite_limits_watchdog_quiet,
                "a test within its limit passes, and the watchdog is freed")
};

// dj_internal_tests_test_suite_limits_isolate_rows
//   constant: the isolation block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_limits_isolate_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_limits_isolate_kills,
                "a child past its limit is killed, its test failed; on"),
    D_TEST_CASE(d_tests_test_suite_limits_isolate_crash,
                "a child that crashes fails its test, naming the signal"),
    D_TEST_CASE(d_tests_test_suite_limits_isolate_results,
                "a child's checks, notes and skips come back, and are told"),
    D_TEST_CASE(d_tests_test_suite_limits_isolate_scope,
                "a crashed child's directory is removed; its cleanups ran"),
    D_TEST_CASE(d_tests_test_suite_limits_isolate_leaks,
                "a child judges its own leaks; the parent reports them")
};

// dj_internal_tests_test_suite_limits_break_rows
//   constant: the debugger block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_limits_break_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_limits_break_always,
                "always stops at a failing check, with or without a suite")
};

// dj_internal_tests_test_suite_limits_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_test_suite_limits_blocks[] =
{
    { "watchdog",
      "ending a hung run",
      dj_internal_tests_test_suite_limits_watchdog_rows,
      sizeof(dj_internal_tests_test_suite_limits_watchdog_rows) /
          sizeof(dj_internal_tests_test_suite_limits_watchdog_rows[0]),
      NULL, NULL, NULL, NULL },
    { "isolate",
      "a child process a test",
      dj_internal_tests_test_suite_limits_isolate_rows,
      sizeof(dj_internal_tests_test_suite_limits_isolate_rows) /
          sizeof(dj_internal_tests_test_suite_limits_isolate_rows[0]),
      NULL, NULL, NULL, NULL },
    { "break",
      "a failing check that stops the program",
      dj_internal_tests_test_suite_limits_break_rows,
      sizeof(dj_internal_tests_test_suite_limits_break_rows) /
          sizeof(dj_internal_tests_test_suite_limits_break_rows[0]),
      NULL, NULL, NULL, NULL }
};

// dj_internal_tests_test_suite_limits_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_test_suite_limits_module =
{
    "test_suite_limits",
    "modules/test/c: the watchdog, isolation and the debugger stop",
    dj_internal_tests_test_suite_limits_blocks,
    sizeof(dj_internal_tests_test_suite_limits_blocks) /
        sizeof(dj_internal_tests_test_suite_limits_blocks[0]),
    NULL,
    NULL
};

// d_tests_test_suite_limits_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_suite_limits_spec(void)
{
    return &dj_internal_tests_test_suite_limits_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_SUITE_LIMITS_TESTS_H
