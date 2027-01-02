/*******************************************************************************
* djinterp [test]                                                   test_suite.h
*
* DTest's C face: the surface a C suite is written in.
*   A suite is a tree of modules, blocks and tests, and a test is a run of
* checks. C suites build that tree in one of two ways, and both end in the
* same report:
*
*   - imperatively, by opening a module, a block and a test in turn and making
*     checks against the test open last (D_TEST_CHECK); a section is then a
*     `void d_tests_<module>_<section>(struct dj_test_suite*)`; or
*   - declaratively, as C++'s spec mode does, by listing each test as a row
*     {name, descriptor, function} in a module spec, where the function is a
*     `bool (void)` that checks with D_TEST_REQUIRE and returns true at its end.
*
*   The runner's main chooses options and nothing else: d_test_run_modules()
* takes the specs, parses the command line, runs every test and returns the
* process's exit code. The report is a line per test (or per failure), with
* the failing checks and any notes beneath it, a closing summary, and, per
* module, the `|...|` results table C++'s test_defaults.hpp prints, in the
* same columns, so tooling reads both.
*
*   This is the C ABI the filesys suite was first written against as
* `dtest_*`; the names here follow the C guide. It is plain C99 with no
* dependency on the C++ framework, so a C-only build runs its suites.
*
*   Not thread-safe. A suite is built and run by one thread, and D_TEST_REQUIRE
* reaches the suite being run, or the check sink installed, through a file-scope
* pointer, so one suite runs at a time in a process. Tests that start threads
* join them before they return.
*
* HOW TO USE
* ----------
*   A suite is four files (docs/djinterp_testing.html, section 12): a header
* that lists its tests as spec rows, the test sources, a runner and a CMake
* leaf. The runner hands the specs to d_test_run_modules:
*
*     static const struct dj_test_module_spec* const modules[] =
*         { &d_tests_x_module };
*
*     int main(int argc, char** argv)
*     {
*         return d_test_run_modules(argc, argv, "x", modules, 1u);
*     }
*
*   A test is a bool (void) function that checks with D_TEST_REQUIRE (which
* returns from the test when its check fails) or D_TEST_EXPECT (which goes
* on), and may call D_TEST_SKIP and D_TEST_NOTE; D_TEST_CASE writes its row.
* D_TEST_REQUIRE_TEXT and D_TEST_EXPECT_TEXT compare two texts (a buffer, a
* string or a file) and, when they differ, say where in a note.
*
*   In the imperative form, open a test with d_test_suite_test before making
* its checks. A check made while no test is open opens one of its own, named
* after the check, and every check after it lands in that test; the first
* time that happens in a suite, a note on the test says so.
*
* OPTIONS
* -------
*   struct dj_test_suite_options, test_suite_options.h's: how much the report
* shows, whether each module prints its results table, a filter on test paths,
* and where the report goes (a C stream, a dj_ostream, a path or nowhere); and
* the run's settings: colour, timing, stopping early, repeating, the update
* mode, time limits, listeners, hooks, paused tests, array diffs, whether a
* failing check stops in a debugger (--break), and whether a test's temporary
* directory is kept (--keep-temp).
*   A test may capture what it writes to the standard output and error
* (d_test_capture, 3.12), and check that an expression ends the process, by
* exit or by a signal, in a child process (D_TEST_EXPECT_EXIT, 4.4).
*   A run's tests can be listed without running them, picked by a filter of
* patterns over their paths, and run in a shuffled order whose seed the run
* names (3.15). A run can keep each test's last result and time in a state
* file, then rerun only the tests that failed or run them first (3.16). And
* the developer loop (3.17): a mark as each test ends, the slowest tests, a
* focus tag that leaves the rest out unless the run forbids it, and a watch
* that runs the tests again after a change.
* d_test_run_modules reads each from its command-line flag, and a report
* builder's three more (output/test_report_runner.h); --help lists them.
*   A run tells its listeners what happens in it, as the event alphabet's
* kinds (test_event.h); runs the hooks a spec gives its modules and blocks;
* can be paused and resumed; holds each test to a time limit; and compares
* arrays element by element. Its JUnit report is one listener.
*
* CONFIGURATION
* -------------
*   The D_CFG_TEST_* knobs of modules/test/config/c/cfg_test_suite.h: each
* option's default, whether the watchdog and isolation are built, and the test
* djin (3.8).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_suite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Report detail
         1.  D_TEST_SUITE_SHOW_FAILURES
         2.  D_TEST_SUITE_SHOW_TESTS
         3.  D_TEST_SUITE_SHOW_CHECKS
    2.  Exit codes
         1.  D_TEST_SUITE_EXIT_PASSED
         2.  D_TEST_SUITE_EXIT_FAILED
         3.  D_TEST_SUITE_EXIT_ERROR
         4.  D_TEST_SUITE_EXIT_TIMEOUT
    3.  Where the report goes
         1.  D_TEST_SUITE_OUTPUT_NONE
    4.  Colour
         1.  D_TEST_SUITE_COLOR_AUTO
         2.  D_TEST_SUITE_COLOR_ALWAYS
         3.  D_TEST_SUITE_COLOR_NEVER
         4.  D_TEST_SUITE_SGR_PASS
         5.  D_TEST_SUITE_SGR_FAIL
         6.  D_TEST_SUITE_SGR_SKIP
         7.  D_TEST_SUITE_SGR_RESET
    5.  Time units
         1.  D_TEST_SUITE_TIME_NS
         2.  D_TEST_SUITE_TIME_US
         3.  D_TEST_SUITE_TIME_MS
         4.  D_TEST_SUITE_TIME_S
         5.  D_TEST_SUITE_TIME_AUTO
    6.  Repeating
         1.  D_TEST_SUITE_REPEAT_ALL
         2.  D_TEST_SUITE_REPEAT_UNTIL_FAILURE
    7.  Time limits
         1.  D_TEST_SUITE_TIMEOUT_AFTER
         2.  D_TEST_SUITE_TIMEOUT_WATCHDOG
         3.  D_TEST_SUITE_TIMEOUT_ISOLATE
         4.  D_TEST_SUITE_HAS_WATCHDOG
         5.  D_TEST_SUITE_HAS_ISOLATE
         6.  D_TEST_SUITE_HAS_JOBS
         7.  D_TEST_SUITE_HAS_JOB_THREADS
    8.  Hooks
         1.  D_TEST_SUITE_HOOK_SKIP
         2.  D_TEST_SUITE_HOOK_FAIL
         3.  D_TEST_SUITE_HOOK_STOP
    9.  Pausing
         1.  D_TEST_SUITE_PAUSED_REPORT
         2.  D_TEST_SUITE_PAUSED_OMIT
    10. Listeners
         1.  D_TEST_SUITE_NODE_MODULE
         2.  D_TEST_SUITE_NODE_BLOCK
         3.  D_TEST_SUITE_NODE_TEST
    11. Documents
         1.  D_TEST_SUITE_SPLIT_WHOLE_RUN
         2.  D_TEST_SUITE_SPLIT_PER_MODULE
    12. Breaking into a debugger
         1.  D_TEST_SUITE_BREAK_NEVER
         2.  D_TEST_SUITE_BREAK_ATTACHED
         3.  D_TEST_SUITE_BREAK_ALWAYS
    13. Temporary directories
         1.  D_TEST_SUITE_KEEP_TEMP_NEVER
         2.  D_TEST_SUITE_KEEP_TEMP_FAILED
         3.  D_TEST_SUITE_KEEP_TEMP_ALWAYS
    14. Output and endings
         1.  D_TEST_STDOUT
         2.  D_TEST_STDERR
         3.  D_TEST_ENDS_EXIT
         4.  D_TEST_ENDS_SIGNAL
         5.  D_TEST_ENDS_ANY
    15. Leak checkers
         1.  D_TEST_LEAK_NONE
         2.  D_TEST_LEAK_VALGRIND
         3.  D_TEST_LEAK_LSAN
         4.  D_TEST_LEAK_CRT
    16. Streams
         1.  D_TEST_STREAM_TAP
         2.  D_TEST_STREAM_JSON
    17. Run memory
         1.  D_TEST_STATE_NONE
         2.  D_TEST_STATE_PASSED
         3.  D_TEST_STATE_FAILED
         4.  D_TEST_STATE_SKIPPED
         5.  D_TEST_STATE_FLAKY
    18. The developer loop
         1.  D_TEST_SUITE_PROGRESS_NONE
         2.  D_TEST_SUITE_PROGRESS_DOTS
         3.  D_TEST_SUITE_FOCUS_TAG
         4.  D_TEST_SUITE_HAS_WATCH
    19. Shards and lists
         1.  D_TEST_SUITE_SHARD_BY_HASH
         2.  D_TEST_SUITE_SHARD_BY_ORDER
         3.  D_TEST_SUITE_SHARD_BY_TIME
         4.  D_TEST_SUITE_SHARD_MOST
         5.  D_TEST_SUITE_LIST_TEXT
         6.  D_TEST_SUITE_LIST_JSON
         7.  D_TEST_SUITE_LIST_JSON_HEAD
         8.  D_TEST_SUITE_LIST_JSON_TAIL
2.  TYPES
    -----
    1.  The suite and its summary
         1.  dj_test_suite
         2.  dj_test_summary
    2.  Options (test_suite_options.h)
    3.  Specs
         1.  fn_test_case
         2.  dj_test_case_spec
         3.  dj_test_block_spec
         4.  dj_test_module_spec
         5.  fn_test_hook
         6.  dj_test_hooks
    4.  Text
         1.  dj_test_text
    5.  Sinks
         1.  dj_test_check_sink
    6.  Listeners
         1.  dj_test_suite_event_node
         2.  dj_test_suite_event_check
         3.  dj_test_suite_event_session
         4.  dj_test_junit
         5.  dj_test_watchdog
         6.  dj_test_stream
         7.  dj_test_state
    7.  The developer loop
         1.  dj_test_progress
         2.  dj_test_watch
    8.  Shards
         1.  dj_test_shard
3.  FUNCTIONS
    ---------
    1.  Lifetime and options
    2.  Building a suite
    3.  Running a suite
    4.  Support for the check macros
    5.  Check helpers
    6.  Comparing text
    7.  Shared with the C++ face
    8.  The test djin (D_CFG_TEST_MACHINE)
    9.  Listeners, hooks and pausing
    10. Comparing arrays
    11. Breaking into a debugger
    12. Capturing output
    13. Endings
    14. Leaks
    15. Selection and order
    16. Memory between runs
    17. The developer loop
    18. Shards and lists
4.  CHECK MACROS
    ------------
    1.  Imperative checks
         1.  D_TEST_CHECK
         2.  D_TEST_CHECK_MSG
         3.  D_TEST_CHECK_TEXT
         4.  D_TEST_CHECK_ARRAY_EQ
         5.  D_TEST_CHECK_ARRAY_EQ_CMP
    2.  Spec checks
         1.  D_TEST_REQUIRE
         2.  D_TEST_SKIP
         3.  D_TEST_NOTE
         4.  D_TEST_EXPECT
         5.  D_TEST_REQUIRE_TEXT
         6.  D_TEST_EXPECT_TEXT
         7.  D_TEST_REQUIRE_ARRAY_EQ
         8.  D_TEST_REQUIRE_ARRAY_EQ_CMP
         9.  D_TEST_EXPECT_ARRAY_EQ
         10. D_TEST_EXPECT_ARRAY_EQ_CMP
    3.  Spec rows
         1.  D_TEST_CASE
         2.  D_TEST_CASE_TIMEOUT
    4.  Endings
         1.  D_TEST_EXPECT_EXIT
         2.  D_TEST_REQUIRE_EXIT
         3.  D_TEST_CHECK_EXIT
         4.  D_TEST_EXPECT_SIGNAL
         5.  D_TEST_REQUIRE_SIGNAL
         6.  D_TEST_CHECK_SIGNAL
*/

#ifndef DJINTERP_C_TEST_SUITE_H
#define DJINTERP_C_TEST_SUITE_H 1

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../../c/djinterp.h"                   // framework root
#include "../../../env/c/env_vendor_attributes.h"  // D_FORMAT_PRINTF
#include "../../../env/env.h"                       // D_ENV_OS_*, D_ENV_PP_*
#include "../config/c/cfg_test_suite.h"            // the knobs
#include "./test_child.h"                          // D_TEST_CHILD_EXEC
#include "./test_clock.h"                          // d_test_clock_begin
#include "./test_compare.h"                        // D_TEST_REQUIRE_EQ,
                                                   // dj_test_check_values
#include "./test_contract.h"                       // D_TEST_CONTRACT_RUN
#include "./test_each.h"                           // D_TEST_CASE_EACH
#include "./test_event.h"                          // dj_test_listener_fn,
                                                   // D_TEST_EVENT_*
#include "./test_fake.h"                           // D_TEST_FAKE_VOID
#include "./test_fault.h"                          // d_test_fault_every
#include "./test_fixture.h"                        // D_TEST_FIXTURE
#include "./test_jobs.h"                           // D_TEST_JOBS_POOL
#include "./test_kit.h"                            // D_TEST_PLAN
#include "./test_marks.h"                          // D_TEST_XFAIL
#include "./test_match.h"                          // D_TEST_EXPECT_NEAR_DBL
#include "./test_mock.h"                           // D_TEST_MOCK_EXPECT
#include "./test_probe.h"                          // D_TEST_PROBE
#include "./test_register.h"                       // D_TEST, D_TEST_MAIN
#include "./test_scope.h"                          // d_test_temp_dir
#include "./test_snapshot.h"                       // D_TEST_REQUIRE_SNAPSHOT
#include "./test_static.h"                         // D_TEST_STATIC_REQUIRE
#include "./test_suite_options.h"                  // dj_test_suite_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, RE_STD_HAS_INT64
#if D_INTERNAL_TEST_SUITE_MACHINE
    #include "../../../c/option/option_env.h"           // dj_option_env
    #include "../../../c/option/option_env_registry.h"  // the registry
#endif  // D_INTERNAL_TEST_SUITE_MACHINE
#if defined(__cplusplus)
    #include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#endif  // __cplusplus


D_EXTERN_C_BEGIN

// dj_ostream
//   struct: c/util/ostream's stream, which a report may be written to; only
// its address is held here, so its header is the caller's to include.
struct dj_ostream;


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Report detail
//------------------------------------------------------------------------------
// 1.1.1
// D_TEST_SUITE_SHOW_FAILURES
//   constant: the report lists failing and skipped tests only, then the
// summary.
#define D_TEST_SUITE_SHOW_FAILURES 0

// 1.1.2
// D_TEST_SUITE_SHOW_TESTS
//   constant: the report lists every test, with each failing check beneath its
// test. The default.
#define D_TEST_SUITE_SHOW_TESTS    1

// 1.1.3
// D_TEST_SUITE_SHOW_CHECKS
//   constant: the report lists every test and every check, passing or not.
#define D_TEST_SUITE_SHOW_CHECKS   2

// 1.2    Exit codes
//------------------------------------------------------------------------------
// 1.2.1
// D_TEST_SUITE_EXIT_PASSED
//   constant: every test passed or was skipped.
#define D_TEST_SUITE_EXIT_PASSED   0

// 1.2.2
// D_TEST_SUITE_EXIT_FAILED
//   constant: a test failed, or made no check and was not skipped.
#define D_TEST_SUITE_EXIT_FAILED   1

// 1.2.3
// D_TEST_SUITE_EXIT_ERROR
//   constant: the suite could not record a node or a check (out of memory),
// or the command line was refused, so the run proves nothing.
#define D_TEST_SUITE_EXIT_ERROR    2

// 1.2.4
// D_TEST_SUITE_EXIT_TIMEOUT
//   constant: the exit code of a run the watchdog ended: a test ran past its
// time limit and was named, and the run could not go on.
#define D_TEST_SUITE_EXIT_TIMEOUT  3

// 1.3    Where the report goes
//------------------------------------------------------------------------------
// 1.3.1
// D_TEST_SUITE_OUTPUT_NONE
//   constant: the output that takes no report at all, as --output=none sets
// it. An options' output equal to it, by its text, writes nothing; any other
// output is a path.
#define D_TEST_SUITE_OUTPUT_NONE   "none"

// 1.4    Colour
//------------------------------------------------------------------------------
// 1.4.1
// D_TEST_SUITE_COLOR_AUTO
//   constant: colour when the report goes to a terminal that shows it,
// NO_COLOR is unset, and TERM is not "dumb". The default. A dj_ostream says
// whether it is such a terminal; a C stream is asked through c/filesys, and
// on Windows counts as one only through a console ostream whose escapes are
// on (d_ostream_console_enable_vt).
#define D_TEST_SUITE_COLOR_AUTO    0

// 1.4.2
// D_TEST_SUITE_COLOR_ALWAYS
//   constant: colour, wherever the report goes.
#define D_TEST_SUITE_COLOR_ALWAYS  1

// 1.4.3
// D_TEST_SUITE_COLOR_NEVER
//   constant: no colour.
#define D_TEST_SUITE_COLOR_NEVER   2

// 1.4.4
// D_TEST_SUITE_SGR_PASS
//   constant: the escape a report in colour wraps a pass in: green.
#define D_TEST_SUITE_SGR_PASS      "\033[32m"

// 1.4.5
// D_TEST_SUITE_SGR_FAIL
//   constant: the escape a report in colour wraps a failure or an error in:
// red.
#define D_TEST_SUITE_SGR_FAIL      "\033[31m"

// 1.4.6
// D_TEST_SUITE_SGR_SKIP
//   constant: the escape a report in colour wraps a skip or a test not run
// in: yellow.
#define D_TEST_SUITE_SGR_SKIP      "\033[33m"

// 1.4.7
// D_TEST_SUITE_SGR_RESET
//   constant: the escape that ends a coloured verdict.
#define D_TEST_SUITE_SGR_RESET     "\033[0m"

// 1.5    Time units
//------------------------------------------------------------------------------
// the C++ face's DTestTimeUnit, value for value.
// 1.5.1
// D_TEST_SUITE_TIME_NS
//   constant: nanoseconds.
#define D_TEST_SUITE_TIME_NS       0

// 1.5.2
// D_TEST_SUITE_TIME_US
//   constant: microseconds.
#define D_TEST_SUITE_TIME_US       1

// 1.5.3
// D_TEST_SUITE_TIME_MS
//   constant: milliseconds.
#define D_TEST_SUITE_TIME_MS       2

// 1.5.4
// D_TEST_SUITE_TIME_S
//   constant: seconds.
#define D_TEST_SUITE_TIME_S        3

// 1.5.5
// D_TEST_SUITE_TIME_AUTO
//   constant: each time in the largest unit it is at least one of. The
// default.
#define D_TEST_SUITE_TIME_AUTO     4

// 1.6    Repeating
//------------------------------------------------------------------------------
// 1.6.1
// D_TEST_SUITE_REPEAT_ALL
//   constant: a repeated run runs all its times. The default.
#define D_TEST_SUITE_REPEAT_ALL            0

// 1.6.2
// D_TEST_SUITE_REPEAT_UNTIL_FAILURE
//   constant: a repeated run stops after the first run with a failure, for
// hunting a flaky test.
#define D_TEST_SUITE_REPEAT_UNTIL_FAILURE  1

// 1.7    Time limits
//------------------------------------------------------------------------------
// 1.7.1
// D_TEST_SUITE_TIMEOUT_AFTER
//   constant: a test that returns past its limit fails. Needs no thread, and
// catches a slow test, not a hung one. The default.
#define D_TEST_SUITE_TIMEOUT_AFTER     0

// 1.7.2
// D_TEST_SUITE_TIMEOUT_WATCHDOG
//   constant: a thread watches the running test; at its limit it names the
// test on stderr and ends the run with D_TEST_SUITE_EXIT_TIMEOUT. Built with
// D_CFG_TEST_TIMEOUT_WATCHDOG.
#define D_TEST_SUITE_TIMEOUT_WATCHDOG  1

// 1.7.3
// D_TEST_SUITE_TIMEOUT_ISOLATE
//   constant: each spec test runs in a child process; at its limit the child
// is killed and the test fails as timed out, and a test that crashes fails,
// while the run goes on. Built with D_CFG_TEST_ISOLATE; the child is a fork,
// or the program run again for the test (test_child.h), as on Windows.
#define D_TEST_SUITE_TIMEOUT_ISOLATE   2

// 1.7.4
// D_TEST_SUITE_HAS_WATCHDOG
//   constant: 1 when the watchdog is built.
#define D_TEST_SUITE_HAS_WATCHDOG  (D_INTERNAL_TEST_SUITE_WATCHDOG != 0)

// 1.7.5
// D_TEST_SUITE_HAS_ISOLATE
//   constant: 1 when isolation is built, as asked (D_CFG_TEST_ISOLATE): each
// test in a child process of its own, a fork or the program run again for it
// (test_child.h), Windows' only way.
#if (D_INTERNAL_TEST_SUITE_ISOLATE != 0)
    #define D_TEST_SUITE_HAS_ISOLATE  1
#else
    #define D_TEST_SUITE_HAS_ISOLATE  0
#endif

// 1.7.6
// D_INTERNAL_TEST_SUITE_SEES_POSIX
//   constant: 1 when the system's headers show their POSIX calls: a level is
// named (_POSIX_C_SOURCE, _XOPEN_SOURCE and their kin, which glibc's
// <features.h> names itself outside a strict ISO level), or the system
// shows them by default, as Apple's, the BSDs' and Android's do.
#if ( defined(_POSIX_C_SOURCE) || defined(_XOPEN_SOURCE)  ||                  \
      defined(_POSIX_SOURCE)   || defined(_GNU_SOURCE)    ||                  \
      defined(_DEFAULT_SOURCE) || defined(_BSD_SOURCE)    ||                  \
      defined(__APPLE__)       || defined(__FreeBSD__)    ||                  \
      defined(__NetBSD__)      || defined(__OpenBSD__)    ||                  \
      defined(__DragonFly__)   || defined(__ANDROID__) )
    #define D_INTERNAL_TEST_SUITE_SEES_POSIX  1
#else
    #define D_INTERNAL_TEST_SUITE_SEES_POSIX  0
#endif

// D_TEST_SUITE_HAS_JOBS
//   constant: 1 when worker processes are built for a run's jobs
// (test_jobs.h): asked for (D_CFG_TEST_JOBS_PROCESSES, the default), on a
// system that forks (the Unix, Apple and BSD systems, and Android), whose
// headers show their POSIX calls, or on Windows, where a worker is the
// program run again (test_child.h). A strict ISO build on Linux names its
// level, as djinterp's own build does (_XOPEN_SOURCE=700). Elsewhere, and on
// WebAssembly, a run takes one job and says why.
#if ( (D_INTERNAL_TEST_SUITE_JOBS_PROCESSES != 0)           &&                \
      ( ( (D_ENV_IS_OS_POSIX_LIKE_OR_ANDROID(D_ENV_OS_ID)) &&                \
          (D_INTERNAL_TEST_SUITE_SEES_POSIX) )              ||                \
        defined(_WIN32) ) )
    #define D_TEST_SUITE_HAS_JOBS  1
#else
    #define D_TEST_SUITE_HAS_JOBS  0
#endif

// 1.7.7
// D_TEST_SUITE_HAS_JOB_THREADS
//   constant: 1 when worker threads are built for a run's jobs (test_jobs.h):
// asked for (D_CFG_TEST_JOBS_THREADS), where the compiler keeps a variable
// each thread's own (D_THREAD_LOCAL), which keeps DTest's own state apart in
// each. A build that sets the knob links c/sync's threads. Elsewhere a run
// that asks for threads takes one job and says why.
#if ( (D_INTERNAL_TEST_SUITE_JOBS_THREADS != 0) &&                            \
      (D_THREAD_LOCAL_AVAILABLE) )
    #define D_TEST_SUITE_HAS_JOB_THREADS  1
#else
    #define D_TEST_SUITE_HAS_JOB_THREADS  0
#endif

// 1.8    Hooks
//------------------------------------------------------------------------------
// 1.8.1
// D_TEST_SUITE_HOOK_SKIP
//   constant: the tests a failed setup guards are skipped, naming the hook.
// The default.
#define D_TEST_SUITE_HOOK_SKIP  0

// 1.8.2
// D_TEST_SUITE_HOOK_FAIL
//   constant: the tests a failed setup guards fail.
#define D_TEST_SUITE_HOOK_FAIL  1

// 1.8.3
// D_TEST_SUITE_HOOK_STOP
//   constant: a failed setup ends the run.
#define D_TEST_SUITE_HOOK_STOP  2

// 1.9    Pausing
//------------------------------------------------------------------------------
// 1.9.1
// D_TEST_SUITE_PAUSED_REPORT
//   constant: the tests a paused run reaches are reported skipped, "paused".
// The default.
#define D_TEST_SUITE_PAUSED_REPORT  0

// 1.9.2
// D_TEST_SUITE_PAUSED_OMIT
//   constant: the tests a paused run reaches are left out.
#define D_TEST_SUITE_PAUSED_OMIT    1

// 1.10   Listeners
//------------------------------------------------------------------------------
// 1.10.1
// D_TEST_SUITE_NODE_MODULE
//   constant: a listener's node is a module (dj_test_suite_event_node's
// kind).
#define D_TEST_SUITE_NODE_MODULE  0

// 1.10.2
// D_TEST_SUITE_NODE_BLOCK
//   constant: a listener's node is a block.
#define D_TEST_SUITE_NODE_BLOCK   1

// 1.10.3
// D_TEST_SUITE_NODE_TEST
//   constant: a listener's node is a test.
#define D_TEST_SUITE_NODE_TEST    2

// 1.11   Documents
//------------------------------------------------------------------------------
// 1.11.1
// D_TEST_SUITE_SPLIT_WHOLE_RUN
//   constant: a report builder writes one document for the whole run. The
// default.
#define D_TEST_SUITE_SPLIT_WHOLE_RUN   0

// 1.11.2
// D_TEST_SUITE_SPLIT_PER_MODULE
//   constant: a report builder writes one document for each module, each
// with the run's cover.
#define D_TEST_SUITE_SPLIT_PER_MODULE  1

// 1.12   Breaking into a debugger
//------------------------------------------------------------------------------
// 1.12.1
// D_TEST_SUITE_BREAK_NEVER
//   constant: a failing check never stops the program. The default.
#define D_TEST_SUITE_BREAK_NEVER     0

// 1.12.2
// D_TEST_SUITE_BREAK_ATTACHED
//   constant: a failing check stops the program in the debugger attached to
// it, where d_test_suite_debugger_attached can tell; with none, it goes on.
#define D_TEST_SUITE_BREAK_ATTACHED  1

// 1.12.3
// D_TEST_SUITE_BREAK_ALWAYS
//   constant: a failing check stops the program even with no debugger, which
// then ends it as a breakpoint trap ends a program (SIGTRAP on POSIX).
#define D_TEST_SUITE_BREAK_ALWAYS    2

// 1.13   Temporary directories
//------------------------------------------------------------------------------
// 1.13.1
// D_TEST_SUITE_KEEP_TEMP_NEVER
//   constant: a test's temporary directory is removed as the test ends. The
// default.
#define D_TEST_SUITE_KEEP_TEMP_NEVER   0

// 1.13.2
// D_TEST_SUITE_KEEP_TEMP_FAILED
//   constant: a failed test's temporary directory is kept, and named in a
// note on the test; a passing test's is removed.
#define D_TEST_SUITE_KEEP_TEMP_FAILED  1

// 1.13.3
// D_TEST_SUITE_KEEP_TEMP_ALWAYS
//   constant: every test's temporary directory is kept, and named.
#define D_TEST_SUITE_KEEP_TEMP_ALWAYS  2

// 1.14   Output and endings
//------------------------------------------------------------------------------
// 1.14.1
// D_TEST_STDOUT
//   constant: the standard output, for d_test_capture and the outputs an
// ending check keeps; a bit, so it combines with D_TEST_STDERR.
#define D_TEST_STDOUT       1

// 1.14.2
// D_TEST_STDERR
//   constant: the standard error.
#define D_TEST_STDERR       2

// 1.14.3
// D_TEST_ENDS_EXIT
//   constant: an ending check asks that its expression end the process by
// exit, with a code.
#define D_TEST_ENDS_EXIT    1

// 1.14.4
// D_TEST_ENDS_SIGNAL
//   constant: an ending check asks that its expression end the process by a
// signal: a crash, an abort, a kill.
#define D_TEST_ENDS_SIGNAL  2

// 1.14.5
// D_TEST_ENDS_ANY
//   constant: an ending check's code or signal: any, so long as the process
// ends that way.
#define D_TEST_ENDS_ANY     (-1)

// 1.15   Leak checkers
//------------------------------------------------------------------------------
// 1.15.1
// D_TEST_LEAK_NONE
//   constant: the run has no leak checker, so no test is checked for leaks.
#define D_TEST_LEAK_NONE      0

// 1.15.2
// D_TEST_LEAK_VALGRIND
//   constant: the run is under valgrind's memcheck, which counts the bytes
// each test leaked.
#define D_TEST_LEAK_VALGRIND  1

// 1.15.3
// D_TEST_LEAK_LSAN
//   constant: the run has LeakSanitizer (-fsanitize=address or leak), which
// says whether any memory is leaked now, not how much.
#define D_TEST_LEAK_LSAN      2

// 1.15.4
// D_TEST_LEAK_CRT
//   constant: the run has the C runtime's debug heap (MSVC's debug runtimes,
// /MDd and /MTd), which counts the bytes each test's code holds past what it
// held as the test started, DTest's own blocks passed by; a block kept for
// later, as a cache keeps one, counts as leaked.
#define D_TEST_LEAK_CRT       3

// 1.16   Streams
//------------------------------------------------------------------------------
// 1.16.1
// D_TEST_STREAM_TAP
//   constant: a stream of the run's tests as TAP, version 14: a line a test
// as it ends, its failed checks as YAML beneath it, the plan last.
#define D_TEST_STREAM_TAP   0

// 1.16.2
// D_TEST_STREAM_JSON
//   constant: a stream of the run's events as JSON, an object a line, as each
// happens.
#define D_TEST_STREAM_JSON  1

// 1.17   Run memory
//------------------------------------------------------------------------------
// 1.17.1
// D_TEST_STATE_NONE
//   constant: a state file has no line for the test.
#define D_TEST_STATE_NONE     0

// 1.17.2
// D_TEST_STATE_PASSED
//   constant: the test passed when it last ran.
#define D_TEST_STATE_PASSED   1

// 1.17.3
// D_TEST_STATE_FAILED
//   constant: the test failed when it last ran: a failed check, or none at
// all.
#define D_TEST_STATE_FAILED   2

// 1.17.4
// D_TEST_STATE_SKIPPED
//   constant: the test was skipped when it last ran.
#define D_TEST_STATE_SKIPPED  3

// 1.17.5
// D_TEST_STATE_FLAKY
//   constant: the test failed when it last ran, then passed when tried
// again (D_TEST_OUTCOME_FLAKY).
#define D_TEST_STATE_FLAKY    4

// 1.18   The developer loop
//------------------------------------------------------------------------------
// 1.18.1
// D_TEST_SUITE_PROGRESS_NONE
//   constant: a run shows nothing until its report.
#define D_TEST_SUITE_PROGRESS_NONE  0

// 1.18.2
// D_TEST_SUITE_PROGRESS_DOTS
//   constant: a run shows a mark as each test ends, its report after: '.' a
// pass, 'F' a failure, 's' a skip, 'x' an expected failure, 'X' an
// unexpected pass, 'f' a flaky pass, 'q' a failure in quarantine, 'u' an
// unresolved test (3.17).
#define D_TEST_SUITE_PROGRESS_DOTS  1

// 1.18.3
// D_TEST_SUITE_FOCUS_TAG
//   constant: the tag that focuses a spec run on the tests that carry it: a
// test's own, or its block's or module's, which its tests inherit (3.17).
#define D_TEST_SUITE_FOCUS_TAG  "focus"

// 1.18.4
// D_TEST_SUITE_HAS_WATCH
//   constant: 1 when a watch can run the program again in its place
// (--watch): on a system that does so (the Unix, Apple and BSD systems, and
// Android), whose headers show their POSIX calls. Elsewhere, and on Windows
// and WebAssembly, a watch says why, and the run goes on once; the watcher
// script, scripts/dtest/dtest_watch.py, watches from outside the program.
#if ( (D_ENV_IS_OS_POSIX_LIKE_OR_ANDROID(D_ENV_OS_ID)) &&                     \
      (D_INTERNAL_TEST_SUITE_SEES_POSIX) )
    #define D_TEST_SUITE_HAS_WATCH  1
#else
    #define D_TEST_SUITE_HAS_WATCH  0
#endif

// 1.19   Shards and lists
//------------------------------------------------------------------------------
// 1.19.1
// D_TEST_SUITE_SHARD_BY_HASH
//   constant: a shard takes the tests whose paths hash to it, so a test keeps
// its shard as others come and go; the shards' counts are even on average.
// The default (3.18).
#define D_TEST_SUITE_SHARD_BY_HASH   0

// 1.19.2
// D_TEST_SUITE_SHARD_BY_ORDER
//   constant: the tests a run picks are dealt to the shards in turn, in the
// order they are written, so the shards' counts differ by one at most.
#define D_TEST_SUITE_SHARD_BY_ORDER  1

// 1.19.3
// D_TEST_SUITE_SHARD_BY_TIME
//   constant: the tests a run picks are shared out by the times the state
// file holds, the longest first, each to the shard with the least time so
// far, so the shards end together; with no times, by hash.
#define D_TEST_SUITE_SHARD_BY_TIME   2

// 1.19.4
// D_TEST_SUITE_SHARD_MOST
//   constant: the most shards a run is split into.
#define D_TEST_SUITE_SHARD_MOST      100000u

// 1.19.5
// D_TEST_SUITE_LIST_TEXT
//   constant: a list names each test's path, a line each. The default.
#define D_TEST_SUITE_LIST_TEXT       0

// 1.19.6
// D_TEST_SUITE_LIST_JSON
//   constant: a list is one JSON document, a test a line, with its place
// (3.18).
#define D_TEST_SUITE_LIST_JSON       1

// 1.19.7
// D_TEST_SUITE_LIST_JSON_HEAD
//   constant: a JSON list's first line, before its tests.
#define D_TEST_SUITE_LIST_JSON_HEAD                                            \
    "{\"format\": \"djinterp-test-list\", \"version\": 1, \"tests\": ["

// 1.19.8
// D_TEST_SUITE_LIST_JSON_TAIL
//   constant: a JSON list's last line, after its tests.
#define D_TEST_SUITE_LIST_JSON_TAIL  "]}"


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    The suite and its summary
//------------------------------------------------------------------------------
// 2.1.1
// dj_test_suite
//   struct: an opaque suite: the tree a run has built so far, its checks and
// failures, and how it reports them. Made by d_test_suite_new and released by
// d_test_suite_free.
struct dj_test_suite;

// 2.1.2
// dj_test_summary
//   struct: the counts a run ends with.
struct dj_test_summary
{
    size_t modules;         // modules opened
    size_t tests;           // tests opened
    size_t tests_failed;    // tests with a failing check, or with none at all
    size_t tests_skipped;   // tests skipped
    size_t checks;          // checks made
    size_t checks_failed;   // checks that failed
    size_t tests_not_run;   // tests reached after the run stopped
    size_t checks_updated;  // failed checks that rewrote their expected text
    double elapsed_ns;      // the tests' time when the run is timed, else 0
    size_t tests_xfail;     // of the skipped, failures that were expected
    size_t tests_xpass;     // tests expected to fail that passed
    size_t tests_unsup;     // of the skipped, tests that did not apply
    size_t tests_flaky;     // tests that failed, then passed when retried
    size_t tests_quarantined;  // of the skipped, failures in quarantine
    size_t tests_unresolved;   // tests a fixture could not be up for
    size_t tests_unfocused;    // tests the filter picked that focus left out
    size_t tests_focus_forbidden;  // tests tagged focus in a run forbidding it
    size_t tests_other_shards;  // tests the filter picked for other shards
};

// 2.2    Options
//------------------------------------------------------------------------------
// dj_test_suite_options, what a run reports and where and how it runs, is
// test_suite_options.h's, included above, with the calls that fill it in.

// 2.3    Specs
//------------------------------------------------------------------------------
// 2.3.1
// fn_test_case
//   function pointer: a spec test. It checks with D_TEST_REQUIRE and returns
// true at its end; returning false fails the test too.
typedef bool (*fn_test_case)(void);

// 2.3.2
// dj_test_case_spec
//   struct: one test of a spec, a row of C++'s DTestSpec: its name (the
// function's), a one-clause descriptor of what it verifies, the function,
// and its own time limit, a trailing member that a row leaves 0, the run's.
// A block and a module take trailing hooks the same way.
//   A row that leaves trailing members out still compiles and means what it
// did: each member left out is 0 or NULL. But under -Wextra, GCC and Clang
// warn on such a row (-Wmissing-field-initializers), in C and in C++, once
// for each member it leaves out. So a table in a build that turns -Wextra
// on gives every member: D_TEST_CASE and D_TEST_CASE_TIMEOUT write a test's
// row in full where its name is its function's; a row written by hand gives
// 0u for the time limit, and a block's or module's row NULL for each hook.
//   Each takes tags last (test_marks.h): D_TEST_CASE gives NULL, and
// D_TEST_CASE_TAGS the words given; a row written by hand gives NULL, or
// its tags.
//   A test row then takes the table it runs for (test_each.h):
// D_TEST_CASE gives NULL, a test run once, and D_TEST_CASE_EACH the
// source's address; a row written by hand gives NULL, or the source's.
//   Last, a row takes its place, the file and line it is written at, which
// a JSON list names for a tool to show it by (3.18): every row macro gives
// __FILE__ and __LINE__, and a registered test (test_register.h) its
// function's; a row written by hand gives __FILE__ and __LINE__ too, or
// NULL and 0 for none.
struct dj_test_case_spec
{
    const char*                name;
    const char*                descriptor;
    fn_test_case               fn;
    unsigned long              timeout_ms;  // its own time limit; 0 the run's
    const char*                tags;        // its tags (test_marks.h)
    const struct dj_test_each* each;        // its cases (test_each.h)
    const char*                file;        // the file it is written in
    unsigned long              line;        // its line there; 0 not known
};

// 2.3.3
// dj_test_block_spec
//   struct: a block of a spec: one section translation unit's tests.
struct dj_test_block_spec
{
    const char*                     name;
    const char*                     descriptor;
    const struct dj_test_case_spec* tests;
    size_t                          count;
    bool (*setup)(void);        // before the block's tests; may be NULL
    bool (*teardown)(void);     // after them; may be NULL
    bool (*before_each)(void);  // before each test; may be NULL
    bool (*after_each)(void);   // after each test; may be NULL
    const char* tags;           // its tests' tags (test_marks.h); may be NULL
};

// 2.3.4
// dj_test_module_spec
//   struct: a module of a spec: one header's suite. A suite header's
// provider, d_tests_<module>_spec(), returns a pointer to a static one.
struct dj_test_module_spec
{
    const char*                      name;
    const char*                      descriptor;
    const struct dj_test_block_spec* blocks;
    size_t                           count;
    bool (*setup)(void);     // before the module's blocks; may be NULL
    bool (*teardown)(void);  // after them; may be NULL
    const char* tags;        // its tests' tags (test_marks.h); may be NULL
};

// 2.3.5
// fn_test_hook
//   function pointer: a setup, teardown, before_each or after_each hook. It
// returns false when it failed: a failed setup or before_each acts on the
// tests it guards as the options' hook_failure says, and a failed teardown
// or after_each fails the test it closes (a block's or module's last).
typedef bool (*fn_test_hook)(void);

// 2.3.6
// dj_test_hooks
//   struct: the hooks d_test_suite_hooks gives an imperative suite's next
// block, as a block spec's own; any may be NULL.
struct dj_test_hooks
{
    fn_test_hook setup;
    fn_test_hook teardown;
    fn_test_hook before_each;
    fn_test_hook after_each;
};

// 2.4    Text
//------------------------------------------------------------------------------
// 2.4.1
// dj_test_text
//   struct: one side of a text comparison: bytes in memory, or a file read
// whole when it is compared. Made by d_test_text_buffer, d_test_text_cstr and
// d_test_text_file; nothing in it is owned. With text and path both NULL it is
// no text at all, and a comparison with it fails.
struct dj_test_text
{
    const char* text;    // the bytes, or NULL for a file
    size_t      length;  // how many bytes text holds
    const char* path;    // the file, when text is NULL
};

// 2.5    Sinks
//------------------------------------------------------------------------------
// 2.5.1
// dj_test_check_sink
//   struct: where the spec macros' checks, skips and notes go while it is
// installed (d_test_suite_set_check_sink): a runner that is not a C suite,
// such as C++'s run_module, installs one while it runs a test, so the test's
// D_TEST_REQUIRE, D_TEST_EXPECT, D_TEST_SKIP and D_TEST_NOTE are counted and
// kept there as a C suite counts and keeps them. Any of the three functions
// may be NULL, and what it would have taken is then dropped. A note arrives
// formatted, and a text check's note follows its check. Each is called on
// the thread that made the check.
//   check_values, after context so a sink of three functions leaves it NULL,
// takes a check that kept its values (test_compare.h), cut to the default
// value_width; with none, check takes it without them. plan, after it,
// takes a test's plan (test_kit.h); with none, the plan is dropped. mark
// takes a test's D_TEST_MARK_* (test_marks.h); with none, the mark is
// dropped. snapshot, last, gives the test being run as listeners see it,
// and the number of the snapshot about to be checked in it, from 1, which
// a snapshot's path is made from (test_snapshot.h); with none, a snapshot
// is named from its file alone.
struct dj_test_suite_event_node;

struct dj_test_check_sink
{
    void  (*check)(void*       _context,
                   bool        _result,
                   const char* _text,
                   const char* _message,
                   const char* _file,
                   int         _line);
    void  (*skip)(void*       _context,
                  const char* _reason);
    void  (*note)(void*       _context,
                  const char* _text);
    void* context;
    void  (*check_values)(void*                              _context,
                          bool                               _result,
                          const char*                        _text,
                          const struct dj_test_check_values* _values,
                          const char*                        _file,
                          int                                _line);
    void  (*plan)(void*  _context,
                  size_t _count);
    void  (*mark)(void*       _context,
                  int         _mark,
                  const char* _reason);
    const struct dj_test_suite_event_node*
          (*snapshot)(void*   _context,
                      size_t* _number);
};

// 2.6    Listeners
//------------------------------------------------------------------------------
// 2.6.1
// dj_test_suite_event_node
//   struct: what a listener is told of a node: the node a module, block or
// test event's context points at directly (test_event.h, 2). Every text is
// borrowed from the suite, for the call's length.
struct dj_test_suite_event_node
{
    int         kind;           // D_TEST_SUITE_NODE_*
    size_t      id;             // the node's, the same at each of its events
    const char* name;
    const char* descriptor;     // may be NULL
    const char* module;         // the module it is in, or is
    const char* block;          // the block it is in, or is; NULL for a module
    size_t      checks;         // a test's checks so far
    size_t      checks_failed;  // and failed
    bool        skipped;        // a skipped test, or one not run
    const char* skip_reason;    // may be NULL
    double      elapsed_ns;     // a timed test's time, at its end
    bool        not_run;        // a test reached after the run stopped,
                                // told as skipped, "not run"
    int         outcome;        // D_TEST_OUTCOME_* (test_marks.h), at its end
    const char* tags;           // a test's tags, its block's and module's
                                // with them; may be NULL
    size_t      attempts;       // the runs a test took past its first
                                // (--retries), at its end
};

// 2.6.2
// dj_test_suite_event_check
//   struct: what the check_failed event's context points at: the test, and
// the check's text, message, file and line, and its values when it kept
// them (test_compare.h), cut to the run's value_width.
struct dj_test_suite_event_check
{
    const struct dj_test_suite_event_node* node;
    const char*                            text;
    const char*                            message;  // may be NULL
    const char*                            file;     // may be NULL
    int                                    line;
    const struct dj_test_check_values*     values;   // may be NULL
};

// 2.6.3
// dj_test_suite_event_session
//   struct: what the session_end event's context points at: the tests that
// passed and failed, a skipped test and one not run being neither, as
// test_event.h's shape says. session_start carries none.
struct dj_test_suite_event_session
{
    size_t passed;
    size_t failed;
};

// 2.6.4
// dj_test_junit
//   struct: an opaque JUnit report, a listener's state: made by
// d_test_junit_new and freed by d_test_junit_free.
struct dj_test_junit;

// 2.6.5
// dj_test_watchdog
//   struct: an opaque watchdog, with D_CFG_TEST_TIMEOUT_WATCHDOG: made by
// d_test_watchdog_new and freed by d_test_watchdog_free.
struct dj_test_watchdog;

// 2.6.6
// dj_test_stream
//   struct: an opaque TAP or JSON stream, a listener's state: made by
// d_test_stream_new and freed by d_test_stream_free.
struct dj_test_stream;

// 2.6.7
// dj_test_state
//   struct: an opaque state, each test's last result and time as a state file
// keeps them: made by d_test_state_load and freed by d_test_state_free.
struct dj_test_state;

// 2.7    The developer loop
//------------------------------------------------------------------------------
// 2.7.1
// dj_test_progress
//   struct: a run's line of marks (--progress=dots): where the marks go and
// how far the line has come. d_test_progress_begin fills it in; its members
// are the progress functions' own.
struct dj_test_progress
{
    FILE*              file;     // where the marks go, unless the ostream
    struct dj_ostream* ostream;  // wins when set; neither, nowhere
    bool               color;    // marks in colour
    size_t             tests;    // the tests marked so far
    size_t             column;   // the marks on the line now
};

// 2.7.2
// dj_test_watch
//   struct: an opaque watch (--watch), kept from before a run to after it:
// made by d_test_watch_begin, and ended by d_test_watch_end or
// d_test_watch_free.
struct dj_test_watch;

// 2.8    Shards
//------------------------------------------------------------------------------
// 2.8.1
// dj_test_shard
//   struct: an opaque shard of a run (--shard=K/N): which of the run's tests
// it takes. Made by d_test_shard_begin, and freed by d_test_shard_free.
struct dj_test_shard;


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Lifetime and options
//------------------------------------------------------------------------------
/**
 * @brief Creates an empty suite, with the default options.
 *
 * @post The suite belongs to the caller, who releases it with
 *       d_test_suite_free.
 * @return the suite, or `NULL` if allocation failed.
 */
struct dj_test_suite*
d_test_suite_new(void);

/**
 * @brief Releases a suite and everything it recorded.
 *
 * @param[in] _suite  the suite; may be `NULL`.
 * @post `_suite` is invalid.
 */
void
d_test_suite_free(
    struct dj_test_suite* _suite
);

// d_test_suite_options_init, d_test_suite_options_load and
// d_test_suite_options_parse, which fill options in, are
// test_suite_options.h's.

/**
 * @brief Sets what a suite reports and where.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _options  the options, copied; the filter and output texts
 *                          are not, so they must outlive the run, as must the
 *                          stream and the ostream.
 */
void
d_test_suite_set_options(
    struct dj_test_suite*               _suite,
    const struct dj_test_suite_options* _options
);

// 3.2    Building a suite
//------------------------------------------------------------------------------
// each open call starts a node beneath the one before it: a block belongs to
// the module open last, a test to the block open last (or to the module, when
// it has none). The names are copied. A call returns false when the suite is
// NULL or could not grow, and the suite then reports
// D_TEST_SUITE_EXIT_ERROR.

/**
 * @brief Opens a module, closing whatever block and test were open.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _name   the module's name; copied.
 * @return `true` if opened; `false` when `_suite` is `NULL` or out of memory,
 *         which makes the run D_TEST_SUITE_EXIT_ERROR.
 */
bool
d_test_suite_module(
    struct dj_test_suite* _suite,
    const char*           _name
);

/**
 * @brief Opens a block beneath the module open last, closing whatever block
 *        and test were open; before any module, at the top level.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _name   the block's name; copied.
 * @return `true` if opened; `false` when `_suite` is `NULL` or out of memory,
 *         which makes the run D_TEST_SUITE_EXIT_ERROR.
 */
bool
d_test_suite_block(
    struct dj_test_suite* _suite,
    const char*           _name
);

/**
 * @brief Opens a test beneath the block open last, or the module when it has
 *        none, closing the test that was open.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _name   the test's name; copied.
 * @return `true` if opened; `false` when `_suite` is `NULL` or out of memory,
 *         which makes the run D_TEST_SUITE_EXIT_ERROR.
 */
bool
d_test_suite_test(
    struct dj_test_suite* _suite,
    const char*           _name
);

/**
 * @brief Gives the node opened last its descriptor: one clause saying what it
 *        verifies, as a spec row's descriptor does.
 *
 * @param[in,out] _suite       the suite.
 * @param[in]     _descriptor  the text, copied; `NULL` clears it.
 * @return `true` if recorded, `false` when nothing is open or out of memory.
 */
bool
d_test_suite_describe(
    struct dj_test_suite* _suite,
    const char*           _descriptor
);

/**
 * @brief Attaches a note to the node opened last: what a check cannot carry,
 *        such as the value a failed check got, or a module's build profile.
 *
 * @note The report prints a note beneath its node, in the order it was made
 *       among that node's checks. At D_TEST_SUITE_SHOW_CHECKS every note is
 *       printed; otherwise a test's notes are printed when the test fails, and
 *       a module's or block's when a test beneath it fails. A note's text may
 *       run to several lines; a final newline is dropped.
 * @note Every note is kept until the suite is freed, whatever the options, so
 *       a note belongs beside a check, not in a loop of thousands.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _format  a printf format.
 * @param[in]     ...      its arguments.
 * @return `true` if recorded; `false` when nothing is open, `_format` is
 *         `NULL` or cannot be formatted, or out of memory (which, as for a
 *         check, makes the run D_TEST_SUITE_EXIT_ERROR).
 */
bool
d_test_suite_note(
    struct dj_test_suite* _suite,
    const char*           _format,
    ...
) D_FORMAT_PRINTF(2, 3);

/**
 * @brief d_test_suite_note with its arguments as a `va_list`, for a helper
 *        that takes its own format.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _format  a printf format.
 * @param[in]     _args    its arguments; read as vsnprintf reads them.
 * @return as d_test_suite_note.
 */
bool
d_test_suite_vnote(
    struct dj_test_suite* _suite,
    const char*           _format,
    va_list               _args
) D_FORMAT_PRINTF(2, 0);

/**
 * @brief Records a check against the test opened last.
 *
 * @note A check made before any test is open opens one, named after the
 *       expression, so it is counted rather than lost. The first time a check
 *       does so in a suite, a note on that test names the check and says to
 *       call d_test_suite_test first.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _result  whether the check held.
 * @param[in]     _expr    what was checked, as source text; copied.
 * @param[in]     _file    the source file, as __FILE__ gives it; copied.
 * @param[in]     _line    the source line.
 * @return `_result`, so a caller can stop on a failed check.
 */
bool
d_test_suite_check(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _expr,
    const char*           _file,
    int                   _line
);

/**
 * @brief Records a named check with a message, the form a standalone
 *        D_ASSERT_* leaf converts to.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _result   whether the check held.
 * @param[in]     _name     the check's name; copied.
 * @param[in]     _message  what a failure means; copied; may be `NULL`.
 * @param[in]     _file     the source file; copied.
 * @param[in]     _line     the source line.
 * @return `_result`.
 */
bool
d_test_suite_check_msg(
    struct dj_test_suite* _suite,
    bool                  _result,
    const char*           _name,
    const char*           _message,
    const char*           _file,
    int                   _line
);

/**
 * @brief Marks the test opened last as skipped: neither passed nor failed,
 *        and not empty.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _reason  why, for the report; copied; may be `NULL`.
 * @return `true` if recorded, `false` when no test is open or out of memory.
 */
bool
d_test_suite_skip(
    struct dj_test_suite* _suite,
    const char*           _reason
);

/**
 * @brief Adds a module spec: opens its module, blocks and tests in order and
 *        runs each test's function once, recording its checks.
 *
 * @note A test the options' filter excludes is neither opened nor run. A row
 *       with a `NULL` function is recorded as failed.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _module  the spec; it and its strings must outlive the call.
 * @return `true` if every node was recorded, `false` otherwise.
 */
bool
d_test_suite_add_module(
    struct dj_test_suite*             _suite,
    const struct dj_test_module_spec* _module
);

// 3.3    Running a suite
//------------------------------------------------------------------------------
/**
 * @brief Reports a suite: the tests, as its options ask, the summary, and each
 *        module's results table.
 *
 * @note Checks are evaluated when they are made, so this only reports; it
 *       runs nothing, and may be called more than once.
 *
 * @param[in]  _suite    the suite.
 * @param[out] _summary  receives the counts; may be `NULL`.
 * @return D_TEST_SUITE_EXIT_PASSED, _FAILED or _ERROR.
 */
int
d_test_suite_run(
    const struct dj_test_suite* _suite,
    struct dj_test_summary*     _summary
);

/**
 * @brief Ends a run early: every test reached afterwards is reported as not
 *        run, and its checks are not counted, so the totals still add up.
 *
 * @note A spec run checks the options' stop_on_failure and max_failures after
 *       each test and stops itself; this is the same, called from a test or
 *       any code with the suite. `NULL` stops the suite a spec run is in.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_test_suite_stop(
    struct dj_test_suite* _suite
);

/**
 * @brief Whether a suite has stopped.
 *
 * @param[in] _suite  the suite; `NULL` is the suite a spec run is in.
 * @return `true` once the suite has stopped; `false` otherwise, or with no
 *         suite.
 */
bool
d_test_suite_stopped(
    const struct dj_test_suite* _suite
);

/**
 * @brief The whole of a runner's main: reads the command line, adds each
 *        module spec in order, reports, and frees the suite.
 *
 * @param[in] _argc     the argument count, as main received it.
 * @param[in] _argv     the arguments, as main received them.
 * @param[in] _title    the report's heading.
 * @param[in] _modules  the module specs, in order.
 * @param[in] _count    how many there are.
 * @return the process's exit code: D_TEST_SUITE_EXIT_*, or 0 after `--help`.
 */
int
d_test_run_modules(
    int                                      _argc,
    char**                                   _argv,
    const char*                              _title,
    const struct dj_test_module_spec* const* _modules,
    size_t                                   _count
);

// 3.4    Support for the check macros
//------------------------------------------------------------------------------
// the spec macros below reach the suite being run, which
// d_test_suite_add_module sets for the length of each test function, through
// these; or, while one is installed, a check sink (2.5.1), which takes the
// place of any suite. With neither, a failure is written to stderr (a text
// check's note with it), and D_TEST_REQUIRE still returns false from the
// test; a note is dropped. d_test_suite_check_text_at is
// d_test_suite_check_text with the place the check was made, which the text
// macros pass.

/**
 * @brief Records a check made by a spec macro, against the suite being run,
 *        or the check sink installed.
 *
 * @param[in] _result  whether the check held.
 * @param[in] _expr    what was checked, as source text.
 * @param[in] _file    the source file, as __FILE__ gives it.
 * @param[in] _line    the source line, as __LINE__ gives it.
 * @return `_result`, as recorded; a failure with neither a suite nor a sink
 *         is written to stderr.
 */
bool
d_test_suite_require(
    bool        _result,
    const char* _expr,
    const char* _file,
    int         _line
);

/**
 * @brief d_test_suite_require, with a message kept beside the check: what a
 *        check that is more than an expression found, such as the C++
 *        face's exception checks (test_throws.hpp).
 *
 * @param[in] _result   whether the check held.
 * @param[in] _text     what was checked; copied.
 * @param[in] _message  what was found; copied; may be `NULL`.
 * @param[in] _file     the source file, as __FILE__ gives it.
 * @param[in] _line     the source line, as __LINE__ gives it.
 * @return `_result`, as recorded.
 */
bool
d_test_suite_require_msg(
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
);

/**
 * @brief Skips the test being run, or hands the skip to the check sink
 *        installed; outside a spec run, with no sink, does nothing.
 *
 * @param[in] _reason  why, copied; may be `NULL`.
 */
void
d_test_suite_skip_current(
    const char* _reason
);

/**
 * @brief Attaches a note to the node being run, as d_test_suite_note does, or
 *        hands it, formatted, to the check sink installed.
 *
 * @param[in] _format  a printf format.
 * @param[in] ...      its arguments.
 * @return `true` if recorded or handed on; `false` when there is no suite
 *         and no sink that takes notes, `_format` is `NULL` or cannot be
 *         formatted, or out of memory.
 */
bool
d_test_suite_note_current(
    const char* _format,
    ...
) D_FORMAT_PRINTF(1, 2);

/**
 * @brief d_test_suite_check_text, with the place the check was made, which
 *        the text macros pass.
 *
 * @param[in,out] _suite     the suite; `NULL` is the check sink installed, or
 *                           the suite being run, or, with neither, stderr.
 * @param[in]     _name      the check's name; `NULL` is "text".
 * @param[in]     _actual    the text the test produced.
 * @param[in]     _expected  the text it should have.
 * @param[in]     _file      the check's file; may be `NULL`.
 * @param[in]     _line      its line.
 * @return `true` when the texts are equal.
 */
bool
d_test_suite_check_text_at(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected,
    const char*           _file,
    int                   _line
);

/**
 * @brief Installs a check sink, until the call that gives back the one it
 *        returns.
 *
 * @note While a sink is installed, the spec macros' checks, skips and notes go
 *       to it and to no suite, as does a check made with a `NULL` suite. A spec
 *       test that d_test_suite_add_module runs meanwhile hides it for its
 *       length, so a C suite run from inside a sink's test keeps its own
 *       checks. Calls nest: a runner installs its sink, runs the test, and
 *       installs again what it was given back.
 *
 * @param[in] _sink  the sink, which must outlive its installation; `NULL`
 *                   installs none, so the spec macros reach the suite being
 *                   run, or stderr.
 * @return the sink installed before, to install again when this one is done;
 *         `NULL` if there was none.
 */
const struct dj_test_check_sink*
d_test_suite_set_check_sink(
    const struct dj_test_check_sink* _sink
);

// 3.5    Check helpers
//------------------------------------------------------------------------------
/**
 * @brief NULL-safe string equality, for a check's condition.
 *
 * @note It is a function, not part of a macro, so that an array argument
 *       decays to a pointer and its NULL test is a real one.
 *
 * @param[in] _a  the first string; may be `NULL`.
 * @param[in] _b  the second string; may be `NULL`.
 * @return `true` if both are `NULL`, or both are non-`NULL` and equal.
 */
bool
d_test_suite_str_equal(
    const char* _a,
    const char* _b
);

// 3.6    Comparing text
//------------------------------------------------------------------------------
// A text check compares what a test produced with what it should be, line by
// line, and when they differ, notes where: the first line that differs, the
// column of its first differing byte, and both lines.
//   A CR just before an LF is ignored on both sides, since the tree's files
// check out with CRLF on Windows; every other byte counts, a CR elsewhere
// included. When one side ends with a newline and the other does not, that
// is a difference of its own, noted after any line that differs.
//   In the note, each line is shown between quotes, a tab as \t, a CR as \r,
// any other control byte as \xNN, a quote as \" and a backslash as \\.
// Columns count the line's own bytes from 1, not its escapes. A line over 120
// bytes is shown as the 120 bytes around the column, with "..." outside the
// quotes at each end that was cut. When one side runs out of lines first, the
// note says which, after which line, and shows the other side's next line.

/**
 * @brief A text in memory: _length bytes from _text.
 *
 * @param[in] _text    the bytes; they must outlive the check. `NULL` with a
 *                     length of 0 is the empty text, and with any other length
 *                     is no text, which fails a comparison.
 * @param[in] _length  how many bytes there are; a NUL among them is a byte
 *                     like any other.
 * @return the text.
 */
struct dj_test_text
d_test_text_buffer(
    const char* _text,
    size_t      _length
);

/**
 * @brief A text in memory, up to its terminating NUL.
 *
 * @param[in] _text  the string; `NULL` is no text, which fails a comparison.
 * @return the text.
 */
struct dj_test_text
d_test_text_cstr(
    const char* _text
);

/**
 * @brief A text in a file, read whole, in binary, when it is compared.
 *
 * @param[in] _path  the file's path; it must outlive the check. A file that
 *                   cannot be read, or a `NULL` path, fails a comparison, and
 *                   the note names the path and why.
 * @return the text.
 */
struct dj_test_text
d_test_text_file(
    const char* _path
);

/**
 * @brief Records one check, named _name, that two texts are the same; when
 *        they are not, attaches a note to the test saying where they differ.
 *
 * @note Either side may be a buffer, a string or a file. A file is read
 *       whole; there is no limit on a text's length.
 * @note As for any check, one made with no test open opens one (3.2).
 *
 * @param[in,out] _suite     the suite; `NULL` is the suite a spec run is in,
 *                           and outside a spec run, a failure and its note go
 *                           to stderr.
 * @param[in]     _name      the check's name, which also starts the note;
 *                           copied.
 * @param[in]     _actual    the text the test produced ("got" in the note).
 * @param[in]     _expected  the text it should be ("want" in the note).
 * @return `true` if the texts are the same; `false` if they differ, or a side
 *         is no text or cannot be read.
 */
bool
d_test_suite_check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    struct dj_test_text   _actual,
    struct dj_test_text   _expected
);

/**
 * @brief Whether the update mode is on: whether an expected text read from a
 *        file is to be rewritten with what a test produced.
 *
 * @note For a writer of a suite's own that keeps expected texts inside
 *       another format, which rewrites them itself under this switch and
 *       says so with d_test_suite_check_updated. Outside a spec run, with no
 *       suite, it is the switch d_test_suite_set_update_default sets.
 *
 * @param[in] _suite  the suite; `NULL` is the suite a spec run is in.
 * @return `true` when the mode is on.
 */
bool
d_test_suite_updating(
    const struct dj_test_suite* _suite
);

/**
 * @brief Counts a check whose expected text was rewritten: a failed check
 *        noted "updated" and the file's path, as a text check makes one, so
 *        no run that updated anything passes.
 *
 * @param[in,out] _suite  the suite; `NULL` as for d_test_suite_check_text.
 * @param[in]     _name   the check's name; copied.
 * @param[in]     _path   the file rewritten; copied.
 * @return `false`, as the check failed; `false` too if it could not be kept.
 */
bool
d_test_suite_check_updated(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _path
);

/**
 * @brief Sets the update mode for checks made with no suite, as the C++
 *        face's runs make them through a check sink.
 *
 * @param[in] _update  the mode; it starts as D_CFG_TEST_UPDATE.
 * @return the mode it replaced, for the caller to give back.
 *
 * The default is the whole process's: a worker thread's test beside others
 * is refused it, and fails, saying why (test_jobs.h).
 */
bool
d_test_suite_set_update_default(
    bool _update
);

/**
 * @brief The shell a transcript checked against a suite runs in
 *        (test_transcript.h): the suite's option transcript_shell, or, with
 *        no suite, the default d_test_suite_set_transcript_shell_default
 *        sets.
 *
 * @param[in] _suite  the suite; `NULL` is the suite a spec run is in, or the
 *                    check sink installed.
 * @return the shell; `NULL` or "" for sh where the system has one, else
 *         cmd.
 */
const char*
d_test_suite_transcript_shell(
    const struct dj_test_suite* _suite
);

/**
 * @brief Sets the shell for transcripts checked with no suite, as the C++
 *        face's runs check them through a check sink.
 *
 * @param[in] _shell  the shell, or `NULL` or "" for sh where the system has
 *                    one, else cmd; it starts as D_CFG_TEST_TRANSCRIPT_SHELL,
 *                    and must outlive its use.
 * @return the shell it replaced, for the caller to give back.
 *
 * The default is the whole process's: a worker thread's test beside others
 * is refused it, and fails, saying why (test_jobs.h).
 */
const char*
d_test_suite_set_transcript_shell_default(
    const char* _shell
);

/**
 * @brief Sets how many differences an arrays-equal check made with no suite
 *        lists, as the C++ face's runs make them through a check sink.
 *
 * @param[in] _count  the count, held to 1 to 64; it starts as
 *                    D_CFG_TEST_ARRAY_DIFFS.
 * @return the count it replaced, for the caller to give back.
 *
 * The default is the whole process's: a worker thread's test beside others
 * is refused it, and fails, saying why (test_jobs.h).
 */
size_t
d_test_suite_set_array_diffs_default(
    size_t _count
);

// 3.7    Shared with the C++ face
//------------------------------------------------------------------------------
/**
 * @brief The columns a text takes on a terminal, by which both faces' results
 *        tables pad their cells.
 *
 * @note UTF-8 is read a code point at a time: an East Asian wide or fullwidth
 *       character takes two columns, a combining mark, a variation selector
 *       and a zero-width joiner none, and anything else one. A byte that
 *       begins no valid sequence takes one column, as a terminal shows it.
 *       A carriage return takes none, as the tables drop it.
 *
 * @param[in] _text    the text; `NULL` takes no columns.
 * @param[in] _length  how many bytes of it.
 * @return the columns.
 */
size_t
d_internal_test_suite_display_width(
    const char* _text,
    size_t      _length
);

/**
 * @brief Whether a report is in colour, by the colour asked for and where the
 *        report goes.
 *
 * @note D_TEST_SUITE_COLOR_AUTO is colour when the destination is a terminal
 *       that shows it, NO_COLOR is unset or empty, and TERM is not "dumb".
 *       An ostream says whether it is such a terminal; a C stream is asked
 *       through c/filesys, and on Windows is never one.
 *
 * @param[in] _color    D_TEST_SUITE_COLOR_*; any other value is no colour.
 * @param[in] _stream   the C stream the report goes to; may be `NULL`.
 * @param[in] _ostream  the ostream, which wins when it is not `NULL`.
 * @return `true` for colour.
 */
bool
d_test_suite_color_on(
    int                      _color,
    FILE*                    _stream,
    const struct dj_ostream* _ostream
);

/**
 * @brief The console stream a report goes to when nothing else is set:
 *        stdout, or stderr when D_CFG_TEST_OUTPUT_STREAM is 1.
 *
 * @return the stream.
 */
FILE*
d_test_suite_console(void);

/**
 * @brief Writes a time as a report prints it: "1234 ns", "1.234 us",
 *        "1.234 ms" or "1.234 s".
 *
 * @param[in]  _ns      the time in nanoseconds; below 0 is 0.
 * @param[in]  _unit    D_TEST_SUITE_TIME_*; any other value is automatic.
 * @param[out] _buffer  receives the text, cut to its room; may be `NULL`
 *                      when `_size` is 0.
 * @param[in]  _size    the room, terminator included.
 * @return the text's length, as snprintf gives it: a length of `_size` or
 *         more says it was cut.
 */
size_t
d_test_suite_format_time(
    double _ns,
    int    _unit,
    char*  _buffer,
    size_t _size
);

/**
 * @brief How many expected texts checks made with no suite have rewritten,
 *        for a runner that is not a C suite (the C++ face's).
 *
 * @return the count since the program started.
 */
size_t
d_test_suite_updated_count(void);

/**
 * @brief Takes a stop asked with no suite while a check sink was installed:
 *        a runner that is not a C suite reads it after each test.
 *
 * @return `true` when d_test_suite_stop was called so since the last take.
 */
bool
d_test_suite_take_stop(void);

// 3.8    The test djin (D_CFG_TEST_MACHINE)
//------------------------------------------------------------------------------
// with D_CFG_TEST_MACHINE, the djin `test`: a run's settings as the variables
// of a static option_env frame, each default its knob, so a file, the
// environment, the command line, a script or a test sets them by their full
// names: test.color = never in a file, DJINTERP_TEST_COLOR=never in the
// environment. The counters' four rows (test_counter.h, section 4) join it
// under their own names. Both faces' runners start a run's options from it
// (d_test_suite_options_load): when the program has not registered it, the
// run does, with the process's registry, and reads DJINTERP_TEST_* into it.
// The run's flags go over it.
#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // 3.8.1
    // D_TEST_SUITE_ENV_VAR_COUNT
    //   constant: the rows of d_test_suite_env_vars, named as the options'
    // members: show, table, filter, output, color, timing, time_unit,
    // stop_on_failure, max_failures, repeat, repeat_until, update,
    // timeout_ms, timeout_mode, listeners, hook_failure, paused_tests,
    // array_diffs, break_on, keep_temp, leak_check, list, shuffle, seed,
    // report_junit, report_tap, report_json, state, rerun_failed,
    // failed_first, value_width, xpass_fails, each, snapshot,
    // snapshot_path, snapshot_redact, retries, flaky_fails, quarantine,
    // assume, deny, unknown_probe_fails, list_probes, jobs, jobs_mode,
    // jobs_report, jobs_order, progress, durations, focus_fails, watch,
    // watch_paths, watch_run, watch_interval, shard, shard_by, shard_env,
    // list_format, type_names, clock_step, clock_rate, clock_scope, child,
    // mock_calls and transcript_shell. A time limit's mode the build has not
    // got is an unbuilt value: binding it is refused by name.
    #define D_TEST_SUITE_ENV_VAR_COUNT  65u

    /**
     * @brief The run's schema, for d_option_env_declare_all.
     *
     * @return the D_TEST_SUITE_ENV_VAR_COUNT rows; constant, and borrowed by
     *         any frame that declares them.
     */
    const struct dj_option_env_var*
    d_test_suite_env_vars(void);

    /**
     * @brief The djin `test`: a frame over static storage, named "test",
     *        that declares the run's schema and the counters', made at the
     *        first call.
     *
     * @return the djin, or `NULL` if it could not be made.
     */
    struct dj_option_env*
    d_test_suite_djin(void);

    /**
     * @brief Adds the djin to a registry, under its name. Call it once,
     *        before threads start.
     *
     * @param[in,out] _registry  the registry; NULL for the process's
     *                           (d_option_env_registry).
     * @return the registry's result: KEY_DUPLICATE when a djin of the name
     *         is in it; INVALID_ARGUMENT when the djin could not be made.
     */
    struct dj_option_result
    d_test_suite_register(
        struct dj_option_env_registry* _registry
    );

    /**
     * @brief Takes the djin out of the registry it was added to.
     *
     * @return the registry's result; KEY_ABSENT when it was in none.
     */
    struct dj_option_result
    d_test_suite_unregister(void);

    /**
     * @brief Reads a run's options from a frame that declares the schema.
     *
     * @note filter, output and report texts are borrowed from the frame,
     *       which must outlive the run; an empty text sets nothing. output
     *       reads as --output does: stdout, stderr, none or a path.
     *
     * @param[in]  _env    the frame; any of the schema's variables it does
     *                     not declare keeps its knob's default.
     * @param[in]  _scope  the scope to read in; D_OPTION_ENV_GLOBAL for none.
     * @param[out] _out    the options.
     * @return `true` when read; `false` when `_out` is `NULL`.
     */
    bool
    d_test_suite_options_from_env(
        const struct dj_option_env*   _env,
        uint32_t                      _scope,
        struct dj_test_suite_options* _out
    );
#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64

// 3.9    Listeners, hooks and pausing
//------------------------------------------------------------------------------
/**
 * @brief Binds a listener to one kind of event.
 *
 * @note The kinds are the event alphabet's (test_event.h): session, module
 *       and test start and end, a test passing, failing, being skipped or
 *       raising an error, and a check failing. A block starts and ends as a
 *       module does, with a node whose kind says which. A listener that
 *       returns D_TEST_VERDICT_CONSUME keeps the event from the listeners
 *       bound after it. Built with D_CFG_TEST_LISTENERS; without, it binds
 *       nothing.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _kind     a D_TEST_EVENT_* kind.
 * @param[in]     _fn       the listener.
 * @param[in]     _context  handed back to it at each call; may be NULL.
 * @return a handle for d_test_suite_off, or 0 when it could not be bound
 *         (a bad kind, no room for D_CFG_TEST_EVENT_MAX_LISTENERS more, or
 *         listeners not built).
 */
size_t
d_test_suite_on(
    struct dj_test_suite* _suite,
    int                   _kind,
    dj_test_listener_fn   _fn,
    void*                 _context
);

/**
 * @brief Unbinds a listener.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _handle  what d_test_suite_on returned.
 * @return `true` when it was bound.
 */
bool
d_test_suite_off(
    struct dj_test_suite* _suite,
    size_t                _handle
);

/**
 * @brief Binds the JUnit report: a listener that writes the suite's tests as
 *        JUnit XML when the session ends (at d_test_suite_run).
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _path   the report's path, copied, or "-" for stdout.
 * @return `true` when bound.
 */
bool
d_test_suite_report_junit(
    struct dj_test_suite* _suite,
    const char*           _path
);

/**
 * @brief Makes a JUnit report that any run's events can feed: bound to the
 *        test_end, check_failed and session_end events of a C suite or of
 *        the C++ face's runs, through d_test_junit_listen, it writes their
 *        tests as JUnit XML when the session ends. d_test_suite_report_junit
 *        binds one.
 *
 * @param[in] _path  the report's path, copied, or "-" for stdout.
 * @post The report belongs to the caller, who frees it with
 *       d_test_junit_free once nothing will tell it more.
 * @return the report, or `NULL` for no path or no memory.
 */
struct dj_test_junit*
d_test_junit_new(
    const char* _path
);

/**
 * @brief The JUnit report's listener, a dj_test_listener_fn: a test's end
 *        keeps its state and time, a failed check a line of its test's
 *        failure, and the session's end writes the file, one testsuite per
 *        module, one testcase per test, classed module.block.
 *
 * @param[in,out] _context  the report (d_test_junit_new).
 * @param[in]     _payload  the event; its context is a
 *                          dj_test_suite_event_node, or for check_failed a
 *                          dj_test_suite_event_check.
 * @return D_TEST_VERDICT_PASS: the report consumes nothing.
 */
int
d_test_junit_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
);

/**
 * @brief Frees a JUnit report.
 *
 * @param[in] _junit  the report; may be `NULL`.
 */
void
d_test_junit_free(
    struct dj_test_junit* _junit
);

/**
 * @brief Binds a TAP stream: the suite's tests as TAP 14, a line a test as
 *        it ends, written and flushed then, so a run that crashes keeps what
 *        it wrote, and the plan at the session's end.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _path   the stream's path, copied, or "-" for stdout.
 * @return `true` when bound; a suite has one TAP stream.
 */
bool
d_test_suite_report_tap(
    struct dj_test_suite* _suite,
    const char*           _path
);

/**
 * @brief Binds a JSON stream: the suite's events, an object a line, written
 *        and flushed as each happens: the session's, each module's and
 *        block's start and end, each test's start and end with its status,
 *        counts and time, and each failed check.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _path   the stream's path, copied, or "-" for stdout.
 * @return `true` when bound; a suite has one JSON stream.
 */
bool
d_test_suite_report_json(
    struct dj_test_suite* _suite,
    const char*           _path
);

/**
 * @brief Makes a TAP or JSON stream that any run's events can feed: bound to
 *        the kinds d_test_stream_kinds gives, through d_test_stream_listen.
 *        d_test_suite_report_tap and _json bind one. Its file opens at the
 *        session's start and closes at its end.
 *
 * @param[in] _path    the stream's path, copied, or "-" for stdout.
 * @param[in] _format  D_TEST_STREAM_TAP or D_TEST_STREAM_JSON.
 * @post The stream belongs to the caller, who frees it with
 *       d_test_stream_free once nothing will tell it more.
 * @return the stream, or `NULL` for no path, a bad format or no memory.
 */
struct dj_test_stream*
d_test_stream_new(
    const char* _path,
    int         _format
);

/**
 * @brief The event kinds a stream of a format listens to, for a runner that
 *        binds it.
 *
 * @param[in]  _format  D_TEST_STREAM_TAP or D_TEST_STREAM_JSON.
 * @param[out] _kinds   receives the kinds; room for 8.
 * @return how many; 0 for a bad format.
 */
size_t
d_test_stream_kinds(
    int  _format,
    int* _kinds
);

/**
 * @brief The stream's listener, a dj_test_listener_fn.
 *
 * @param[in,out] _context  the stream (d_test_stream_new).
 * @param[in]     _payload  the event; its context is a
 *                          dj_test_suite_event_node, for check_failed a
 *                          dj_test_suite_event_check, for session_end a
 *                          dj_test_suite_event_session, for session_start
 *                          nothing.
 * @return D_TEST_VERDICT_PASS: the stream consumes nothing.
 */
int
d_test_stream_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
);

/**
 * @brief Frees a stream, closing its file if a session left it open.
 *
 * @param[in] _stream  the stream; may be `NULL`.
 */
void
d_test_stream_free(
    struct dj_test_stream* _stream
);

/**
 * @brief Gives an imperative suite's next block its hooks: its setup runs as
 *        it opens, before_each and after_each around each of its tests, and
 *        its teardown as it closes.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _hooks  the hooks, copied; `NULL` for none.
 * @return `true`, or `false` with no suite.
 */
bool
d_test_suite_hooks(
    struct dj_test_suite*       _suite,
    const struct dj_test_hooks* _hooks
);

/**
 * @brief Pauses a run: the tests it reaches until d_test_suite_resume do not
 *        run, and their clock does not count; they are reported skipped,
 *        "paused", or left out, as the options' paused_tests says.
 *
 * @param[in,out] _suite  the suite; `NULL` is the suite a spec run is in,
 *                        or, in a run that is not a C suite (the C++
 *                        face's), that run.
 */
void
d_test_suite_pause(
    struct dj_test_suite* _suite
);

/**
 * @brief Resumes a paused run.
 *
 * @param[in,out] _suite  the suite; `NULL` as for d_test_suite_pause.
 */
void
d_test_suite_resume(
    struct dj_test_suite* _suite
);

/**
 * @brief Whether a run is paused.
 *
 * @param[in] _suite  the suite; `NULL` as for d_test_suite_pause.
 * @return `true` while paused.
 */
bool
d_test_suite_paused(
    const struct dj_test_suite* _suite
);

#if D_TEST_SUITE_HAS_WATCHDOG
    /**
     * @brief Starts a watchdog: a thread that, armed with a test's path and
     *        limit, names the test on stderr and ends the process with
     *        D_TEST_SUITE_EXIT_TIMEOUT once the test has run past it. Both
     *        faces' watchdog runs use one. Built with
     *        D_CFG_TEST_TIMEOUT_WATCHDOG.
     *
     * @post It belongs to the caller, who frees it with
     *       d_test_watchdog_free.
     * @return the watchdog, watching nothing, or `NULL` when it could not be
     *         started.
     */
    struct dj_test_watchdog*
    d_test_watchdog_new(void);

    /**
     * @brief Points the watchdog at a test, whose clock starts now.
     *
     * @param[in,out] _dog       the watchdog; `NULL` is ignored.
     * @param[in]     _path      the test's module/block/test, copied.
     * @param[in]     _limit_ms  its limit.
     */
    void
    d_test_watchdog_arm(
        struct dj_test_watchdog* _dog,
        const char*              _path,
        unsigned long            _limit_ms
    );

    /**
     * @brief Points the watchdog away from any test.
     *
     * @param[in,out] _dog  the watchdog; `NULL` is ignored.
     */
    void
    d_test_watchdog_disarm(
        struct dj_test_watchdog* _dog
    );

    /**
     * @brief Stops the watchdog's thread and frees it.
     *
     * @param[in] _dog  the watchdog; `NULL` is ignored.
     */
    void
    d_test_watchdog_free(
        struct dj_test_watchdog* _dog
    );
#endif  // D_TEST_SUITE_HAS_WATCHDOG

// 3.10   Comparing arrays
//------------------------------------------------------------------------------
/**
 * @brief Records a check that two arrays are equal, element by element.
 *
 * @note Elements are `_size` bytes each, compared by `_cmp` when given (0 is
 *       equal, as memcmp says), else by their bytes. A failure lists the
 *       first array_diffs differing indexes, each element's bytes in hex.
 *       `NULL` arrays are equal only to each other, or when `_count` is 0.
 *
 * @param[in,out] _suite  the suite; `NULL` as for d_test_suite_check_text.
 * @param[in]     _name   the check's name; copied.
 * @param[in]     _a      one array.
 * @param[in]     _b      the other.
 * @param[in]     _count  how many elements each has.
 * @param[in]     _size   each element's size in bytes.
 * @param[in]     _cmp    the comparator, or `NULL` for the bytes.
 * @param[in]     _file   the check's file; may be `NULL`.
 * @param[in]     _line   its line.
 * @return `true` when equal.
 */
bool
d_test_suite_check_array_at(
    struct dj_test_suite* _suite,
    const char*           _name,
    const void*           _a,
    const void*           _b,
    size_t                _count,
    size_t                _size,
    int                 (*_cmp)(const void*, const void*),
    const char*           _file,
    int                   _line
);

// 3.11   Breaking into a debugger
//------------------------------------------------------------------------------
/**
 * @brief Sets whether a failing check made with no suite stops in a
 *        debugger, as the C++ face's runs make them through a check sink.
 *
 * @param[in] _when  D_TEST_SUITE_BREAK_*; it starts as D_CFG_TEST_BREAK, and
 *                   any other value is D_TEST_SUITE_BREAK_NEVER.
 * @return the setting it replaced, for the caller to give back.
 *
 * The default is the whole process's: a worker thread's test beside others
 * is refused it, and fails, saying why (test_jobs.h).
 */
int
d_test_suite_set_break_default(
    int _when
);

/**
 * @brief Whether a debugger is attached to this process, as
 *        D_TEST_SUITE_BREAK_ATTACHED asks.
 *
 * @note Linux reads /proc/self/status's TracerPid; macOS and FreeBSD ask
 *       sysctl whether the process is traced; Windows asks
 *       IsDebuggerPresent. Anywhere else the answer is `false`, so a run
 *       there stops only with D_TEST_SUITE_BREAK_ALWAYS.
 *
 * @return `true` when a debugger is attached.
 */
bool
d_test_suite_debugger_attached(void);

// 3.12   Capturing output
//------------------------------------------------------------------------------
// A test captures what it writes to the standard output or error, for the
// open scope's length (test_scope.h), and compares it as any text: what the
// stream got goes to a temporary file in its place, and is read back as a
// text, until the scope ends and the stream is as it was.

/**
 * @brief Captures the standard output, error or both, until the open scope
 *        ends: what is written to them is kept instead of shown.
 *
 * @note A C stream is flushed before it is captured and read. A C++ program
 *       that turned std::ios::sync_with_stdio off flushes std::cout itself
 *       before d_test_captured.
 *
 * @param[in] _streams  D_TEST_STDOUT, D_TEST_STDERR, or both or'd; one
 *                      captured already in the scope is left as it is.
 * @return `true` when each asked for is captured; `false` outside a run, or
 *         when a stream could not be, and then that one is not.
 */
bool
d_test_capture(
    int _streams
);

/**
 * @brief What a captured stream got since d_test_capture.
 *
 * @param[in] _stream  D_TEST_STDOUT or D_TEST_STDERR.
 * @return the bytes, as a text for d_test_suite_check_text, valid until the
 *         next call for the stream or the scope's end; no text, which fails
 *         a comparison, for a stream not captured.
 */
struct dj_test_text
d_test_captured(
    int _stream
);

// 3.13   Endings
//------------------------------------------------------------------------------
// An ending check (D_TEST_EXPECT_EXIT, D_TEST_EXPECT_SIGNAL, 4.4) runs its
// expression in a child process and judges how the child ended: by exit
// with a code, by a signal, or by returning, which ends neither way. The
// child's standard output and error are kept, for d_test_ending_output. A
// child that ends by a signal keeps only what it flushed: its standard output
// goes to a file, so it is fully buffered, and a crash loses what is unflushed.
// Where fork does not exist the expression is not run, and the check notes
// that, or fails, as D_CFG_TEST_ENDINGS_UNCHECKED says. In C++11 and later
// with exceptions, an exception that leaves the expression ends the child
// too, and the check fails saying so; in C++98 the expression must not
// throw. The macros call the functions below; a test does not.

/**
 * @brief Starts an ending check: forks, the child's output going to files
 *        the parent reads.
 *
 * @return `true` in the child, which runs the expression; `false` in the
 *         parent, and where there was no child.
 */
bool
d_test_ending_fork(void);

/**
 * @brief Ends the child of an ending check whose expression returned,
 *        telling the parent so.
 *
 * @return never; `false`, for the macros' expression.
 */
bool
d_test_ending_returned(void);

/**
 * @brief Ends the child of an ending check whose expression threw, telling
 *        the parent so; the C++ forms of the macros call it.
 *
 * @return never; `false`, for the macros' expression.
 */
bool
d_test_ending_threw(void);

/**
 * @brief Judges the child of an ending check, and records the check.
 *
 * @param[in,out] _suite   the suite, when `_in_run` is `false`.
 * @param[in]     _in_run  `true` for the suite being run or the sink (the
 *                         EXPECT and REQUIRE forms); `false` for `_suite`.
 * @param[in]     _how     D_TEST_ENDS_EXIT or D_TEST_ENDS_SIGNAL.
 * @param[in]     _value   the code or signal, or D_TEST_ENDS_ANY.
 * @param[in]     _expr    the expression, as written.
 * @param[in]     _file    the check's file.
 * @param[in]     _line    its line.
 * @return `true` when the child ended as asked.
 */
bool
d_test_ending_check(
    struct dj_test_suite* _suite,
    bool                  _in_run,
    int                   _how,
    int                   _value,
    const char*           _expr,
    const char*           _file,
    int                   _line
);

/**
 * @brief What the last ending check's child wrote to its standard output or
 *        error.
 *
 * @param[in] _stream  D_TEST_STDOUT or D_TEST_STDERR.
 * @return the bytes, as a text, valid until the next ending check; no text,
 *         which fails a comparison, before any.
 */
struct dj_test_text
d_test_ending_output(
    int _stream
);

// 3.14   Leaks
//------------------------------------------------------------------------------
// With the options' leak_check on (--leak-check), each test is checked for
// memory it leaked: marked before it runs and judged after its scope ends,
// so its cleanups have run. valgrind's memcheck counts the bytes leaked since
// the mark. LeakSanitizer only says whether any memory is leaked now, so in
// one process the first test that leaks is the last one judged, and a run
// that wants each judged runs each test in its own child (isolate). Where the
// build was compiled with <valgrind/memcheck.h> at hand, a run under valgrind
// uses memcheck; else a run with LeakSanitizer uses it; else no test is
// checked, and the run notes that once. Both faces' runners call the
// functions below; a test does not.

/**
 * @brief The leak checker this process has.
 *
 * @return D_TEST_LEAK_VALGRIND, D_TEST_LEAK_LSAN or D_TEST_LEAK_NONE.
 */
int
d_test_leak_checker(void);

/**
 * @brief Marks where a test starts, for d_test_leak_found.
 *
 * @return the mark: under memcheck, the bytes leaked so far; else 0.
 */
size_t
d_test_leak_mark(void);

/**
 * @brief Whether memory was leaked since a mark, and how much.
 *
 * @note With LeakSanitizer, any leak found is the test's, and the checks
 *       after it in the process find nothing more; the message says so.
 *
 * @param[in]  _mark     what d_test_leak_mark gave.
 * @param[out] _message  receives what was found; may be `NULL`.
 * @param[in]  _size     its size.
 * @return `true` when memory was leaked since the mark.
 */
bool
d_test_leak_found(
    size_t _mark,
    char*  _message,
    size_t _size
);

// 3.15   Selection and order
//------------------------------------------------------------------------------
// A test's path is module/block/test. The options' filter picks the tests a
// run reaches: patterns separated by commas, each a part of the path, or,
// holding '*' (any run of characters, '/' too) or '?' (any one), a glob the
// whole path must match; a pattern after '-' leaves out the tests it matches,
// and a filter of such patterns alone keeps every other test. With list on
// (--list), a spec run names the tests it would run, a path a line, in the
// order it would run them, and runs none; an imperative suite names its tests
// as it opens them, so it runs them, quietly, to list them. With shuffle on
// (--shuffle), a spec run takes its modules, each module's blocks and each
// block's tests in an order its seed decides, and says the seed as it
// starts, so --seed=N runs that order again; each run of a repeated run takes
// the next seed. An imperative suite runs its tests in the order its code
// opens them. Both faces' runners call the functions below.

/**
 * @brief Whether a filter picks a test, as the options' filter reads it.
 *
 * @param[in] _filter  the filter; `NULL` or empty picks every test.
 * @param[in] _path    the test's path, module/block/test.
 * @return `true` when no pattern leaves the test out and, where the filter
 *         has a pattern that picks tests, one of them matches it.
 */
bool
d_test_selects(
    const char* _filter,
    const char* _path
);

/**
 * @brief Puts the numbers 0 to `_count - 1` in the order a shuffled run
 *        takes the things they number.
 *
 * @note The order depends only on the seed and the scope, so one module's
 *       blocks keep their order whatever else the run holds, and both faces
 *       take the same order from the same seed.
 *
 * @param[out] _order  receives the order; `NULL` is ignored.
 * @param[in]  _count  how many.
 * @param[in]  _seed   the run's seed; 0 leaves them as they are written.
 * @param[in]  _scope  what they belong to: "" for a run's modules, a
 *                     module's name for its blocks, module/block for a
 *                     block's tests; `NULL` is "".
 */
void
d_test_order(
    size_t*     _order,
    size_t      _count,
    uint32_t    _seed,
    const char* _scope
);

/**
 * @brief The seed a shuffled run takes: the options' seed, or, when that is
 *        0, one from the clock, from 1 to 99999.
 *
 * @param[in] _seed  the options' seed.
 * @return a seed other than 0.
 */
uint32_t
d_test_seed(
    uint32_t _seed
);

// 3.16   Memory between runs
//------------------------------------------------------------------------------
// A state file keeps each test's last result and time by its path, as text: a
// first line, "djinterp-test-state 2", then a line a test, its result
// (passed, failed, skipped, or flaky: failed, then passed when run again),
// its time in nanoseconds (0 for none) and its path, a backslash written as
// two and a line break as \n. A file whose first line is the first
// version's, "djinterp-test-state 1", which had no flaky, reads the same.
// With a state file (--state=PATH) a run reads it as it starts and writes it
// again when it ends: each test the run ended takes its new result, and its
// new time when it was timed; a test that failed in any run of a repeated
// run stays failed, and one flaky in any stays flaky unless another failed;
// every other line stays as it was, a test the run stopped before too. A
// flaky test is no failure: rerun_failed leaves it out. With
// rerun_failed on (--rerun-failed) the run takes only the tests the file
// says failed, and every test when none did; with failed_first on
// (--failed-first) it runs them first: at each level, the modules, blocks
// and tests holding a failure before the rest, each group in the order the
// run would take otherwise, shuffled or as written. Both read the file as it
// was when the run started. An imperative suite runs its tests in the order
// its code opens them, and leaves out those a rerun does not take. Both
// faces' runners call the functions below.

/**
 * @brief Reads a state file.
 *
 * @warning Allocates: free with d_test_state_free.
 *
 * @param[in] _path  the file; one that does not exist yet, or is empty, is a
 *                   state with no test in it.
 * @return the state, or `NULL` when the file cannot be read, is not a state
 *         file this version reads (its first line says), or memory ran out:
 *         a run then leaves the file alone.
 */
struct dj_test_state*
d_test_state_load(
    const char* _path
);

/**
 * @brief Writes a state to the file it was read from: to a file beside it,
 *        named for it with ".tmp" added, then over it, so a run that ends
 *        while writing leaves the old file whole.
 *
 * @param[in] _state  the state.
 * @return `true` when the file holds every result the state was given.
 */
bool
d_test_state_save(
    const struct dj_test_state* _state
);

/**
 * @brief Frees a state, its file untouched.
 *
 * @param[in] _state  the state; `NULL` is ignored.
 */
void
d_test_state_free(
    struct dj_test_state* _state
);

/**
 * @brief Keeps a test's new result and time, which the state writes when it
 *        is saved.
 *
 * @param[in,out] _state       the state.
 * @param[in]     _path        the test's path, module/block/test.
 * @param[in]     _result      D_TEST_STATE_PASSED, D_TEST_STATE_FAILED,
 *                             D_TEST_STATE_SKIPPED or D_TEST_STATE_FLAKY;
 *                             anything else is ignored.
 * @param[in]     _elapsed_ns  its time; 0 for untimed, which keeps the time
 *                             it had.
 *
 * A failure the state was given stays, whatever the same test does after;
 * flakiness stays, unless a failure follows.
 */
void
d_test_state_record(
    struct dj_test_state* _state,
    const char*           _path,
    int                   _result,
    double                _elapsed_ns
);

/**
 * @brief A test's result and time as the file held them when it was read.
 *
 * @param[in]  _state       the state; `NULL` holds no test.
 * @param[in]  _path        the test's path.
 * @param[out] _elapsed_ns  receives its time, 0 for none; may be `NULL`.
 * @return D_TEST_STATE_PASSED, D_TEST_STATE_FAILED, D_TEST_STATE_SKIPPED,
 *         D_TEST_STATE_FLAKY, or D_TEST_STATE_NONE when the file had no
 *         line for it.
 */
int
d_test_state_last(
    const struct dj_test_state* _state,
    const char*                 _path,
    double*                     _elapsed_ns
);

/**
 * @brief Whether the test a path names, or any test beneath it, failed as
 *        the file held them when it was read.
 *
 * @param[in] _state  the state; `NULL` holds no test.
 * @param[in] _path   a module's name, module/block, or a test's path.
 * @return `true` when one did.
 */
bool
d_test_state_failed_at(
    const struct dj_test_state* _state,
    const char*                 _path
);

/**
 * @brief How many tests failed as the file held them when it was read.
 *
 * @param[in] _state  the state; `NULL` holds no test.
 * @return how many.
 */
size_t
d_test_state_failures(
    const struct dj_test_state* _state
);

/**
 * @brief A listener for test_end that keeps each test's result and time in
 *        a state (d_test_state_record); a test not run keeps its line.
 *
 * @param[in] _context  the state.
 * @param[in] _payload  the event.
 * @return D_TEST_VERDICT_PASS.
 */
int
d_test_state_listen(
    void*                               _context,
    const struct dj_test_event_payload* _payload
);

/**
 * @brief Binds a state to a suite: the suite keeps each test's result in it,
 *        in a quiet run too, and takes a rerun's tests and a failed-first
 *        order from it, as its options ask.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _state  the state, which must outlive the suite; saving it
 *                        is the caller's.
 * @return `true` when bound; `false` with no listeners to bind it by, or a
 *         state bound already.
 */
bool
d_test_suite_remember(
    struct dj_test_suite* _suite,
    struct dj_test_state* _state
);

// 3.17   The developer loop
//------------------------------------------------------------------------------
// Four things for a developer who runs the tests again and again. A progress
// line (--progress=dots): a mark as each test ends, 64 a line, each line
// ending with how many tests have ended, then the report. The marks go before
// the report, where it goes, into a file d_test_run_modules opens as the run
// starts too; a run with no report has none, and so has a suite that opens
// its report's file only as it reports. A teardown that fails a test after
// its mark gives it an 'F' of its own. The slowest tests (--durations=N):
// the N slowest of a run, slowest first, listed before its summary; a run
// that lists them times its tests. Focus: a spec run that picks a test
// tagged focus (D_TEST_SUITE_FOCUS_TAG), or one in a block or module tagged
// so, runs only such tests and says how many others it left out, and a list
// names only them; where focus is forbidden (--no-focus, the environment, or
// D_CFG_TEST_FOCUS_FAILS for a build) it runs every test, says how many are
// tagged, and fails. An imperative suite, which opens its tests as its code
// reaches them, is never focused, but fails as a spec run does where focus is
// forbidden. And a watch (--watch): once a run is reported, it waits until
// what it watches changes, then runs the program again in its place, last
// time's failures first. It watches the program's own file, which a build
// writes again (D_TEST_SUITE_HAS_WATCH), or the files and directories it is
// given (--watch=PATHS), each directory with what is under it but its names
// that begin with a dot, and passes over the files the run writes itself: its
// report, its streams and its state file. A change counts once what changed
// has stood still for one look (--watch-interval=MS); a command
// (--watch-run=CMD, the build, say) runs first, and one that fails waits for
// the next change. A run that names no state file keeps one in the temporary
// directory, dtest-watch-PID.state. A run inside another run's test never
// watches. Both faces' runners call the functions below.

/**
 * @brief Readies a run's line of marks, as its options say where it goes.
 *
 * @param[out] _progress  the line; nowhere when the options ask for none.
 * @param[in]  _options   the run's options.
 */
void
d_test_progress_begin(
    struct dj_test_progress*            _progress,
    const struct dj_test_suite_options* _options
);

/**
 * @brief Writes a test's mark, beginning a line when the one before is full.
 *
 * @param[in,out] _progress  the line.
 * @param[in]     _mark      the mark (D_TEST_SUITE_PROGRESS_DOTS lists
 *                           them); '\0' writes none.
 * @param[in]     _counted   `false` for a mark that is not a test's own end,
 *                           as a teardown's 'F' after it: it takes a column,
 *                           and is not counted.
 */
void
d_test_progress_mark(
    struct dj_test_progress* _progress,
    char                     _mark,
    bool                     _counted
);

/**
 * @brief Ends the line of marks, if it has any, with how many tests have
 *        ended: what the report then says starts on a line of its own.
 *
 * @param[in,out] _progress  the line; the next mark begins another.
 */
void
d_test_progress_end(
    struct dj_test_progress* _progress
);

/**
 * @brief A test's mark as its end is told: what the report's verdict for it
 *        is (D_TEST_SUITE_PROGRESS_DOTS lists the marks).
 *
 * @param[in] _node  the test, as its end is told.
 * @return the mark; '\0' for a test the run did not reach, or `NULL`.
 */
char
d_test_progress_mark_of(
    const struct dj_test_suite_event_node* _node
);

/**
 * @brief Readies a watch, before a run: what it watches as the run starts,
 *        and, when the run names none, a state file the run keeps, with its
 *        failures first.
 *
 * @warning Allocates: end it with d_test_watch_end, or free it with
 *          d_test_watch_free.
 *
 * @param[in]     _argc     the program's argument count.
 * @param[in]     _argv     its arguments, which the program is run again
 *                          with; they must outlive the watch.
 * @param[in,out] _options  the run's options; its state file and
 *                          failed_first may be set, and the watch must
 *                          outlive the run.
 * @return the watch; `NULL` when the options ask for none, the run is a list,
 *         the run is inside another run's test, or a watch cannot be had
 *         here, which is said on the console stream: the run then goes on
 *         once.
 */
struct dj_test_watch*
d_test_watch_begin(
    int                           _argc,
    char**                        _argv,
    struct dj_test_suite_options* _options
);

/**
 * @brief After a run: waits for a change, runs the watch's command if it has
 *        one, and runs the program again in this one's place.
 *
 * @param[in] _watch  the watch; `NULL` gives back `_code`.
 * @param[in] _code   the run's exit code.
 * @return `_code`, for `NULL`; with a watch it does not return: the process
 *         runs again, until it is stopped (Ctrl-C).
 */
int
d_test_watch_end(
    struct dj_test_watch* _watch,
    int                   _code
);

/**
 * @brief Frees a watch that does not wait: a run that ended before its tests.
 *
 * @param[in] _watch  the watch; `NULL` is ignored.
 */
void
d_test_watch_free(
    struct dj_test_watch* _watch
);

// 3.18   Shards and lists
//------------------------------------------------------------------------------
// A run split across machines runs a shard of it on each (--shard=K/N, the
// Kth of N, from 1). Each takes its share of the tests the run picks, by its
// filter, a rerun and focus, so the N shards together run each such test
// once, and the summary says how many were the other shards'. How they are
// shared (--shard-by): by each path's hash (D_TEST_SUITE_SHARD_BY_HASH, the
// default), dealt in turn in the order the tests are written (_ORDER), or by
// the times the state file holds (_TIME). Every shard must pick the same
// tests, and a shard by time must read the same state file, or a test may
// run twice or not at all; scripts/dtest/dtest_state_merge.py folds the
// shards' state files into one for the next run. An imperative suite, whose
// code opens its tests, is shared by hash, or by order as they open; a shard
// by time with no state, or no time in it, by hash, and the summary says so.
// A run that names no shard, under Bazel, takes Bazel's (TEST_TOTAL_SHARDS,
// and TEST_SHARD_INDEX, from 0) and touches the file Bazel names
// (TEST_SHARD_STATUS_FILE), as Bazel asks a runner that shards to, unless
// shard_env is off (--no-shard-env, D_CFG_TEST_SHARD_ENV).
//   A list (--list) names the shard's tests only. As JSON (--list=json) it is
// one document, D_TEST_SUITE_LIST_JSON_HEAD, then a line a test, each the
// object d_test_list_json makes and all but the last ending with a comma,
// then D_TEST_SUITE_LIST_JSON_TAIL; each test's object names its place, the
// file and line its row gives (2.3.2), for an IDE or CTest to show it by. The
// filter's pattern path:PATH picks the test whose path is PATH exactly, so a
// tool can run one test it listed.
// Both faces' runners call the functions below.

/**
 * @brief Reads a shard: K/N, the Kth of N shards, from 1.
 *
 * @param[in]  _text   the text.
 * @param[out] _shard  receives K; may be `NULL`.
 * @param[out] _count  receives N; may be `NULL`.
 * @return `true` when the text is K/N, with 1 <= K <= N and N at most
 *         D_TEST_SUITE_SHARD_MOST.
 */
bool
d_test_shard_parse(
    const char* _text,
    size_t*     _shard,
    size_t*     _count
);

/**
 * @brief Readies a run's shard, as its options say: their shard, or, when
 *        they name none and shard_env is on, Bazel's; with shard_env on, it
 *        then touches the file Bazel names.
 *
 * @warning Allocates: free it with d_test_shard_free.
 *
 * @param[out] _shard    receives the shard, or `NULL` when the run is whole:
 *                       no shard named, or one of one.
 * @param[in]  _options  the run's options.
 * @return 0, or -1 when the options' shard is not K/N, Bazel's variables do
 *         not name a shard (each said on the console stream), or memory ran
 *         out: the run should end with D_TEST_SUITE_EXIT_ERROR.
 */
int
d_test_shard_begin(
    struct dj_test_shard**              _shard,
    const struct dj_test_suite_options* _options
);

/**
 * @brief Adds a test the run picks, by its path, in the order the tests are
 *        written: what a shard by order or by time is planned over, before
 *        d_test_shard_plan. A shard by hash keeps none.
 *
 * @param[in,out] _shard  the shard.
 * @param[in]     _path   the test's path, module/block/test.
 * @return `false` when memory ran out.
 */
bool
d_test_shard_add(
    struct dj_test_shard* _shard,
    const char*           _path
);

/**
 * @brief Shares the tests added out among the shards: dealt in turn, or by
 *        the state's times; a shard by hash has nothing to plan.
 *
 * @param[in,out] _shard  the shard.
 * @param[in]     _state  the state file's results, for a shard by time; may
 *                        be `NULL`, and with no time in it, by hash.
 * @return `false` when memory ran out.
 */
bool
d_test_shard_plan(
    struct dj_test_shard*       _shard,
    const struct dj_test_state* _state
);

/**
 * @brief Whether a shard takes a test: one its plan gave it, or, with no
 *        plan, one whose path hashes to it, or, by order, the next test an
 *        imperative suite opens, dealt in turn.
 *
 * @param[in,out] _shard  the shard; `NULL` takes every test.
 * @param[in]     _path   the test's path.
 * @return `true` when it does.
 */
bool
d_test_shard_takes(
    struct dj_test_shard* _shard,
    const char*           _path
);

/**
 * @brief Says which shard it is and how it took its tests, as a report says
 *        it: "2 of 4, by hash", and why a shard by time could not be.
 *
 * @param[in]  _shard   the shard; `NULL` says "whole".
 * @param[out] _buffer  receives the text, cut to fit; may be `NULL` when
 *                      `_size` is 0.
 * @param[in]  _size    its size, the terminator included.
 * @return the text's whole length, the terminator not counted.
 */
size_t
d_test_shard_describe(
    const struct dj_test_shard* _shard,
    char*                       _buffer,
    size_t                      _size
);

/**
 * @brief Frees a shard.
 *
 * @param[in] _shard  the shard; `NULL` is ignored.
 */
void
d_test_shard_free(
    struct dj_test_shard* _shard
);

/**
 * @brief One test's line of a JSON list: its object, with no comma and no
 *        line break: its path, module, block, name, descriptor, tags (the
 *        test's, its block's and its module's, as words), its own time limit
 *        (0 for the run's), and the file and line it is written at, null
 *        where they are not known.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _module      the module's name; `NULL` is "".
 * @param[in] _block       the block's name; `NULL` is "".
 * @param[in] _name        the test's name, name[case] for a case.
 * @param[in] _descriptor  what it verifies; `NULL` is "".
 * @param[in] _tags        its tags, words separated by spaces or commas;
 *                         may be `NULL`.
 * @param[in] _timeout_ms  its own time limit.
 * @param[in] _file        the file it is written in; may be `NULL`.
 * @param[in] _line        the line; 0 when it is not known.
 * @return the object, or `NULL` when memory ran out.
 */
char*
d_test_list_json(
    const char*   _module,
    const char*   _block,
    const char*   _name,
    const char*   _descriptor,
    const char*   _tags,
    unsigned long _timeout_ms,
    const char*   _file,
    unsigned long _line
);


//==============================================================================
// 4.  CHECK MACROS
//==============================================================================

// 4.1    Imperative checks
//------------------------------------------------------------------------------
// 4.1.1
// D_TEST_CHECK
//   macro: records whether _expr holds against the open test, with its source
// text, file and line. Evaluates _expr once; the expression's value is the
// result, so `if (!D_TEST_CHECK(s, p != NULL)) { return; }` stops a section.
#define D_TEST_CHECK(_suite, _expr)                                           \
    d_test_suite_check((_suite),                                              \
                       ((_expr) ? true : false),                              \
                       #_expr,                                                \
                       __FILE__,                                              \
                       __LINE__)

// 4.1.2
// D_TEST_CHECK_MSG
//   macro: records a named check with a message, as a standalone D_ASSERT_*
// leaf did.
#define D_TEST_CHECK_MSG(_suite, _name, _expr, _message)                      \
    d_test_suite_check_msg((_suite),                                          \
                           ((_expr) ? true : false),                          \
                           (_name),                                           \
                           (_message),                                        \
                           __FILE__,                                          \
                           __LINE__)

// 4.1.3
// D_TEST_CHECK_TEXT
//   macro: records a check named _name that two dj_test_text are the same,
// with its file and line, as d_test_suite_check_text does (3.6). Its value is
// the check's result.
#define D_TEST_CHECK_TEXT(_suite, _name, _actual, _expected)                  \
    d_test_suite_check_text_at((_suite),                                      \
                               (_name),                                       \
                               (_actual),                                     \
                               (_expected),                                   \
                               __FILE__,                                      \
                               __LINE__)

// 4.1.4
// D_TEST_CHECK_ARRAY_EQ
//   macro: records in a suite whether `_count` elements of two arrays are
// equal, each `sizeof *(_a)` bytes, by their bytes (3.10). Its value is the
// check's result.
#define D_TEST_CHECK_ARRAY_EQ(_suite, _a, _b, _count)                         \
    d_test_suite_check_array_at((_suite),                                     \
                                #_a " == " #_b,                               \
                                (_a),                                         \
                                (_b),                                         \
                                (_count),                                     \
                                sizeof(*(_a)),                                \
                                NULL,                                         \
                                __FILE__,                                     \
                                __LINE__)

// 4.1.5
// D_TEST_CHECK_ARRAY_EQ_CMP
//   macro: D_TEST_CHECK_ARRAY_EQ by a comparator, `_cmp`, in place of the
// elements' bytes (3.10).
#define D_TEST_CHECK_ARRAY_EQ_CMP(_suite, _a, _b, _count, _cmp)               \
    d_test_suite_check_array_at((_suite),                                     \
                                #_a " == " #_b,                               \
                                (_a),                                         \
                                (_b),                                         \
                                (_count),                                     \
                                sizeof(*(_a)),                                \
                                (_cmp),                                       \
                                __FILE__,                                     \
                                __LINE__)

// 4.2    Spec checks
//------------------------------------------------------------------------------
// 4.2.1
// D_TEST_REQUIRE
//   macro: inside a spec test, records whether its expression holds, and
// returns false from the test when it does not. Evaluates the expression
// once. Where the preprocessor has variadic macros (everywhere but ISO C++98)
// it takes the expression as written, so a comma inside template arguments,
// as in std::is_same<A, B>::value, needs no parentheses; but a comma outside
// them is the comma operator, not a message: a message goes in D_TEST_NOTE.
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_TEST_REQUIRE(...)                                               \
        do                                                                    \
        {                                                                     \
            if (!d_test_suite_require(((__VA_ARGS__) ? true : false),         \
                                      #__VA_ARGS__,                           \
                                      __FILE__,                               \
                                      __LINE__))                              \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)
    D_ENV_PP_VARIADIC_QUIET_END
#else
    #define D_TEST_REQUIRE(_expr)                                             \
        do                                                                    \
        {                                                                     \
            if (!d_test_suite_require(((_expr) ? true : false),               \
                                      #_expr,                                 \
                                      __FILE__,                               \
                                      __LINE__))                              \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 4.2.2
// D_TEST_SKIP
//   macro: inside a spec test, marks it skipped with a reason and returns
// true, so the test counts as neither passed nor failed.
#define D_TEST_SKIP(_reason)                                                  \
    do                                                                        \
    {                                                                         \
        d_test_suite_skip_current(_reason);                                   \
                                                                              \
        return true;                                                          \
    } while (0)

// 4.2.3
// D_TEST_NOTE
//   macro: inside a spec test, attaches a note to the test, as
// d_test_suite_note does: a printf format, then its arguments. Returns
// whether the note was recorded; the test goes on either way. Defined where
// the preprocessor has variadic macros (not ISO C++98); without them, a
// test calls d_test_suite_note_current, which the macro names.
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_TEST_NOTE(...)                                                  \
        d_test_suite_note_current(__VA_ARGS__)
    D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 4.2.4
// D_TEST_EXPECT
//   macro: inside a spec test, records whether its expression holds, and goes
// on either way: under d_test_suite_add_module, a failed expectation fails the
// test when the test ends, whatever it returns. Its value is the check's
// result. Takes its expression as D_TEST_REQUIRE does, variadic where the
// preprocessor allows. C++'s run_module counts it the same way, through its
// check sink (2.5.1).
//   With no suite and no sink, a failure only goes to stderr and the test's
// verdict is what it returns, so a test that may run that way keeps the
// results, `ok = D_TEST_EXPECT(x == 1) && ok;`, and returns ok.
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_TEST_EXPECT(...)                                                \
        d_test_suite_require(((__VA_ARGS__) ? true : false),                  \
                             #__VA_ARGS__,                                    \
                             __FILE__,                                        \
                             __LINE__)
    D_ENV_PP_VARIADIC_QUIET_END
#else
    #define D_TEST_EXPECT(_expr)                                              \
        d_test_suite_require(((_expr) ? true : false),                        \
                             #_expr,                                          \
                             __FILE__,                                        \
                             __LINE__)
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 4.2.5
// D_TEST_REQUIRE_TEXT
//   macro: inside a spec test, records a check that two dj_test_text are the
// same (3.6), named by the first argument's source text, and returns false
// from the test when they are not; the note says where they differ.
#define D_TEST_REQUIRE_TEXT(_actual, _expected)                               \
    do                                                                        \
    {                                                                         \
        if (!d_test_suite_check_text_at(NULL,                                 \
                                        #_actual,                             \
                                        (_actual),                            \
                                        (_expected),                          \
                                        __FILE__,                             \
                                        __LINE__))                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 4.2.6
// D_TEST_EXPECT_TEXT
//   macro: D_TEST_REQUIRE_TEXT that goes on after a failure, as D_TEST_EXPECT
// does. Its value is the check's result.
#define D_TEST_EXPECT_TEXT(_actual, _expected)                                \
    d_test_suite_check_text_at(NULL,                                          \
                               #_actual,                                      \
                               (_actual),                                     \
                               (_expected),                                   \
                               __FILE__,                                      \
                               __LINE__)

// 4.2.7
// D_TEST_REQUIRE_ARRAY_EQ
//   macro: inside a spec test, D_TEST_CHECK_ARRAY_EQ for the test, returning
// false from it when the arrays differ.
#define D_TEST_REQUIRE_ARRAY_EQ(_a, _b, _count)                               \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_CHECK_ARRAY_EQ(NULL,                                      \
                                   _a,                                        \
                                   _b,                                        \
                                   _count))                                   \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 4.2.8
// D_TEST_REQUIRE_ARRAY_EQ_CMP
//   macro: D_TEST_REQUIRE_ARRAY_EQ by a comparator, as
// D_TEST_CHECK_ARRAY_EQ_CMP compares.
#define D_TEST_REQUIRE_ARRAY_EQ_CMP(_a, _b, _count, _cmp)                     \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_CHECK_ARRAY_EQ_CMP(NULL,                                  \
                                       _a,                                    \
                                       _b,                                    \
                                       _count,                                \
                                       _cmp))                                 \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 4.2.9
// D_TEST_EXPECT_ARRAY_EQ
//   macro: D_TEST_REQUIRE_ARRAY_EQ that goes on after a failure, as
// D_TEST_EXPECT does. Its value is the check's result.
#define D_TEST_EXPECT_ARRAY_EQ(_a, _b, _count)                                \
    D_TEST_CHECK_ARRAY_EQ(NULL,                                               \
                          _a,                                                 \
                          _b,                                                 \
                          _count)

// 4.2.10
// D_TEST_EXPECT_ARRAY_EQ_CMP
//   macro: D_TEST_EXPECT_ARRAY_EQ by a comparator, as
// D_TEST_CHECK_ARRAY_EQ_CMP compares. Its value is the check's result.
#define D_TEST_EXPECT_ARRAY_EQ_CMP(_a, _b, _count, _cmp)                      \
    D_TEST_CHECK_ARRAY_EQ_CMP(NULL,                                           \
                              _a,                                             \
                              _b,                                             \
                              _count,                                         \
                              _cmp)

// 4.3    Spec rows
//------------------------------------------------------------------------------
// 4.3.1
// D_TEST_CASE
//   macro: one row of a spec table, { "_fn", _descriptor, &_fn, 0, NULL,
// NULL, __FILE__, __LINE__ }, so a row's name is always its function's, its
// time limit the run's, it has no tags and runs once, and its place is where
// it is written. C's dj_test_case_spec and C++'s DTestSpec
// (test_defaults.hpp) begin with the same eight fields in the same order, so
// it writes a row of either; a C++ table reaches it by including this
// header.
#define D_TEST_CASE(_fn, _descriptor)                                         \
    { #_fn, (_descriptor), &_fn, 0u, NULL, NULL, __FILE__, __LINE__ }

// 4.3.2
// D_TEST_CASE_TIMEOUT
//   macro: D_TEST_CASE with the test's own time limit, in milliseconds.
#define D_TEST_CASE_TIMEOUT(_fn, _descriptor, _timeout_ms)                    \
    { #_fn, (_descriptor), &_fn, (unsigned long)(_timeout_ms), NULL, NULL,     \
      __FILE__, __LINE__ }

// 4.4    Endings
//------------------------------------------------------------------------------
// Each runs its expression once, in a child process, and judges how the child
// ended (3.13). The code or signal comes first and the expression last, which
// may hold commas where the preprocessor has variadic macros (everywhere but
// ISO C++98).
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN

    // D_INTERNAL_TEST_ENDING_RUN
    //   macro: the child's part of an ending check: the expression, and in
    // C++11 and later with exceptions, any exception that leaves it caught
    // and told to the parent, so the child never goes on into the test.
    #if ( defined(__cplusplus)           &&                                   \
          D_ENV_LANG_IS_CPP11_OR_HIGHER  &&                                   \
          D_ENV_CPP98_HAS_EXCEPTION )
        #define D_INTERNAL_TEST_ENDING_RUN(...)                               \
            ( [&]() -> void                                                   \
              {                                                               \
                  try                                                         \
                  {                                                           \
                      (void)(__VA_ARGS__);                                    \
                  }                                                           \
                  catch (...)                                                 \
                  {                                                           \
                      (void)d_test_ending_threw();                            \
                  }                                                           \
              }() )
    #else
        #define D_INTERNAL_TEST_ENDING_RUN(...)                               \
            ( (void)(__VA_ARGS__) )
    #endif  // C++11 with exceptions

    // 4.4.1
    // D_TEST_EXPECT_EXIT
    //   macro: checks that the expression ends the process by exit with
    // `_code`, or D_TEST_ENDS_ANY for any; gives the check's result.
    #define D_TEST_EXPECT_EXIT(_code, ...)                                    \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_EXIT,                         \
                                    (_code),                                  \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    // 4.4.2
    // D_TEST_REQUIRE_EXIT
    //   macro: D_TEST_EXPECT_EXIT, returning false from the test when it
    // fails.
    #define D_TEST_REQUIRE_EXIT(_code, ...)                                   \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_EXIT(_code,                                    \
                                    __VA_ARGS__))                             \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

    // 4.4.3
    // D_TEST_CHECK_EXIT
    //   macro: D_TEST_EXPECT_EXIT, recorded in the suite given.
    #define D_TEST_CHECK_EXIT(_suite, _code, ...)                             \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_EXIT,                         \
                                    (_code),                                  \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    // 4.4.4
    // D_TEST_EXPECT_SIGNAL
    //   macro: checks that the expression ends the process by `_signal`, or
    // D_TEST_ENDS_ANY for any; gives the check's result.
    #define D_TEST_EXPECT_SIGNAL(_signal, ...)                                \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_SIGNAL,                       \
                                    (_signal),                                \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    // 4.4.5
    // D_TEST_REQUIRE_SIGNAL
    //   macro: D_TEST_EXPECT_SIGNAL, returning false from the test when it
    // fails.
    #define D_TEST_REQUIRE_SIGNAL(_signal, ...)                               \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_SIGNAL(_signal,                                \
                                      __VA_ARGS__))                           \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

    // 4.4.6
    // D_TEST_CHECK_SIGNAL
    //   macro: D_TEST_EXPECT_SIGNAL, recorded in the suite given.
    #define D_TEST_CHECK_SIGNAL(_suite, _signal, ...)                         \
        ( (d_test_ending_fork())                                              \
              ? ( D_INTERNAL_TEST_ENDING_RUN(__VA_ARGS__),                    \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_SIGNAL,                       \
                                    (_signal),                                \
                                    #__VA_ARGS__,                             \
                                    __FILE__,                                 \
                                    __LINE__) )

    D_ENV_PP_VARIADIC_QUIET_END
#else
    // the same six, each expression one argument: the preprocessor has no
    // variadic macros

    // D_TEST_EXPECT_EXIT
    //   macro: as above.
    #define D_TEST_EXPECT_EXIT(_code, _expr)                                  \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_EXIT,                         \
                                    (_code),                                  \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )

    // D_TEST_CHECK_EXIT
    //   macro: as above.
    #define D_TEST_CHECK_EXIT(_suite, _code, _expr)                           \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_EXIT,                         \
                                    (_code),                                  \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )

    // D_TEST_EXPECT_SIGNAL
    //   macro: as above.
    #define D_TEST_EXPECT_SIGNAL(_signal, _expr)                              \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check(NULL,                                     \
                                    true,                                     \
                                    D_TEST_ENDS_SIGNAL,                       \
                                    (_signal),                                \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )

    // D_TEST_CHECK_SIGNAL
    //   macro: as above.
    #define D_TEST_CHECK_SIGNAL(_suite, _signal, _expr)                       \
        ( (d_test_ending_fork())                                              \
              ? ( (void)(_expr),                                              \
                  d_test_ending_returned() )                                  \
              : d_test_ending_check((_suite),                                 \
                                    false,                                    \
                                    D_TEST_ENDS_SIGNAL,                       \
                                    (_signal),                                \
                                    #_expr,                                   \
                                    __FILE__,                                 \
                                    __LINE__) )

    // D_TEST_REQUIRE_EXIT
    //   macro: as above.
    #define D_TEST_REQUIRE_EXIT(_code, _expr)                                 \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_EXIT(_code,                                    \
                                    _expr))                                   \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)

    // D_TEST_REQUIRE_SIGNAL
    //   macro: as above.
    #define D_TEST_REQUIRE_SIGNAL(_signal, _expr)                             \
        do                                                                    \
        {                                                                     \
            if (!D_TEST_EXPECT_SIGNAL(_signal,                                \
                                      _expr))                                 \
            {                                                                 \
                return false;                                                 \
            }                                                                 \
        } while (0)
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SUITE_H
