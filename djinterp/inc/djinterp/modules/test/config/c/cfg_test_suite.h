/*******************************************************************************
* djinterp [test]                                               cfg_test_suite.h
*
*   Build-time configuration for a DTest run (modules/test/c/test_suite.h,
* and the C++ face's test_options.hpp, which takes its defaults from the same
* knobs, so one -D sets both faces): what a run reports, where, in what
* colour, whether it is timed, when it stops, how often it repeats, whether
* it rewrites the expected texts it compares against, how long a test may
* run, whether listeners and hooks are built and what a failed hook does,
* how a paused run reports, how much an arrays-equal failure says,
* whether a failing check stops in a debugger, whether a test's temporary
* directory is kept, what an exception check does in a build without
* exceptions, what an ending check does where fork does not exist,
* whether each test is checked for leaked memory, whether a run
* shuffles its tests, and with what seed, whether it runs the tests that
* failed last time first, how a test registers itself, and the developer
* loop: a mark as each test ends, the slowest tests after the report,
* whether focus is forbidden, and whether a run waits for a change and runs
* again; a shard of a split run, how it takes its tests, whether Bazel's
* variables name it, and how a list is written; and the shell a
* transcript's commands run in.
*
*   targets:  modules/test/c/test_suite.h    -> D_INTERNAL_TEST_SUITE_*
*             modules/test/cpp/test_options.hpp (the option set's defaults)
*   requires: cfg_common.h (helpers)
*
*   A knob here is the build's default. A run overrides it through struct
* dj_test_suite_options, whose init reads these knobs, or a runner's flag. And
* a program that runs DTest as an abstract machine can opt in, with
* D_CFG_TEST_MACHINE, to the test djin: the same settings as option_env rows,
* each defaulting to its knob, so a file, the environment, the command line,
* a script or a test can set them by name.
*   A build that sets nothing gets today's run: every test listed, the
* results table, stdout, colour on a terminal, untimed, never stopping
* early, run once, no expected text rewritten.
*
* HOW TO USE
* ----------
*   Nothing to call: test_suite.h includes this file. Define a knob before
* that, or pass it with -D, to change its default.
*
*     cc -DD_CFG_TEST_TIMING=1 -DD_CFG_TEST_COLOR=2 ...
*
* OPTIONS
* -------
*   Each knob is a default the run can override: a member of struct
* dj_test_suite_options and a flag of d_test_run_modules (and of the C++
* face's parse_command_line), and, with D_CFG_TEST_MACHINE, a row of the test
* djin.
*
* CONFIGURATION
* -------------
*   The D_CFG_TEST_* knobs, each described, checked and resolved as
* D_INTERNAL_TEST_SUITE_* where it is defined: what the report shows and where
* it goes, colour and timing, stopping early, repeating, the update mode, time
* limits and whether the watchdog and isolation are built, listeners and hooks,
* paused tests, array diffs, the debugger stop, kept temporary directories,
* unchecked exception and ending checks, a run's jobs and whether worker
* processes and threads are built, the developer loop (progress, the slowest
* tests, focus, watch), shards and lists, and the test djin.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/c/cfg_test_suite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_* helpers, user overrides


// D_CFG_TEST_SHOW
//   brief: how much a run's report lists. Default 1, every test.
//   0 lists failing and skipped tests only; 1 every test; 2 every check as
// well. The summary and the results table are printed whatever it is.
#ifndef D_CFG_TEST_SHOW
    #define D_CFG_TEST_SHOW 1
#endif  // D_CFG_TEST_SHOW

#if ( (D_CFG_NORM(D_CFG_TEST_SHOW) < 0) ||                                    \
      (D_CFG_NORM(D_CFG_TEST_SHOW) > 2) )
    #error "D_CFG_TEST_SHOW must be 0 (failures), 1 (tests) or 2 (checks)"
#endif

// D_CFG_TEST_TABLE
//   brief: print each module's |...| results table (1, the default), or not.
#ifndef D_CFG_TEST_TABLE
    #define D_CFG_TEST_TABLE 1
#endif  // D_CFG_TEST_TABLE

#if ( (D_CFG_NORM(D_CFG_TEST_TABLE) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_TABLE) > 1) )
    #error "D_CFG_TEST_TABLE must be 0 or 1"
#endif

// D_CFG_TEST_OUTPUT_STREAM
//   brief: the console stream a report goes to when nothing else is set: 0
// stdout (the default), 1 stderr.
#ifndef D_CFG_TEST_OUTPUT_STREAM
    #define D_CFG_TEST_OUTPUT_STREAM 0
#endif  // D_CFG_TEST_OUTPUT_STREAM

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_STREAM) < 0) ||                           \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_STREAM) > 1) )
    #error "D_CFG_TEST_OUTPUT_STREAM must be 0 (stdout) or 1 (stderr)"
#endif

// D_CFG_TEST_COLOR
//   brief: whether the report colours its verdicts and its result line.
// Default 0, auto.
//   0 colours them when the report goes to a terminal that shows colour,
// NO_COLOR is unset, and TERM is not "dumb"; 1 always; 2 never. Colour marks
// only the verdicts (PASS, FAIL, SKIP) and the summary's result, so a report
// read without it loses nothing.
#ifndef D_CFG_TEST_COLOR
    #define D_CFG_TEST_COLOR 0
#endif  // D_CFG_TEST_COLOR

#if ( (D_CFG_NORM(D_CFG_TEST_COLOR) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_COLOR) > 2) )
    #error "D_CFG_TEST_COLOR must be 0 (auto), 1 (always) or 2 (never)"
#endif

// D_CFG_TEST_TIMING
//   brief: time each test, and give the sums of its block, its module and the
// run (1), or not (0, the default).
#ifndef D_CFG_TEST_TIMING
    #define D_CFG_TEST_TIMING 0
#endif  // D_CFG_TEST_TIMING

#if ( (D_CFG_NORM(D_CFG_TEST_TIMING) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_TIMING) > 1) )
    #error "D_CFG_TEST_TIMING must be 0 or 1"
#endif

// D_CFG_TEST_TIME_UNIT
//   brief: the unit times are given in: 0 ns, 1 us, 2 ms, 3 s, or 4 (the
// default) auto, which picks for each time the largest unit it is at least
// one of. The values are the C++ face's DTestTimeUnit's.
#ifndef D_CFG_TEST_TIME_UNIT
    #define D_CFG_TEST_TIME_UNIT 4
#endif  // D_CFG_TEST_TIME_UNIT

#if ( (D_CFG_NORM(D_CFG_TEST_TIME_UNIT) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_TIME_UNIT) > 4) )
    #error "D_CFG_TEST_TIME_UNIT must be 0 ns, 1 us, 2 ms, 3 s or 4 auto"
#endif

// D_CFG_TEST_STOP_ON_FAILURE
//   brief: end the run after the first failing test (1), or run every test
// (0, the default). The tests not reached are reported as not run, so the
// totals still add up.
#ifndef D_CFG_TEST_STOP_ON_FAILURE
    #define D_CFG_TEST_STOP_ON_FAILURE 0
#endif  // D_CFG_TEST_STOP_ON_FAILURE

#if ( (D_CFG_NORM(D_CFG_TEST_STOP_ON_FAILURE) < 0) ||                         \
      (D_CFG_NORM(D_CFG_TEST_STOP_ON_FAILURE) > 1) )
    #error "D_CFG_TEST_STOP_ON_FAILURE must be 0 or 1"
#endif

// D_CFG_TEST_MAX_FAILURES
//   brief: end the run once this many tests have failed. Default 0, no
// limit; up to 2147483647. A limit of 1 is D_CFG_TEST_STOP_ON_FAILURE.
#ifndef D_CFG_TEST_MAX_FAILURES
    #define D_CFG_TEST_MAX_FAILURES 0
#endif  // D_CFG_TEST_MAX_FAILURES

#if ( (D_CFG_NORM(D_CFG_TEST_MAX_FAILURES) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_MAX_FAILURES) > 2147483647) )
    #error "D_CFG_TEST_MAX_FAILURES must be between 0 and 2147483647"
#endif

// D_CFG_TEST_REPEAT
//   brief: how many times a runner runs its tests. Default 1; up to 1000000.
// Each run's summary is printed, then the totals across them; a runner fails
// if any run failed.
#ifndef D_CFG_TEST_REPEAT
    #define D_CFG_TEST_REPEAT 1
#endif  // D_CFG_TEST_REPEAT

#if ( (D_CFG_NORM(D_CFG_TEST_REPEAT) < 1) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_REPEAT) > 1000000) )
    #error "D_CFG_TEST_REPEAT must be between 1 and 1000000"
#endif

// D_CFG_TEST_REPEAT_UNTIL
//   brief: whether repeating runs all its times (0, the default), or stops
// after the first run with a failure (1), for hunting a flaky test.
#ifndef D_CFG_TEST_REPEAT_UNTIL
    #define D_CFG_TEST_REPEAT_UNTIL 0
#endif  // D_CFG_TEST_REPEAT_UNTIL

#if ( (D_CFG_NORM(D_CFG_TEST_REPEAT_UNTIL) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_REPEAT_UNTIL) > 1) )
    #error "D_CFG_TEST_REPEAT_UNTIL must be 0 (all) or 1 (failure)"
#endif

// D_CFG_TEST_UPDATE
//   brief: rewrite an expected text read from a file with what the test
// produced, when the two differ (1), or not (0, the default). A check that
// rewrites its file counts as failed, noted "updated" with the path, so no
// run that updated anything passes: review the change (git diff), then run
// again.
#ifndef D_CFG_TEST_UPDATE
    #define D_CFG_TEST_UPDATE 0
#endif  // D_CFG_TEST_UPDATE

#if ( (D_CFG_NORM(D_CFG_TEST_UPDATE) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_UPDATE) > 1) )
    #error "D_CFG_TEST_UPDATE must be 0 or 1"
#endif

// D_CFG_TEST_TIMEOUT_MS
//   brief: how long a test may run, in milliseconds. Default 0, no limit; at
// most 86400000, a day. A spec row's own timeout_ms, when it is not 0, is
// that test's limit instead.
#ifndef D_CFG_TEST_TIMEOUT_MS
    #define D_CFG_TEST_TIMEOUT_MS 0
#endif  // D_CFG_TEST_TIMEOUT_MS

#if ( (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MS) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MS) > 86400000) )
    #error "D_CFG_TEST_TIMEOUT_MS must be 0 (none) to 86400000"
#endif

// D_CFG_TEST_TIMEOUT_WATCHDOG
//   brief: build the watchdog (1), a thread that ends a run whose test hangs,
// or leave it out (0, the default). It needs c/sync's threads.
#ifndef D_CFG_TEST_TIMEOUT_WATCHDOG
    #define D_CFG_TEST_TIMEOUT_WATCHDOG 0
#endif  // D_CFG_TEST_TIMEOUT_WATCHDOG

#if ( (D_CFG_NORM(D_CFG_TEST_TIMEOUT_WATCHDOG) < 0) ||                        \
      (D_CFG_NORM(D_CFG_TEST_TIMEOUT_WATCHDOG) > 1) )
    #error "D_CFG_TEST_TIMEOUT_WATCHDOG must be 0 or 1"
#endif

// D_CFG_TEST_ISOLATE
//   brief: build isolation (1), each test in a child process, or leave it out
// (0, the default): a fork where the system has one, or the program run again
// for the test, as on Windows (D_CFG_TEST_CHILD).
#ifndef D_CFG_TEST_ISOLATE
    #define D_CFG_TEST_ISOLATE 0
#endif  // D_CFG_TEST_ISOLATE

#if ( (D_CFG_NORM(D_CFG_TEST_ISOLATE) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_ISOLATE) > 1) )
    #error "D_CFG_TEST_ISOLATE must be 0 or 1"
#endif

// D_CFG_TEST_TIMEOUT_MODE
//   brief: what a time limit does. Default 0, after: a test that returns past
// its limit fails. 1, watchdog: a test that hangs past it ends the run, named,
// with D_TEST_SUITE_EXIT_TIMEOUT. 2, isolate: a test past it is killed in its
// child process and fails, and the run goes on. A mode must be built.
#ifndef D_CFG_TEST_TIMEOUT_MODE
    #define D_CFG_TEST_TIMEOUT_MODE 0
#endif  // D_CFG_TEST_TIMEOUT_MODE

#if ( (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MODE) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MODE) > 2) )
    #error "D_CFG_TEST_TIMEOUT_MODE must be 0 after, 1 watchdog or 2 isolate"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MODE) == 1) &&                           \
      (D_CFG_NORM(D_CFG_TEST_TIMEOUT_WATCHDOG) == 0) )
    #error "D_CFG_TEST_TIMEOUT_MODE 1 needs D_CFG_TEST_TIMEOUT_WATCHDOG 1"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_TIMEOUT_MODE) == 2) &&                           \
      (D_CFG_NORM(D_CFG_TEST_ISOLATE) == 0) )
    #error "D_CFG_TEST_TIMEOUT_MODE 2 needs D_CFG_TEST_ISOLATE 1"
#endif

// D_CFG_TEST_LISTENERS
//   brief: build the lifecycle listeners (1, the default), or leave them out
// (0). Built, a run's listeners option can still keep them quiet.
#ifndef D_CFG_TEST_LISTENERS
    #define D_CFG_TEST_LISTENERS 1
#endif  // D_CFG_TEST_LISTENERS

#if ( (D_CFG_NORM(D_CFG_TEST_LISTENERS) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_LISTENERS) > 1) )
    #error "D_CFG_TEST_LISTENERS must be 0 or 1"
#endif

// D_CFG_TEST_HOOKS
//   brief: build the setup and teardown hooks (1, the default), or leave
// them out (0): a spec's hooks are then never called.
#ifndef D_CFG_TEST_HOOKS
    #define D_CFG_TEST_HOOKS 1
#endif  // D_CFG_TEST_HOOKS

#if ( (D_CFG_NORM(D_CFG_TEST_HOOKS) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_HOOKS) > 1) )
    #error "D_CFG_TEST_HOOKS must be 0 or 1"
#endif

// D_CFG_TEST_HOOK_FAILURE
//   brief: what a failed setup does to the tests it guards. Default 0, skip:
// they are reported skipped, naming the hook; 1, fail: they fail; 2, stop:
// the run ends.
#ifndef D_CFG_TEST_HOOK_FAILURE
    #define D_CFG_TEST_HOOK_FAILURE 0
#endif  // D_CFG_TEST_HOOK_FAILURE

#if ( (D_CFG_NORM(D_CFG_TEST_HOOK_FAILURE) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_HOOK_FAILURE) > 2) )
    #error "D_CFG_TEST_HOOK_FAILURE must be 0 skip, 1 fail or 2 stop"
#endif

// D_CFG_TEST_PAUSED_TESTS
//   brief: how a paused run reports the tests it reaches. Default 0, report:
// each is skipped, "paused"; 1, omit: they are left out.
#ifndef D_CFG_TEST_PAUSED_TESTS
    #define D_CFG_TEST_PAUSED_TESTS 0
#endif  // D_CFG_TEST_PAUSED_TESTS

#if ( (D_CFG_NORM(D_CFG_TEST_PAUSED_TESTS) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_PAUSED_TESTS) > 1) )
    #error "D_CFG_TEST_PAUSED_TESTS must be 0 report or 1 omit"
#endif

// D_CFG_TEST_ARRAY_DIFFS
//   brief: how many differing elements a failed arrays-equal check lists.
// Default 1; 1 to 64.
#ifndef D_CFG_TEST_ARRAY_DIFFS
    #define D_CFG_TEST_ARRAY_DIFFS 1
#endif  // D_CFG_TEST_ARRAY_DIFFS

#if ( (D_CFG_NORM(D_CFG_TEST_ARRAY_DIFFS) < 1) ||                             \
      (D_CFG_NORM(D_CFG_TEST_ARRAY_DIFFS) > 64) )
    #error "D_CFG_TEST_ARRAY_DIFFS must be 1 to 64"
#endif

// D_CFG_TEST_BREAK
//   brief: whether a failing check stops the program in a debugger. Default
// 0, never; 1, when a debugger is attached; 2, always, which without a
// debugger ends the program with SIGTRAP (on POSIX, a core to read later).
// Only a check a test makes stops it, not a failure the runner counts.
#ifndef D_CFG_TEST_BREAK
    #define D_CFG_TEST_BREAK 0
#endif  // D_CFG_TEST_BREAK

#if ( (D_CFG_NORM(D_CFG_TEST_BREAK) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_BREAK) > 2) )
    #error "D_CFG_TEST_BREAK must be 0 never, 1 attached or 2 always"
#endif

// D_CFG_TEST_KEEP_TEMP
//   brief: what becomes of a test's temporary directory (d_test_temp_dir)
// when the test ends. Default 0, never kept: it is removed with all in it;
// 1, kept when the test failed; 2, always kept. A kept one is named in a
// note on its test.
#ifndef D_CFG_TEST_KEEP_TEMP
    #define D_CFG_TEST_KEEP_TEMP 0
#endif  // D_CFG_TEST_KEEP_TEMP

#if ( (D_CFG_NORM(D_CFG_TEST_KEEP_TEMP) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_KEEP_TEMP) > 2) )
    #error "D_CFG_TEST_KEEP_TEMP must be 0 never, 1 failed or 2 always"
#endif

// D_CFG_TEST_THROWS_UNCHECKED
//   brief: what the C++ face's exception checks (test_throws.hpp) do in a
// build without exceptions, where they cannot run their expression. Default
// 0: each notes that it was not checked and counts no check; 1: each is a
// failed check, so a suite that must check them cannot pass unchecked.
#ifndef D_CFG_TEST_THROWS_UNCHECKED
    #define D_CFG_TEST_THROWS_UNCHECKED 0
#endif  // D_CFG_TEST_THROWS_UNCHECKED

#if ( (D_CFG_NORM(D_CFG_TEST_THROWS_UNCHECKED) < 0) ||                        \
      (D_CFG_NORM(D_CFG_TEST_THROWS_UNCHECKED) > 1) )
    #error "D_CFG_TEST_THROWS_UNCHECKED must be 0 (a note) or 1 (a failure)"
#endif

// D_CFG_TEST_ENDINGS_UNCHECKED
//   brief: what an ending check (D_TEST_EXPECT_EXIT, D_TEST_EXPECT_SIGNAL)
// does where fork does not exist, so its expression cannot be run in a child
// process. Default 0: it notes that it was not checked and counts no check;
// 1: it is a failed check.
#ifndef D_CFG_TEST_ENDINGS_UNCHECKED
    #define D_CFG_TEST_ENDINGS_UNCHECKED 0
#endif  // D_CFG_TEST_ENDINGS_UNCHECKED

#if ( (D_CFG_NORM(D_CFG_TEST_ENDINGS_UNCHECKED) < 0) ||                       \
      (D_CFG_NORM(D_CFG_TEST_ENDINGS_UNCHECKED) > 1) )
    #error "D_CFG_TEST_ENDINGS_UNCHECKED must be 0 (a note) or 1 (a failure)"
#endif

// D_CFG_TEST_LEAK_CHECK
//   brief: whether each test is checked for memory it leaked, where the run
// has a leak checker: valgrind's memcheck, or LeakSanitizer (-fsanitize=
// address or leak). Default 0, off; 1, on. A test that leaked fails.
#ifndef D_CFG_TEST_LEAK_CHECK
    #define D_CFG_TEST_LEAK_CHECK 0
#endif  // D_CFG_TEST_LEAK_CHECK

#if ( (D_CFG_NORM(D_CFG_TEST_LEAK_CHECK) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_LEAK_CHECK) > 1) )
    #error "D_CFG_TEST_LEAK_CHECK must be 0 (off) or 1 (on)"
#endif

// D_CFG_TEST_SHUFFLE
//   brief: whether a spec run takes its modules, blocks and tests in a
// shuffled order (test_suite.h, 3.15), saying the seed as it starts.
// Default 0, as they are written; 1, shuffled.
#ifndef D_CFG_TEST_SHUFFLE
    #define D_CFG_TEST_SHUFFLE 0
#endif  // D_CFG_TEST_SHUFFLE

#if ( (D_CFG_NORM(D_CFG_TEST_SHUFFLE) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_SHUFFLE) > 1) )
    #error "D_CFG_TEST_SHUFFLE must be 0 (as written) or 1 (shuffled)"
#endif

// D_CFG_TEST_SEED
//   brief: the seed a shuffled run takes, so a build can pin one order.
// Default 0, a seed from the clock, from 1 to 99999; else 1 to 4294967295.
#ifndef D_CFG_TEST_SEED
    #define D_CFG_TEST_SEED 0
#endif  // D_CFG_TEST_SEED

#if ( (D_CFG_NORM(D_CFG_TEST_SEED) < 0) ||                                    \
      (D_CFG_NORM(D_CFG_TEST_SEED) > 4294967295) )
    #error "D_CFG_TEST_SEED must be 0 (the clock's) to 4294967295"
#endif

// D_CFG_TEST_FAILED_FIRST
//   brief: whether a run with a state file runs the tests that failed last
// time first (test_suite.h, 3.16). Default 0, in the run's own order; 1,
// failures first.
#ifndef D_CFG_TEST_FAILED_FIRST
    #define D_CFG_TEST_FAILED_FIRST 0
#endif  // D_CFG_TEST_FAILED_FIRST

#if ( (D_CFG_NORM(D_CFG_TEST_FAILED_FIRST) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_FAILED_FIRST) > 1) )
    #error "D_CFG_TEST_FAILED_FIRST must be 0 (the run's order) or 1 (first)"
#endif

// D_CFG_TEST_REGISTER
//   brief: how D_TEST registers a test (test_register.h): 0 not at all, 1 by
// section, 2 by constructor, 3 (the default) by section where the toolchain
// has a form for one, else by constructor. C++ registers by a static
// object's constructor whatever is chosen but 0.
#ifndef D_CFG_TEST_REGISTER
    #define D_CFG_TEST_REGISTER 3
#endif  // D_CFG_TEST_REGISTER

#if ( (D_CFG_NORM(D_CFG_TEST_REGISTER) < 0) ||                                \
      (D_CFG_NORM(D_CFG_TEST_REGISTER) > 3) )
    #error "D_CFG_TEST_REGISTER must be 0 (none), 1, 2 or 3 (the best there is)"
#endif

// D_CFG_TEST_VALUE_WIDTH
//   brief: how much of a check's value is shown (test_compare.h): a longer
// one is cut around the place the two sides first differ. Default 72; 0
// shows a value whole; otherwise at least 12, so the marks of a cut fit.
#ifndef D_CFG_TEST_VALUE_WIDTH
    #define D_CFG_TEST_VALUE_WIDTH 72
#endif  // D_CFG_TEST_VALUE_WIDTH

#if ( (D_CFG_NORM(D_CFG_TEST_VALUE_WIDTH) != 0) &&                            \
      ( (D_CFG_NORM(D_CFG_TEST_VALUE_WIDTH) < 12) ||                          \
        (D_CFG_NORM(D_CFG_TEST_VALUE_WIDTH) > 65535) ) )
    #error "D_CFG_TEST_VALUE_WIDTH must be 0 (whole) or 12 to 65535"
#endif

// D_CFG_TEST_XPASS_FAILS
//   brief: whether a test expected to fail that passes fails the run
// (test_marks.h). Default 1; 0 lets it pass, with a note.
#ifndef D_CFG_TEST_XPASS_FAILS
    #define D_CFG_TEST_XPASS_FAILS 1
#endif  // D_CFG_TEST_XPASS_FAILS

#if ( (D_CFG_NORM(D_CFG_TEST_XPASS_FAILS) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_XPASS_FAILS) > 1) )
    #error "D_CFG_TEST_XPASS_FAILS must be 0 (passes) or 1 (fails)"
#endif

// D_CFG_TEST_ENABLED
//   brief: whether registered tests are built (test_register.h). Default
// 1; 0 makes every D_TEST and D_TEST_BESIDE a function whose body the
// compiler checks and never emits, with nothing registered and nothing of
// DTest's library called: a release build of code with tests beside it.
#ifndef D_CFG_TEST_ENABLED
    #define D_CFG_TEST_ENABLED 1
#endif  // D_CFG_TEST_ENABLED

#if ( (D_CFG_NORM(D_CFG_TEST_ENABLED) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_ENABLED) > 1) )
    #error "D_CFG_TEST_ENABLED must be 0 (none built) or 1 (built)"
#endif

// D_CFG_TEST_BESIDE
//   brief: when D_TEST_BESIDE, a test beside the code it tests, registers
// (test_register.h): 0 never; 1, the default, where the build defines
// D_TESTING to a value other than 0; 2 always. Where it does not, its body
// is checked and never emitted, as D_CFG_TEST_ENABLED 0 makes it.
#ifndef D_CFG_TEST_BESIDE
    #define D_CFG_TEST_BESIDE 1
#endif  // D_CFG_TEST_BESIDE

#if ( (D_CFG_NORM(D_CFG_TEST_BESIDE) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_BESIDE) > 2) )
    #error "D_CFG_TEST_BESIDE must be 0 (never), 1 (under D_TESTING) or 2"
#endif

// D_CFG_TEST_STATIC_DEFER
//   brief: when a false D_TEST_STATIC_REQUIRE fails (test_static.h): 0, the
// default, stops the build there; 1 fails the check as the test runs.
#ifndef D_CFG_TEST_STATIC_DEFER
    #define D_CFG_TEST_STATIC_DEFER 0
#endif  // D_CFG_TEST_STATIC_DEFER

#if ( (D_CFG_NORM(D_CFG_TEST_STATIC_DEFER) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_STATIC_DEFER) > 1) )
    #error "D_CFG_TEST_STATIC_DEFER must be 0 (the build) or 1 (the run)"
#endif

// D_CFG_TEST_EACH
//   brief: how a row run for each case of a table runs them (test_each.h):
// 1, the default, each case a test of its own, name[case]; 0 every case in
// one test, each failed check labelled with its case.
#ifndef D_CFG_TEST_EACH
    #define D_CFG_TEST_EACH 1
#endif  // D_CFG_TEST_EACH

#if ( (D_CFG_NORM(D_CFG_TEST_EACH) < 0) ||                                    \
      (D_CFG_NORM(D_CFG_TEST_EACH) > 1) )
    #error "D_CFG_TEST_EACH must be 0 (one test) or 1 (a test a case)"
#endif

// D_CFG_TEST_SNAPSHOT
//   brief: what a run does with a snapshot that is missing or differs
// (test_snapshot.h): 0, the default, fails the check; 1 writes a missing
// one; 2 writes NAME.new beside it, for review, and fails; 3 rewrites it
// and fails as updated.
#ifndef D_CFG_TEST_SNAPSHOT
    #define D_CFG_TEST_SNAPSHOT 0
#endif  // D_CFG_TEST_SNAPSHOT

#if ( (D_CFG_NORM(D_CFG_TEST_SNAPSHOT) < 0) ||                                \
      (D_CFG_NORM(D_CFG_TEST_SNAPSHOT) > 3) )
    #error "D_CFG_TEST_SNAPSHOT must be 0 (check), 1 (new), 2 or 3"
#endif

// D_CFG_TEST_SNAPSHOT_PATH
//   brief: the template a snapshot's path is made from (test_snapshot.h),
// a string: {dir}, {file}, {module}, {block}, {test} and {name} are
// replaced. Default beside the test's source, in a snapshots directory.
#ifndef D_CFG_TEST_SNAPSHOT_PATH
    #define D_CFG_TEST_SNAPSHOT_PATH                                           \
        "{dir}/snapshots/{module}.{block}.{name}.snap"
#endif  // D_CFG_TEST_SNAPSHOT_PATH

// D_CFG_TEST_SNAPSHOT_REDACT
//   brief: the rules a snapshot is redacted by (test_snapshot.h), a
// string, "PATTERN=REPLACEMENT" separated by ';' or newlines. Default "",
// none.
#ifndef D_CFG_TEST_SNAPSHOT_REDACT
    #define D_CFG_TEST_SNAPSHOT_REDACT ""
#endif  // D_CFG_TEST_SNAPSHOT_REDACT

// D_CFG_TEST_RETRIES
//   brief: how many more times a failing test is run (test_marks.h); one
// that then passes is flaky. Default 0, none; at most 100.
#ifndef D_CFG_TEST_RETRIES
    #define D_CFG_TEST_RETRIES 0
#endif  // D_CFG_TEST_RETRIES

#if ( (D_CFG_NORM(D_CFG_TEST_RETRIES) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_RETRIES) > 100) )
    #error "D_CFG_TEST_RETRIES must be 0 to 100"
#endif

// D_CFG_TEST_FLAKY_FAILS
//   brief: whether a flaky test, failing and then passing, fails the run.
// Default 0, it passes, said apart.
#ifndef D_CFG_TEST_FLAKY_FAILS
    #define D_CFG_TEST_FLAKY_FAILS 0
#endif  // D_CFG_TEST_FLAKY_FAILS

#if ( (D_CFG_NORM(D_CFG_TEST_FLAKY_FAILS) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_FLAKY_FAILS) > 1) )
    #error "D_CFG_TEST_FLAKY_FAILS must be 0 (passes) or 1 (fails)"
#endif

// D_CFG_TEST_QUARANTINE
//   brief: the tests whose failures do not fail the run, a string of
// patterns as a filter's (test_marks.h). Default "", none.
#ifndef D_CFG_TEST_QUARANTINE
    #define D_CFG_TEST_QUARANTINE ""
#endif  // D_CFG_TEST_QUARANTINE

// D_CFG_TEST_ASSUME
//   brief: the probes a run holds to hold before any is asked, a string of
// names separated by spaces or commas (test_probe.h). Default "", none.
#ifndef D_CFG_TEST_ASSUME
    #define D_CFG_TEST_ASSUME ""
#endif  // D_CFG_TEST_ASSUME

// D_CFG_TEST_DENY
//   brief: the probes a run holds not to hold, as D_CFG_TEST_ASSUME's; it
// wins where both name one (test_probe.h). Default "", none.
#ifndef D_CFG_TEST_DENY
    #define D_CFG_TEST_DENY ""
#endif  // D_CFG_TEST_DENY

// D_CFG_TEST_UNKNOWN_PROBE_FAILS
//   brief: whether a test that asks for a name no probe has, and neither
// list names, fails rather than being unsupported (test_probe.h). Default 0,
// unsupported.
#ifndef D_CFG_TEST_UNKNOWN_PROBE_FAILS
    #define D_CFG_TEST_UNKNOWN_PROBE_FAILS 0
#endif  // D_CFG_TEST_UNKNOWN_PROBE_FAILS

#if ( (D_CFG_NORM(D_CFG_TEST_UNKNOWN_PROBE_FAILS) < 0) ||                     \
      (D_CFG_NORM(D_CFG_TEST_UNKNOWN_PROBE_FAILS) > 1) )
    #error "D_CFG_TEST_UNKNOWN_PROBE_FAILS must be 0 (unsupported) or 1 (fails)"
#endif

// D_CFG_TEST_JOBS
//   brief: how many spec tests a run runs at a time (test_jobs.h): 1, the
// default, for one; 0 for as many as the machine has cores; at most 256.
#ifndef D_CFG_TEST_JOBS
    #define D_CFG_TEST_JOBS 1
#endif  // D_CFG_TEST_JOBS

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS) < 0) ||                                    \
      (D_CFG_NORM(D_CFG_TEST_JOBS) > 256) )
    #error "D_CFG_TEST_JOBS must be 0 (the machine's cores) to 256"
#endif

// D_CFG_TEST_JOBS_MODE
//   brief: how a run's jobs run (test_jobs.h): 0 the default, a pool of
// worker processes where the platform can fork; 1 a pool of worker
// processes; 2 a child process for each test; 3 threads.
#ifndef D_CFG_TEST_JOBS_MODE
    #define D_CFG_TEST_JOBS_MODE 0
#endif  // D_CFG_TEST_JOBS_MODE

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS_MODE) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_JOBS_MODE) > 3) )
    #error "D_CFG_TEST_JOBS_MODE must be 0 (auto), 1 (pool), 2 (child) or 3"
#endif

// D_CFG_TEST_JOBS_REPORT
//   brief: how a run's jobs are told (test_jobs.h): 0, the default, in the
// run's order; 1 as they end.
#ifndef D_CFG_TEST_JOBS_REPORT
    #define D_CFG_TEST_JOBS_REPORT 0
#endif  // D_CFG_TEST_JOBS_REPORT

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS_REPORT) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_JOBS_REPORT) > 1) )
    #error "D_CFG_TEST_JOBS_REPORT must be 0 (ordered) or 1 (ended)"
#endif

// D_CFG_TEST_JOBS_ORDER
//   brief: the order a run's jobs are handed out in, within a block
// (test_jobs.h): 0, the default, the longest first by the state file's last
// times; 1 the run's order.
#ifndef D_CFG_TEST_JOBS_ORDER
    #define D_CFG_TEST_JOBS_ORDER 0
#endif  // D_CFG_TEST_JOBS_ORDER

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS_ORDER) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_JOBS_ORDER) > 1) )
    #error "D_CFG_TEST_JOBS_ORDER must be 0 (longest) or 1 (run)"
#endif

// D_CFG_TEST_JOBS_PROCESSES
//   brief: build worker processes for a run's jobs (1, the default), or
// leave them out (0). Built where fork exists, and on Windows, where a
// worker is the program run again.
#ifndef D_CFG_TEST_JOBS_PROCESSES
    #define D_CFG_TEST_JOBS_PROCESSES 1
#endif  // D_CFG_TEST_JOBS_PROCESSES

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS_PROCESSES) < 0) ||                          \
      (D_CFG_NORM(D_CFG_TEST_JOBS_PROCESSES) > 1) )
    #error "D_CFG_TEST_JOBS_PROCESSES must be 0 or 1"
#endif

// D_CFG_TEST_JOBS_THREADS
//   brief: build worker threads for a run's jobs (1), or leave them out (0,
// the default). They need c/sync's threads, as the watchdog does, and a
// compiler that keeps a variable each thread's own (D_THREAD_LOCAL).
#ifndef D_CFG_TEST_JOBS_THREADS
    #define D_CFG_TEST_JOBS_THREADS 0
#endif  // D_CFG_TEST_JOBS_THREADS

#if ( (D_CFG_NORM(D_CFG_TEST_JOBS_THREADS) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_JOBS_THREADS) > 1) )
    #error "D_CFG_TEST_JOBS_THREADS must be 0 or 1"
#endif

// D_CFG_TEST_FAKE_HISTORY
//   brief: the calls a fake's argument and result histories keep
// (test_fake.h). Default 50; 1 to 65536. Set once for every source.
#ifndef D_CFG_TEST_FAKE_HISTORY
    #define D_CFG_TEST_FAKE_HISTORY 50
#endif  // D_CFG_TEST_FAKE_HISTORY

#if ( (D_CFG_NORM(D_CFG_TEST_FAKE_HISTORY) < 1) ||                            \
      (D_CFG_NORM(D_CFG_TEST_FAKE_HISTORY) > 65536) )
    #error "D_CFG_TEST_FAKE_HISTORY must be 1 to 65536"
#endif

// D_CFG_TEST_FAKE_CALL_HISTORY
//   brief: the calls the order of calls across the fakes keeps
// (test_fake.h). Default 50; 1 to 65536.
#ifndef D_CFG_TEST_FAKE_CALL_HISTORY
    #define D_CFG_TEST_FAKE_CALL_HISTORY 50
#endif  // D_CFG_TEST_FAKE_CALL_HISTORY

#if ( (D_CFG_NORM(D_CFG_TEST_FAKE_CALL_HISTORY) < 1) ||                       \
      (D_CFG_NORM(D_CFG_TEST_FAKE_CALL_HISTORY) > 65536) )
    #error "D_CFG_TEST_FAKE_CALL_HISTORY must be 1 to 65536"
#endif

// D_CFG_TEST_FAKE_RESET
//   brief: whether the runners reset every fake before each test
// (test_fake.h). Default 1; 0 leaves the resets to the tests.
#ifndef D_CFG_TEST_FAKE_RESET
    #define D_CFG_TEST_FAKE_RESET 1
#endif  // D_CFG_TEST_FAKE_RESET

#if ( (D_CFG_NORM(D_CFG_TEST_FAKE_RESET) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_FAKE_RESET) > 1) )
    #error "D_CFG_TEST_FAKE_RESET must be 0 or 1"
#endif

// D_CFG_TEST_PROGRESS
//   brief: what a run shows while it runs (test_suite.h, the developer
// loop): 0 nothing until its report (the default); 1 a mark as each test
// ends, then the report.
#ifndef D_CFG_TEST_PROGRESS
    #define D_CFG_TEST_PROGRESS 0
#endif  // D_CFG_TEST_PROGRESS

#if ( (D_CFG_NORM(D_CFG_TEST_PROGRESS) < 0) ||                                \
      (D_CFG_NORM(D_CFG_TEST_PROGRESS) > 1) )
    #error "D_CFG_TEST_PROGRESS must be 0 (none) or 1 (dots)"
#endif

// D_CFG_TEST_DURATIONS
//   brief: how many of the slowest tests a run lists after its report; a run
// that lists any times its tests. Default 0, none; at most 1000.
#ifndef D_CFG_TEST_DURATIONS
    #define D_CFG_TEST_DURATIONS 0
#endif  // D_CFG_TEST_DURATIONS

#if ( (D_CFG_NORM(D_CFG_TEST_DURATIONS) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_DURATIONS) > 1000) )
    #error "D_CFG_TEST_DURATIONS must be 0 to 1000"
#endif

// D_CFG_TEST_FOCUS_FAILS
//   brief: whether focus is forbidden, as CI would have it: a run with a test
// tagged focus then runs every test and fails. Default 0, a focused run
// leaves the rest out and says how many.
#ifndef D_CFG_TEST_FOCUS_FAILS
    #define D_CFG_TEST_FOCUS_FAILS 0
#endif  // D_CFG_TEST_FOCUS_FAILS

#if ( (D_CFG_NORM(D_CFG_TEST_FOCUS_FAILS) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_FOCUS_FAILS) > 1) )
    #error "D_CFG_TEST_FOCUS_FAILS must be 0 (honoured) or 1 (forbidden)"
#endif

// D_CFG_TEST_WATCH
//   brief: whether a run, once reported, waits for a change and runs again,
// the tests that failed first. Default 0, it ends.
#ifndef D_CFG_TEST_WATCH
    #define D_CFG_TEST_WATCH 0
#endif  // D_CFG_TEST_WATCH

#if ( (D_CFG_NORM(D_CFG_TEST_WATCH) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_WATCH) > 1) )
    #error "D_CFG_TEST_WATCH must be 0 or 1"
#endif

// D_CFG_TEST_WATCH_PATHS
//   brief: the files and directories a watch looks at, separated by commas.
// Default "", the program's own file.
#ifndef D_CFG_TEST_WATCH_PATHS
    #define D_CFG_TEST_WATCH_PATHS ""
#endif  // D_CFG_TEST_WATCH_PATHS

// D_CFG_TEST_WATCH_RUN
//   brief: a command a watch runs after a change and before the program runs
// again, say the build. Default "", none.
#ifndef D_CFG_TEST_WATCH_RUN
    #define D_CFG_TEST_WATCH_RUN ""
#endif  // D_CFG_TEST_WATCH_RUN

// D_CFG_TEST_WATCH_INTERVAL
//   brief: how often a watch looks, in milliseconds. Default 500; 10 to
// 60000.
#ifndef D_CFG_TEST_WATCH_INTERVAL
    #define D_CFG_TEST_WATCH_INTERVAL 500
#endif  // D_CFG_TEST_WATCH_INTERVAL

#if ( (D_CFG_NORM(D_CFG_TEST_WATCH_INTERVAL) < 10) ||                         \
      (D_CFG_NORM(D_CFG_TEST_WATCH_INTERVAL) > 60000) )
    #error "D_CFG_TEST_WATCH_INTERVAL must be 10 to 60000"
#endif

// D_CFG_TEST_SHARD
//   brief: the share of the tests a run takes when it is split across
// machines, K/N, the Kth of N from 1 (test_suite.h, 3.18). Default "", the
// whole run.
#ifndef D_CFG_TEST_SHARD
    #define D_CFG_TEST_SHARD ""
#endif  // D_CFG_TEST_SHARD

// D_CFG_TEST_SHARD_BY
//   brief: how a shard takes its tests: 0 by each path's hash (the default),
// 1 dealt in turn in the order they are written, 2 by the state file's
// times.
#ifndef D_CFG_TEST_SHARD_BY
    #define D_CFG_TEST_SHARD_BY 0
#endif  // D_CFG_TEST_SHARD_BY

#if ( (D_CFG_NORM(D_CFG_TEST_SHARD_BY) < 0) ||                                \
      (D_CFG_NORM(D_CFG_TEST_SHARD_BY) > 2) )
    #error "D_CFG_TEST_SHARD_BY must be 0 (hash), 1 (order) or 2 (time)"
#endif

// D_CFG_TEST_SHARD_ENV
//   brief: a run that names no shard takes Bazel's, TEST_TOTAL_SHARDS and
// TEST_SHARD_INDEX, and touches TEST_SHARD_STATUS_FILE (1, the default), or
// leaves them alone (0).
#ifndef D_CFG_TEST_SHARD_ENV
    #define D_CFG_TEST_SHARD_ENV 1
#endif  // D_CFG_TEST_SHARD_ENV

#if ( (D_CFG_NORM(D_CFG_TEST_SHARD_ENV) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_SHARD_ENV) > 1) )
    #error "D_CFG_TEST_SHARD_ENV must be 0 or 1"
#endif

// D_CFG_TEST_LIST_FORMAT
//   brief: how a list (--list) is written: 0 a path a line (the default), 1
// one JSON document, a test a line.
#ifndef D_CFG_TEST_LIST_FORMAT
    #define D_CFG_TEST_LIST_FORMAT 0
#endif  // D_CFG_TEST_LIST_FORMAT

#if ( (D_CFG_NORM(D_CFG_TEST_LIST_FORMAT) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_LIST_FORMAT) > 1) )
    #error "D_CFG_TEST_LIST_FORMAT must be 0 (text) or 1 (json)"
#endif

// D_CFG_TEST_TYPE_NAMES
//   brief: a typed test's cases (cpp/test_each.hpp) named for their types,
// name[int] (1, the default), or by their index, name[0] (0).
#ifndef D_CFG_TEST_TYPE_NAMES
    #define D_CFG_TEST_TYPE_NAMES 1
#endif  // D_CFG_TEST_TYPE_NAMES

#if ( (D_CFG_NORM(D_CFG_TEST_TYPE_NAMES) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_TYPE_NAMES) > 1) )
    #error "D_CFG_TEST_TYPE_NAMES must be 0 or 1"
#endif

// D_CFG_TEST_CLOCK_STEP_US
//   brief: how far a test's clock (test_clock.h) moves at each reading, in
// microseconds: 0 (the default) for none, so it stays frozen between moves;
// at most an hour.
#ifndef D_CFG_TEST_CLOCK_STEP_US
    #define D_CFG_TEST_CLOCK_STEP_US 0
#endif  // D_CFG_TEST_CLOCK_STEP_US

#if ( (D_CFG_NORM(D_CFG_TEST_CLOCK_STEP_US) < 0) ||                           \
      (D_CFG_NORM(D_CFG_TEST_CLOCK_STEP_US) > 3600000000) )
    #error "D_CFG_TEST_CLOCK_STEP_US must be 0 to 3600000000"
#endif

// D_CFG_TEST_CLOCK_RATE
//   brief: how fast a test's clock runs by itself, in thousandths of real
// time: 0 (the default) frozen, 1000 real time, 2000 twice as fast; at most
// a thousand times.
#ifndef D_CFG_TEST_CLOCK_RATE
    #define D_CFG_TEST_CLOCK_RATE 0
#endif  // D_CFG_TEST_CLOCK_RATE

#if ( (D_CFG_NORM(D_CFG_TEST_CLOCK_RATE) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_CLOCK_RATE) > 1000000) )
    #error "D_CFG_TEST_CLOCK_RATE must be 0 to 1000000"
#endif

// D_CFG_TEST_CLOCK_SCOPE
//   brief: whose clock a test's is: 0 (the default) its thread's, 1 the whole
// process's, which runs the test alone under jobs.
#ifndef D_CFG_TEST_CLOCK_SCOPE
    #define D_CFG_TEST_CLOCK_SCOPE 0
#endif  // D_CFG_TEST_CLOCK_SCOPE

#if ( (D_CFG_NORM(D_CFG_TEST_CLOCK_SCOPE) < 0) ||                             \
      (D_CFG_NORM(D_CFG_TEST_CLOCK_SCOPE) > 1) )
    #error "D_CFG_TEST_CLOCK_SCOPE must be 0 (the thread's) or 1 (the process's)"
#endif

// D_CFG_TEST_CHILD
//   knob: how a test's child process starts, the option child's default
// (test_child.h): 0 a fork of the run (D_TEST_CHILD_FORK), 1 the program run
// again for its test (D_TEST_CHILD_EXEC). Windows always runs it again.
#ifndef D_CFG_TEST_CHILD
    #define D_CFG_TEST_CHILD 0
#endif  // D_CFG_TEST_CHILD

#if ( (D_CFG_NORM(D_CFG_TEST_CHILD) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_CHILD) > 1) )
    #error "D_CFG_TEST_CHILD must be 0 (a fork) or 1 (the program run again)"
#endif

// D_CFG_TEST_MOCK_CALLS
//   knob: what an uninteresting call to a mock does, the option mock_calls'
// default (test_mock.h): 0 it is noted on the test (D_TEST_MOCK_CALLS_NOTE),
// 1 it is allowed quietly (_ALLOW), 2 it fails the test (_FAIL).
#ifndef D_CFG_TEST_MOCK_CALLS
    #define D_CFG_TEST_MOCK_CALLS 0
#endif  // D_CFG_TEST_MOCK_CALLS

#if ( (D_CFG_NORM(D_CFG_TEST_MOCK_CALLS) < 0) ||                              \
      (D_CFG_NORM(D_CFG_TEST_MOCK_CALLS) > 2) )
    #error "D_CFG_TEST_MOCK_CALLS must be 0 (note), 1 (allow) or 2 (fail)"
#endif

// D_CFG_TEST_TRANSCRIPT_SHELL
//   knob: the shell a transcript's commands run in, the option
// transcript_shell's default (test_transcript.h), a string: "" (the
// default) for sh where the system has one, else cmd; or a shell's command,
// such as "bash" or "C:\\msys64\\usr\\bin\\sh.exe", which a script for sh is
// given unless its program is cmd.
#ifndef D_CFG_TEST_TRANSCRIPT_SHELL
    #define D_CFG_TEST_TRANSCRIPT_SHELL ""
#endif  // D_CFG_TEST_TRANSCRIPT_SHELL

// D_CFG_TEST_FAULT_MAX
//   brief: how many faults one test may arm (test_fault.h): 16 by default,
// 1 to 256; an arm past it is refused.
#ifndef D_CFG_TEST_FAULT_MAX
    #define D_CFG_TEST_FAULT_MAX 16
#endif  // D_CFG_TEST_FAULT_MAX

#if ( (D_CFG_NORM(D_CFG_TEST_FAULT_MAX) < 1) ||                               \
      (D_CFG_NORM(D_CFG_TEST_FAULT_MAX) > 256) )
    #error "D_CFG_TEST_FAULT_MAX must be 1 to 256"
#endif

// D_CFG_TEST_POLL_MS
//   brief: how long D_TEST_*_EVENTUALLY waits between two looks
// (test_kit.h), in milliseconds. Default 10; 1 to 60000.
#ifndef D_CFG_TEST_POLL_MS
    #define D_CFG_TEST_POLL_MS 10
#endif  // D_CFG_TEST_POLL_MS

#if ( (D_CFG_NORM(D_CFG_TEST_POLL_MS) < 1) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_POLL_MS) > 60000) )
    #error "D_CFG_TEST_POLL_MS must be 1 to 60000"
#endif

// D_CFG_TEST_MACHINE
//   brief: compile the test djin, the run's settings as option_env rows (1),
// or leave it out (0, the default). Opt-in: it pulls in c/option/option_env.h,
// which needs a 64-bit integer, and a program that does not run DTest as a
// machine has no use for it.
#ifndef D_CFG_TEST_MACHINE
    #define D_CFG_TEST_MACHINE 0
#endif  // D_CFG_TEST_MACHINE

#if ( (D_CFG_NORM(D_CFG_TEST_MACHINE) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_MACHINE) > 1) )
    #error "D_CFG_TEST_MACHINE must be 0 or 1"
#endif

// D_INTERNAL_TEST_SUITE_SHOW
//   brief: the resolved detail.
#define D_INTERNAL_TEST_SUITE_SHOW            D_CFG_NORM(D_CFG_TEST_SHOW)

// D_INTERNAL_TEST_SUITE_TABLE
//   brief: the resolved table switch.
#define D_INTERNAL_TEST_SUITE_TABLE           D_CFG_NORM(D_CFG_TEST_TABLE)

// D_INTERNAL_TEST_SUITE_OUTPUT_STREAM
//   brief: the resolved console stream.
#define D_INTERNAL_TEST_SUITE_OUTPUT_STREAM                                    \
    D_CFG_NORM(D_CFG_TEST_OUTPUT_STREAM)

// D_INTERNAL_TEST_SUITE_COLOR
//   brief: the resolved colour.
#define D_INTERNAL_TEST_SUITE_COLOR           D_CFG_NORM(D_CFG_TEST_COLOR)

// D_INTERNAL_TEST_SUITE_TIMING
//   brief: the resolved timing switch.
#define D_INTERNAL_TEST_SUITE_TIMING          D_CFG_NORM(D_CFG_TEST_TIMING)

// D_INTERNAL_TEST_SUITE_TIME_UNIT
//   brief: the resolved time unit.
#define D_INTERNAL_TEST_SUITE_TIME_UNIT       D_CFG_NORM(D_CFG_TEST_TIME_UNIT)

// D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE
//   brief: the resolved stopping switch.
#define D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE                                  \
    D_CFG_NORM(D_CFG_TEST_STOP_ON_FAILURE)

// D_INTERNAL_TEST_SUITE_MAX_FAILURES
//   brief: the resolved failure limit; 0 for none.
#define D_INTERNAL_TEST_SUITE_MAX_FAILURES                                     \
    D_CFG_NORM(D_CFG_TEST_MAX_FAILURES)

// D_INTERNAL_TEST_SUITE_REPEAT
//   brief: the resolved number of runs.
#define D_INTERNAL_TEST_SUITE_REPEAT          D_CFG_NORM(D_CFG_TEST_REPEAT)

// D_INTERNAL_TEST_SUITE_REPEAT_UNTIL
//   brief: the resolved repeat policy.
#define D_INTERNAL_TEST_SUITE_REPEAT_UNTIL                                     \
    D_CFG_NORM(D_CFG_TEST_REPEAT_UNTIL)

// D_INTERNAL_TEST_SUITE_UPDATE
//   brief: the resolved update switch.
#define D_INTERNAL_TEST_SUITE_UPDATE          D_CFG_NORM(D_CFG_TEST_UPDATE)

// D_INTERNAL_TEST_SUITE_TIMEOUT_MS
//   brief: the resolved time limit; 0 for none.
#define D_INTERNAL_TEST_SUITE_TIMEOUT_MS                                       \
    D_CFG_NORM(D_CFG_TEST_TIMEOUT_MS)

// D_INTERNAL_TEST_SUITE_TIMEOUT_MODE
//   brief: the resolved time limit's mode.
#define D_INTERNAL_TEST_SUITE_TIMEOUT_MODE                                     \
    D_CFG_NORM(D_CFG_TEST_TIMEOUT_MODE)

// D_INTERNAL_TEST_SUITE_WATCHDOG
//   brief: whether the watchdog is built.
#define D_INTERNAL_TEST_SUITE_WATCHDOG                                         \
    D_CFG_NORM(D_CFG_TEST_TIMEOUT_WATCHDOG)

// D_INTERNAL_TEST_SUITE_ISOLATE
//   brief: whether isolation is asked for; test_suite.h builds it everywhere,
// a child being a fork or the program run again.
#define D_INTERNAL_TEST_SUITE_ISOLATE         D_CFG_NORM(D_CFG_TEST_ISOLATE)

// D_INTERNAL_TEST_SUITE_LISTENERS
//   brief: whether listeners are built.
#define D_INTERNAL_TEST_SUITE_LISTENERS       D_CFG_NORM(D_CFG_TEST_LISTENERS)

// D_INTERNAL_TEST_SUITE_HOOKS
//   brief: whether hooks are built.
#define D_INTERNAL_TEST_SUITE_HOOKS           D_CFG_NORM(D_CFG_TEST_HOOKS)

// D_INTERNAL_TEST_SUITE_HOOK_FAILURE
//   brief: the resolved failed-setup policy.
#define D_INTERNAL_TEST_SUITE_HOOK_FAILURE                                     \
    D_CFG_NORM(D_CFG_TEST_HOOK_FAILURE)

// D_INTERNAL_TEST_SUITE_PAUSED_TESTS
//   brief: the resolved report of a paused run's tests.
#define D_INTERNAL_TEST_SUITE_PAUSED_TESTS                                     \
    D_CFG_NORM(D_CFG_TEST_PAUSED_TESTS)

// D_INTERNAL_TEST_SUITE_ARRAY_DIFFS
//   brief: the resolved number of differences an arrays-equal failure lists.
#define D_INTERNAL_TEST_SUITE_ARRAY_DIFFS                                      \
    D_CFG_NORM(D_CFG_TEST_ARRAY_DIFFS)

// D_INTERNAL_TEST_SUITE_BREAK
//   brief: the resolved debugger stop.
#define D_INTERNAL_TEST_SUITE_BREAK           D_CFG_NORM(D_CFG_TEST_BREAK)

// D_INTERNAL_TEST_SUITE_KEEP_TEMP
//   brief: the resolved fate of a test's temporary directory.
#define D_INTERNAL_TEST_SUITE_KEEP_TEMP       D_CFG_NORM(D_CFG_TEST_KEEP_TEMP)

// D_INTERNAL_TEST_SUITE_THROWS_UNCHECKED
//   brief: the resolved answer of an exception check that cannot run.
#define D_INTERNAL_TEST_SUITE_THROWS_UNCHECKED                                 \
    D_CFG_NORM(D_CFG_TEST_THROWS_UNCHECKED)

// D_INTERNAL_TEST_SUITE_ENDINGS_UNCHECKED
//   brief: the resolved answer of an ending check that cannot run.
#define D_INTERNAL_TEST_SUITE_ENDINGS_UNCHECKED                                \
    D_CFG_NORM(D_CFG_TEST_ENDINGS_UNCHECKED)

// D_INTERNAL_TEST_SUITE_LEAK_CHECK
//   brief: the resolved leak check.
#define D_INTERNAL_TEST_SUITE_LEAK_CHECK      D_CFG_NORM(D_CFG_TEST_LEAK_CHECK)

// D_INTERNAL_TEST_SUITE_SHUFFLE
//   brief: the resolved shuffle.
#define D_INTERNAL_TEST_SUITE_SHUFFLE         D_CFG_NORM(D_CFG_TEST_SHUFFLE)

// D_INTERNAL_TEST_SUITE_SEED
//   brief: the resolved seed; 0 for the clock's.
#define D_INTERNAL_TEST_SUITE_SEED            D_CFG_NORM(D_CFG_TEST_SEED)

// D_INTERNAL_TEST_SUITE_FAILED_FIRST
//   brief: the resolved failed-first order.
#define D_INTERNAL_TEST_SUITE_FAILED_FIRST                                     \
    D_CFG_NORM(D_CFG_TEST_FAILED_FIRST)

// D_INTERNAL_TEST_SUITE_REGISTER
//   brief: the resolved registration knob, before test_register.h fits it to
// the toolchain.
#define D_INTERNAL_TEST_SUITE_REGISTER  D_CFG_NORM(D_CFG_TEST_REGISTER)

// D_INTERNAL_TEST_SUITE_VALUE_WIDTH
//   brief: the resolved value width; 0 for a value whole.
#define D_INTERNAL_TEST_SUITE_VALUE_WIDTH                                      \
    D_CFG_NORM(D_CFG_TEST_VALUE_WIDTH)

// D_INTERNAL_TEST_SUITE_XPASS_FAILS
//   brief: the resolved verdict on an unexpected pass.
#define D_INTERNAL_TEST_SUITE_XPASS_FAILS                                      \
    D_CFG_NORM(D_CFG_TEST_XPASS_FAILS)

// D_INTERNAL_TEST_SUITE_ENABLED
//   brief: the resolved switch for registered tests.
#define D_INTERNAL_TEST_SUITE_ENABLED         D_CFG_NORM(D_CFG_TEST_ENABLED)

// D_INTERNAL_TEST_SUITE_BESIDE
//   brief: the resolved rule for tests beside the code.
#define D_INTERNAL_TEST_SUITE_BESIDE          D_CFG_NORM(D_CFG_TEST_BESIDE)

// D_INTERNAL_TEST_SUITE_STATIC_DEFER
//   brief: the resolved deferral of static checks.
#define D_INTERNAL_TEST_SUITE_STATIC_DEFER                                     \
    D_CFG_NORM(D_CFG_TEST_STATIC_DEFER)

// D_INTERNAL_TEST_SUITE_EACH
//   brief: the resolved way a row's cases run.
#define D_INTERNAL_TEST_SUITE_EACH            D_CFG_NORM(D_CFG_TEST_EACH)

// D_INTERNAL_TEST_SUITE_SNAPSHOT
//   brief: the resolved snapshot mode.
#define D_INTERNAL_TEST_SUITE_SNAPSHOT        D_CFG_NORM(D_CFG_TEST_SNAPSHOT)

// D_INTERNAL_TEST_SUITE_RETRIES
//   brief: the resolved count of retries.
#define D_INTERNAL_TEST_SUITE_RETRIES         D_CFG_NORM(D_CFG_TEST_RETRIES)

// D_INTERNAL_TEST_SUITE_FLAKY_FAILS
//   brief: the resolved verdict on a flaky test.
#define D_INTERNAL_TEST_SUITE_FLAKY_FAILS                                      \
    D_CFG_NORM(D_CFG_TEST_FLAKY_FAILS)

// D_INTERNAL_TEST_SUITE_FAKE_RESET
//   brief: the resolved choice of the runners' reset of the fakes.
#define D_INTERNAL_TEST_SUITE_FAKE_RESET      D_CFG_NORM(D_CFG_TEST_FAKE_RESET)

// D_INTERNAL_TEST_SUITE_UNKNOWN_PROBE_FAILS
//   brief: the resolved verdict on a test that asks for an unknown probe.
#define D_INTERNAL_TEST_SUITE_UNKNOWN_PROBE_FAILS                              \
    D_CFG_NORM(D_CFG_TEST_UNKNOWN_PROBE_FAILS)

// D_INTERNAL_TEST_SUITE_JOBS
//   brief: the resolved count of jobs; 0 for the machine's cores.
#define D_INTERNAL_TEST_SUITE_JOBS            D_CFG_NORM(D_CFG_TEST_JOBS)

// D_INTERNAL_TEST_SUITE_JOBS_MODE
//   brief: the resolved mode of a run's jobs.
#define D_INTERNAL_TEST_SUITE_JOBS_MODE       D_CFG_NORM(D_CFG_TEST_JOBS_MODE)

// D_INTERNAL_TEST_SUITE_JOBS_REPORT
//   brief: the resolved way a run's jobs are told.
#define D_INTERNAL_TEST_SUITE_JOBS_REPORT                                      \
    D_CFG_NORM(D_CFG_TEST_JOBS_REPORT)

// D_INTERNAL_TEST_SUITE_JOBS_ORDER
//   brief: the resolved hand-out order of a run's jobs.
#define D_INTERNAL_TEST_SUITE_JOBS_ORDER      D_CFG_NORM(D_CFG_TEST_JOBS_ORDER)

// D_INTERNAL_TEST_SUITE_JOBS_PROCESSES
//   brief: whether worker processes are asked for; test_suite.h builds them
// where fork exists, and on Windows.
#define D_INTERNAL_TEST_SUITE_JOBS_PROCESSES                                   \
    D_CFG_NORM(D_CFG_TEST_JOBS_PROCESSES)

// D_INTERNAL_TEST_SUITE_JOBS_THREADS
//   brief: whether worker threads are asked for; test_suite.h builds them
// only where the compiler keeps a variable each thread's own.
#define D_INTERNAL_TEST_SUITE_JOBS_THREADS                                     \
    D_CFG_NORM(D_CFG_TEST_JOBS_THREADS)

// D_INTERNAL_TEST_SUITE_PROGRESS
//   brief: the resolved progress a run shows.
#define D_INTERNAL_TEST_SUITE_PROGRESS        D_CFG_NORM(D_CFG_TEST_PROGRESS)

// D_INTERNAL_TEST_SUITE_DURATIONS
//   brief: the resolved count of the slowest tests listed.
#define D_INTERNAL_TEST_SUITE_DURATIONS       D_CFG_NORM(D_CFG_TEST_DURATIONS)

// D_INTERNAL_TEST_SUITE_FOCUS_FAILS
//   brief: the resolved word on focus: honoured, or forbidden.
#define D_INTERNAL_TEST_SUITE_FOCUS_FAILS                                      \
    D_CFG_NORM(D_CFG_TEST_FOCUS_FAILS)

// D_INTERNAL_TEST_SUITE_WATCH
//   brief: the resolved watch.
#define D_INTERNAL_TEST_SUITE_WATCH           D_CFG_NORM(D_CFG_TEST_WATCH)

// D_INTERNAL_TEST_SUITE_WATCH_INTERVAL
//   brief: the resolved wait between a watch's looks.
#define D_INTERNAL_TEST_SUITE_WATCH_INTERVAL                                   \
    D_CFG_NORM(D_CFG_TEST_WATCH_INTERVAL)

// D_INTERNAL_TEST_SUITE_SHARD_BY
//   brief: the resolved way a shard takes its tests.
#define D_INTERNAL_TEST_SUITE_SHARD_BY        D_CFG_NORM(D_CFG_TEST_SHARD_BY)

// D_INTERNAL_TEST_SUITE_SHARD_ENV
//   brief: the resolved word on Bazel's shard variables.
#define D_INTERNAL_TEST_SUITE_SHARD_ENV       D_CFG_NORM(D_CFG_TEST_SHARD_ENV)

// D_INTERNAL_TEST_SUITE_LIST_FORMAT
//   brief: the resolved format of a list.
#define D_INTERNAL_TEST_SUITE_LIST_FORMAT                                      \
    D_CFG_NORM(D_CFG_TEST_LIST_FORMAT)

// D_INTERNAL_TEST_SUITE_TYPE_NAMES
//   brief: the resolved word on a typed test's cases' names.
#define D_INTERNAL_TEST_SUITE_TYPE_NAMES                                       \
    D_CFG_NORM(D_CFG_TEST_TYPE_NAMES)

// D_INTERNAL_TEST_SUITE_CLOCK_STEP_US
//   brief: the resolved step of a test's clock at each reading.
#define D_INTERNAL_TEST_SUITE_CLOCK_STEP_US                                    \
    D_CFG_NORM(D_CFG_TEST_CLOCK_STEP_US)

// D_INTERNAL_TEST_SUITE_CLOCK_RATE
//   brief: the resolved rate of a test's clock.
#define D_INTERNAL_TEST_SUITE_CLOCK_RATE                                       \
    D_CFG_NORM(D_CFG_TEST_CLOCK_RATE)

// D_INTERNAL_TEST_SUITE_CLOCK_SCOPE
//   brief: the resolved scope of a test's clock.
#define D_INTERNAL_TEST_SUITE_CLOCK_SCOPE                                      \
    D_CFG_NORM(D_CFG_TEST_CLOCK_SCOPE)

// D_INTERNAL_TEST_SUITE_CHILD
//   constant: D_CFG_TEST_CHILD, normalized: 1 on Windows, which has no fork.
#if defined(_WIN32)
    #define D_INTERNAL_TEST_SUITE_CHILD 1
#else
    #define D_INTERNAL_TEST_SUITE_CHILD D_CFG_NORM(D_CFG_TEST_CHILD)
#endif  // _WIN32

// D_INTERNAL_TEST_SUITE_MOCK_CALLS
//   constant: D_CFG_TEST_MOCK_CALLS, normalized.
#define D_INTERNAL_TEST_SUITE_MOCK_CALLS                                       \
    D_CFG_NORM(D_CFG_TEST_MOCK_CALLS)

// D_INTERNAL_TEST_SUITE_FAULT_MAX
//   brief: the resolved number of faults a test may arm.
#define D_INTERNAL_TEST_SUITE_FAULT_MAX                                        \
    D_CFG_NORM(D_CFG_TEST_FAULT_MAX)

// D_INTERNAL_TEST_SUITE_POLL_MS
//   brief: the resolved wait between two looks.
#define D_INTERNAL_TEST_SUITE_POLL_MS         D_CFG_NORM(D_CFG_TEST_POLL_MS)

// D_INTERNAL_TEST_SUITE_MACHINE
//   brief: the resolved machine switch.
#define D_INTERNAL_TEST_SUITE_MACHINE         D_CFG_NORM(D_CFG_TEST_MACHINE)


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H
