/*******************************************************************************
* djinterp [c][test]                                            cfg_test_suite.h
*
*   Build-time configuration for a DTest run (modules/test/c/test_suite.h,
* and the C++ face's test_options.hpp, which takes its defaults from the same
* knobs, so one -D sets both faces): what a run reports, where, in what
* colour, whether it is timed, when it stops, how often it repeats, and
* whether it rewrites the expected texts it compares against.
*
*   targets:  modules/test/c/test_suite.h    -> D_INTERNAL_TEST_SUITE_*
*             modules/test/cpp/test_options.hpp (the option set's defaults)
*   requires: cfg_common.h (helpers)
*
* THREE LAYERS, EACH OPTIONAL
* ---------------------------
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
*   D_CFG_TEST_SHOW (1: 0 failures, 1 tests, 2 checks), D_CFG_TEST_TABLE (1),
* D_CFG_TEST_OUTPUT_STREAM (0 stdout, 1 stderr), D_CFG_TEST_COLOR (0 auto,
* 1 always, 2 never), D_CFG_TEST_TIMING (0), D_CFG_TEST_TIME_UNIT (4: 0 ns,
* 1 us, 2 ms, 3 s, 4 auto), D_CFG_TEST_STOP_ON_FAILURE (0),
* D_CFG_TEST_MAX_FAILURES (0, none; up to 2147483647), D_CFG_TEST_REPEAT (1,
* up to 1000000), D_CFG_TEST_REPEAT_UNTIL (0 all, 1 failure),
* D_CFG_TEST_UPDATE (0) and D_CFG_TEST_MACHINE (0); each is checked, and
* resolved as D_INTERNAL_TEST_SUITE_*.
*
*
* path:      /inc/djinterp/modules/test/config/c/cfg_test_suite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.02
*******************************************************************************/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H 1

// djinterp
#include "../../../../config/cfg_common.h" // D_CFG_* helpers, user overrides


// D_CFG_TEST_SHOW
//   brief: how much a run's report lists. Default 1, every test.
//   0 lists failing and skipped tests only; 1 every test; 2 every check as
// well. The summary and the results table are printed whatever it is.
#ifndef D_CFG_TEST_SHOW
#   define D_CFG_TEST_SHOW 1
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_SHOW) < 0) ||                                    \
      (D_CFG_NORM(D_CFG_TEST_SHOW) > 2) )
#   error "D_CFG_TEST_SHOW must be 0 (failures), 1 (tests) or 2 (checks)"
#endif

// D_CFG_TEST_TABLE
//   brief: print each module's |...| results table (1, the default), or not.
#ifndef D_CFG_TEST_TABLE
#   define D_CFG_TEST_TABLE 1
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_TABLE) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_TABLE) > 1) )
#   error "D_CFG_TEST_TABLE must be 0 or 1"
#endif

// D_CFG_TEST_OUTPUT_STREAM
//   brief: the console stream a report goes to when nothing else is set: 0
// stdout (the default), 1 stderr.
#ifndef D_CFG_TEST_OUTPUT_STREAM
#   define D_CFG_TEST_OUTPUT_STREAM 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_STREAM) < 0) ||                           \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_STREAM) > 1) )
#   error "D_CFG_TEST_OUTPUT_STREAM must be 0 (stdout) or 1 (stderr)"
#endif

// D_CFG_TEST_COLOR
//   brief: whether the report colours its verdicts and its result line.
// Default 0, auto.
//   0 colours them when the report goes to a terminal that shows colour,
// NO_COLOR is unset, and TERM is not "dumb"; 1 always; 2 never. Colour marks
// only the verdicts (PASS, FAIL, SKIP) and the summary's result, so a report
// read without it loses nothing.
#ifndef D_CFG_TEST_COLOR
#   define D_CFG_TEST_COLOR 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_COLOR) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_TEST_COLOR) > 2) )
#   error "D_CFG_TEST_COLOR must be 0 (auto), 1 (always) or 2 (never)"
#endif

// D_CFG_TEST_TIMING
//   brief: time each test, and give the sums of its block, its module and the
// run (1), or not (0, the default).
#ifndef D_CFG_TEST_TIMING
#   define D_CFG_TEST_TIMING 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_TIMING) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_TIMING) > 1) )
#   error "D_CFG_TEST_TIMING must be 0 or 1"
#endif

// D_CFG_TEST_TIME_UNIT
//   brief: the unit times are given in: 0 ns, 1 us, 2 ms, 3 s, or 4 (the
// default) auto, which picks for each time the largest unit it is at least
// one of. The values are the C++ face's DTestTimeUnit's.
#ifndef D_CFG_TEST_TIME_UNIT
#   define D_CFG_TEST_TIME_UNIT 4
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_TIME_UNIT) < 0) ||                               \
      (D_CFG_NORM(D_CFG_TEST_TIME_UNIT) > 4) )
#   error "D_CFG_TEST_TIME_UNIT must be 0 ns, 1 us, 2 ms, 3 s or 4 auto"
#endif

// D_CFG_TEST_STOP_ON_FAILURE
//   brief: end the run after the first failing test (1), or run every test
// (0, the default). The tests not reached are reported as not run, so the
// totals still add up.
#ifndef D_CFG_TEST_STOP_ON_FAILURE
#   define D_CFG_TEST_STOP_ON_FAILURE 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_STOP_ON_FAILURE) < 0) ||                         \
      (D_CFG_NORM(D_CFG_TEST_STOP_ON_FAILURE) > 1) )
#   error "D_CFG_TEST_STOP_ON_FAILURE must be 0 or 1"
#endif

// D_CFG_TEST_MAX_FAILURES
//   brief: end the run once this many tests have failed. Default 0, no
// limit; up to 2147483647. A limit of 1 is D_CFG_TEST_STOP_ON_FAILURE.
#ifndef D_CFG_TEST_MAX_FAILURES
#   define D_CFG_TEST_MAX_FAILURES 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_MAX_FAILURES) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_MAX_FAILURES) > 2147483647) )
#   error "D_CFG_TEST_MAX_FAILURES must be between 0 and 2147483647"
#endif

// D_CFG_TEST_REPEAT
//   brief: how many times a runner runs its tests. Default 1; up to 1000000.
// Each run's summary is printed, then the totals across them; a runner fails
// if any run failed.
#ifndef D_CFG_TEST_REPEAT
#   define D_CFG_TEST_REPEAT 1
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_REPEAT) < 1) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_REPEAT) > 1000000) )
#   error "D_CFG_TEST_REPEAT must be between 1 and 1000000"
#endif

// D_CFG_TEST_REPEAT_UNTIL
//   brief: whether repeating runs all its times (0, the default), or stops
// after the first run with a failure (1), for hunting a flaky test.
#ifndef D_CFG_TEST_REPEAT_UNTIL
#   define D_CFG_TEST_REPEAT_UNTIL 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_REPEAT_UNTIL) < 0) ||                            \
      (D_CFG_NORM(D_CFG_TEST_REPEAT_UNTIL) > 1) )
#   error "D_CFG_TEST_REPEAT_UNTIL must be 0 (all) or 1 (failure)"
#endif

// D_CFG_TEST_UPDATE
//   brief: rewrite an expected text read from a file with what the test
// produced, when the two differ (1), or not (0, the default). A check that
// rewrites its file counts as failed, noted "updated" with the path, so no
// run that updated anything passes: review the change (git diff), then run
// again.
#ifndef D_CFG_TEST_UPDATE
#   define D_CFG_TEST_UPDATE 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_UPDATE) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_TEST_UPDATE) > 1) )
#   error "D_CFG_TEST_UPDATE must be 0 or 1"
#endif

// D_CFG_TEST_MACHINE
//   brief: compile the test djin, the run's settings as option_env rows (1),
// or leave it out (0, the default). Opt-in: it pulls in c/option/option_env.h,
// which needs a 64-bit integer, and a program that does not run DTest as a
// machine has no use for it.
#ifndef D_CFG_TEST_MACHINE
#   define D_CFG_TEST_MACHINE 0
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_MACHINE) < 0) ||                                 \
      (D_CFG_NORM(D_CFG_TEST_MACHINE) > 1) )
#   error "D_CFG_TEST_MACHINE must be 0 or 1"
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

// D_INTERNAL_TEST_SUITE_MACHINE
//   brief: the resolved machine switch.
#define D_INTERNAL_TEST_SUITE_MACHINE         D_CFG_NORM(D_CFG_TEST_MACHINE)


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_SUITE_H
