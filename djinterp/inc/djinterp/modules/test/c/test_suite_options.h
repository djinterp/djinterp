/*******************************************************************************
* djinterp [test]                                           test_suite_options.h
*
* DTest's C face: a run's options.
*   What a run reports and where, and how it runs: struct
* dj_test_suite_options, and the three calls that fill it in: from the knobs,
* from the test djin and the environment, and from a runner's command line.
* test_suite.h includes this header; a runner or a report builder that fills
* options in may include it alone.
*
* HOW TO USE
* ----------
*     struct dj_test_suite_options options;
*
*     d_test_suite_options_init(&options);
*     options.timing = true;
*     d_test_suite_set_options(suite, &options);
*
*   d_test_suite_set_options is test_suite.h's. d_test_run_modules fills
* options in itself, with d_test_suite_options_load and
* d_test_suite_options_parse, before it runs its specs.
*
* OPTIONS
* -------
*   struct dj_test_suite_options: how much the report shows, whether each
* module prints its results table, a filter on test paths, where the report
* goes (a C stream, a dj_ostream, or a path or nowhere by name), colour, timing
* and its unit, stopping early, repeating, the update mode, a test's time limit
* and what happens past it, listeners, what a failed hook does, how a paused
* run reports, how many differences an arrays-equal failure lists, a JUnit
* report, a report builder's document, whether a failing check stops in a
* debugger, and whether a test's temporary directory is kept. Their values
* are test_suite.h's D_TEST_SUITE_* constants, and d_test_suite_options_parse
* reads the command line test_suite.h's banner lists.
*
* CONFIGURATION
* -------------
*   modules/test/config/c/cfg_test_suite.h: each option's default is one of its
* D_CFG_TEST_* knobs, which d_test_suite_options_init reads; D_CFG_TEST_MACHINE
* compiles the test djin that d_test_suite_options_load reads.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_suite_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_test_suite_options
2.  FUNCTIONS
    ---------
    1.  Filling them in
*/

#ifndef DJINTERP_C_TEST_SUITE_OPTIONS_H
#define DJINTERP_C_TEST_SUITE_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../../c/djinterp.h"                   // framework root
#include "./test_compare.h"                        // dj_test_format_fn
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN

// dj_ostream
//   struct: c/util/ostream's stream, which a report may be written to; only
// its address is held here, so its header is the caller's to include.
struct dj_ostream;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_test_suite_options
//   struct: what a run reports and where, and how it runs.
// d_test_suite_options_init sets each from its knob (cfg_test_suite.h); a
// build that sets none gets every test listed, the results table on,
// stdout, colour on a terminal, no filter, untimed, no stopping early, one
// run, and no update.
//   The report goes to the first of these that is set: output, by name (a
// path the run opens, writes and closes, or D_TEST_SUITE_OUTPUT_NONE for no
// report); ostream; stream; and the knob's console stream. Neither text is
// copied, and the stream, the ostream and the texts must outlive the run.
//   A run stops early after a failing test when stop_on_failure is set, or
// once max_failures tests have failed (0 is no limit); the tests it then
// reaches are reported as not run. repeat and repeat_until are read by
// d_test_run_modules, which runs its specs that many times.
//   A test may run timeout_ms (0 is no limit), or its row's own limit, and
// timeout_mode says what happens past it. listeners off keeps a run's
// listeners quiet; hook_failure says what a failed setup does; paused_tests
// how a paused run reports; array_diffs how many differences an
// arrays-equal failure lists. report_junit, a path or "-" for stdout, is
// read by d_test_run_modules, which writes the run's JUnit report there.
//   document, split and output_file are a report builder's
// (output/test_report_runner.h), as the C++ builder's option set has them:
// the document's format, an enum dj_doc_format (text, the default, writes
// none; pdf writes a PDF), one for the run or one a module
// (D_TEST_SUITE_SPLIT_*), and the path of a whole run's document or of the
// container it is packed in, or NULL for its name by pattern.
//   break_on says whether a check a test makes stops the program in a
// debugger when it fails (D_TEST_SUITE_BREAK_*): never, when one is
// attached, or always. keep_temp says whether a test's temporary directory
// (test_scope.h) is kept when the test ends (D_TEST_SUITE_KEEP_TEMP_*):
// never, when the test failed, or always. leak_check says whether each test
// is checked for memory it leaked, where the run has a leak checker.
//   report_tap and report_json, a path or "-" for stdout, are read by
// d_test_run_modules, which streams the run's tests there as TAP and its
// events as JSON lines (test_suite.h, 3.9).
//   list names the tests a run would run, in its order, and runs none
// (--list). shuffle runs the tests in an order seed decides, the clock
// choosing one when seed is 0 (--shuffle, --seed); test_suite.h, 3.15.
//   state, a path, is read by d_test_run_modules, which keeps each test's
// last result and time in that file (--state). rerun_failed runs only the
// tests it says failed last time (--rerun-failed), and failed_first runs
// them first (--failed-first); test_suite.h, 3.16.
//   value_width is how much of a check's value is shown (--value-width): a
// longer one is cut around the place the two sides first differ; 0 shows it
// all. value_format, when set, shows each value in place of
// d_test_value_text, given value_context (test_compare.h).
//   xpass_fails says whether a test expected to fail that passes fails the
// run (--xpass=fail) or passes with a note (--xpass=pass); test_marks.h.
//   each says how a row run for each case of a table runs them: each case a
// test of its own (D_TEST_EACH_TESTS, --each=tests) or every case in one
// test, its failed checks labelled (D_TEST_EACH_LOOP, --each=loop);
// test_each.h.
//   snapshot is what a run does with a snapshot that is missing or differs
// (D_TEST_SNAPSHOT_*, --snapshot), snapshot_path the template its path is
// made from (--snapshot-path), and snapshot_redact the rules it is redacted
// by (--snapshot-redact); test_snapshot.h.
//   retries is how many more times a failing test is run (--retries): one
// that then passes is flaky, and passes the run unless flaky_fails says
// (--flaky=fail). quarantine, patterns as filter's, names tests whose
// failures do not fail the run (--quarantine); test_marks.h.
//   assume and deny name the probes a run holds to hold and not to
// (--assume, --deny); unknown_probe_fails fails a test that asks for a name
// no probe has (--unknown-probe=fail); list_probes prints every probe's
// answer and runs no test (--list-probes); test_probe.h.
//   jobs is how many spec tests run at a time (--jobs), D_TEST_JOBS_CORES
// for as many as the machine has cores; jobs_mode how they run
// (D_TEST_JOBS_*: auto, pool, child or thread, --jobs-mode), jobs_report
// how they are told (in the run's order or as they end, --jobs-report), and
// jobs_order the order they are handed out in (the longest first or the
// run's, --jobs-order); test_jobs.h.
//   progress says what a run shows while it runs: nothing until its report
// (D_TEST_SUITE_PROGRESS_NONE) or a mark as each test ends
// (D_TEST_SUITE_PROGRESS_DOTS, --progress=dots). durations is how many of
// the slowest tests are listed after the report (--durations=N); a run that
// lists any times its tests. focus_fails forbids focus (--no-focus): a run
// with a test tagged focus then runs every test and fails, where otherwise
// it runs the focused tests alone and says how many it left out. watch,
// once a run is reported, waits for a change and runs again, the tests that
// failed first (--watch): a change to watch_paths, files and directories
// separated by commas (--watch=PATHS), or, when it is empty, to the
// program's own file; watch_run is a command run after the change and
// before the program runs again (--watch-run=CMD), and watch_interval_ms
// how often a watch looks (--watch-interval=MS); test_suite.h, 3.17.
//   shard, K/N, is the share of the tests a run takes when it is split
// across machines, the Kth of N from 1 (--shard=K/N); NULL or "" for the
// whole run. shard_by says how the tests are shared
// (D_TEST_SUITE_SHARD_BY_*: by each path's hash, dealt in turn in the order
// they are written, or by the state file's times, --shard-by), and
// shard_env whether a run that names no shard takes Bazel's
// (--no-shard-env turns it off). list_format is how a list is written
// (D_TEST_SUITE_LIST_TEXT, a path a line, or D_TEST_SUITE_LIST_JSON, one
// JSON document, --list=json); test_suite.h, 3.18.
//   type_names says whether a typed test's cases are named for their types,
// name[int], or by their index, name[0] (--no-type-names); test_each.h,
// cpp/test_each.hpp.
//   clock_step_us, clock_rate and clock_scope make each test's clock as it
// begins (test_clock.h): how far a reading moves it, in microseconds
// (--clock-step=US; 0 for none); how fast it runs by itself, in thousandths
// of real time (--clock-rate=R; 0 frozen); and whose it is,
// D_TEST_CLOCK_THREAD or D_TEST_CLOCK_PROCESS (--clock-scope).
//   child says how a test's child process starts (test_child.h):
// D_TEST_CHILD_FORK, a fork of the run, or D_TEST_CHILD_EXEC, the program
// run again for its test (--child=fork|exec); Windows always runs it again.
//   mock_calls says what an uninteresting call to a mock that has not chosen
// does (test_mock.h): D_TEST_MOCK_CALLS_NOTE, noted on the test;
// D_TEST_MOCK_CALLS_ALLOW, allowed quietly; or D_TEST_MOCK_CALLS_FAIL, a
// failure (--mock-calls=note|allow|fail).
//   transcript_shell is the shell a transcript's commands run in
// (test_transcript.h, --transcript-shell=SHELL): NULL or "" for sh where the
// system has one, else cmd; a shell is put at the front of the command line
// as it is, so a path with spaces is quoted in it.
struct dj_test_suite_options
{
    int                show;             // D_TEST_SUITE_SHOW_*
    bool               table;            // print each module's results table
    int                color;            // D_TEST_SUITE_COLOR_*
    FILE*              stream;           // where the report goes
    const char*        filter;           // run only spec tests matching it
    struct dj_ostream* ostream;          // where the report goes, over stream
    const char*        output;           // a path, or D_TEST_SUITE_OUTPUT_NONE
    bool               timing;           // time each test, and the sums
    int                time_unit;        // D_TEST_SUITE_TIME_*
    bool               stop_on_failure;  // end the run after a failing test
    size_t             max_failures;     // end it after this many; 0 for none
    size_t             repeat;           // how many runs, at least 1
    int                repeat_until;     // D_TEST_SUITE_REPEAT_*
    bool               update;           // rewrite expected texts in files
    unsigned long      timeout_ms;       // a test's time limit; 0 for none
    int                timeout_mode;     // D_TEST_SUITE_TIMEOUT_*
    bool               listeners;        // tell the listeners
    int                hook_failure;     // D_TEST_SUITE_HOOK_*
    int                paused_tests;     // D_TEST_SUITE_PAUSED_*
    size_t             array_diffs;      // differences listed, 1 to 64
    const char*        report_junit;     // a JUnit report's path, or "-"
    int                document;         // a builder's dj_doc_format
    int                split;            // D_TEST_SUITE_SPLIT_*
    const char*        output_file;      // a builder's document's path
    int                break_on;         // D_TEST_SUITE_BREAK_*
    int                keep_temp;        // D_TEST_SUITE_KEEP_TEMP_*
    bool               leak_check;       // check each test for leaks
    bool               list;             // name the tests, and run none
    bool               shuffle;          // run the tests in a shuffled order
    uint32_t           seed;             // its seed; 0 for the clock's
    const char*        report_tap;       // a TAP stream's path, or "-"
    const char*        report_json;      // a JSON stream's path, or "-"
    const char*        state;            // a state file's path, or NULL
    bool               rerun_failed;     // run only last time's failures
    bool               failed_first;     // run last time's failures first
    size_t             value_width;      // a value shown, at most; 0 all
    dj_test_format_fn  value_format;     // shows a value; may be NULL
    void*              value_context;    // value_format's context
    bool               xpass_fails;      // an unexpected pass fails the run
    int                each;             // D_TEST_EACH_*
    int                snapshot;         // D_TEST_SNAPSHOT_*
    const char*        snapshot_path;    // its template; NULL the default
    const char*        snapshot_redact;  // its rules; may be NULL
    size_t             retries;          // more runs of a failing test
    bool               flaky_fails;      // a flaky test fails the run
    const char*        quarantine;       // tests whose failures do not
                                         // count; may be NULL
    const char*        assume;           // probes held to hold; may be NULL
    const char*        deny;             // probes held not to; may be NULL
    bool               unknown_probe_fails;  // asking an unknown one fails
    bool               list_probes;      // print the probes, run no test
    size_t             jobs;             // tests at a time; 0 the cores
    int                jobs_mode;        // D_TEST_JOBS_AUTO and the rest
    int                jobs_report;      // D_TEST_JOBS_ORDERED or _ENDED
    int                jobs_order;       // D_TEST_JOBS_LONGEST or _RUN
    int                progress;         // D_TEST_SUITE_PROGRESS_*
    size_t             durations;        // the slowest tests listed; 0 none
    bool               focus_fails;      // focus forbidden: it fails the run
    bool               watch;            // wait for a change, and run again
    const char*        watch_paths;      // what a watch looks at; "" itself
    const char*        watch_run;        // a command before the next run
    unsigned long      watch_interval_ms;  // how often a watch looks
    const char*        shard;            // K/N, or NULL for the whole run
    int                shard_by;         // D_TEST_SUITE_SHARD_BY_*
    bool               shard_env;        // with no shard, take Bazel's
    int                list_format;      // D_TEST_SUITE_LIST_*
    bool               type_names;       // typed cases named for their types
    unsigned long      clock_step_us;    // a test clock's step at a reading
    unsigned long      clock_rate;       // its rate: real time's thousandths
    int                clock_scope;      // D_TEST_CLOCK_THREAD or _PROCESS
    int                child;            // D_TEST_CHILD_FORK or _EXEC
    int                mock_calls;       // D_TEST_MOCK_CALLS_*
    const char*        transcript_shell; // a transcript's; "" sh, else cmd
};


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Filling them in
//------------------------------------------------------------------------------
/**
 * @brief Sets options to the defaults: every test listed, the results table
 *        on, stdout, no filter, no ostream and no output.
 *
 * @param[out] _options  the options to set; `NULL` is ignored.
 */
void
d_test_suite_options_init(
    struct dj_test_suite_options* _options
);

/**
 * @brief The options a runner starts from, before its command line: the
 *        knobs (d_test_suite_options_init); with D_CFG_TEST_MACHINE, the
 *        djin `test` (test_suite.h, section 3.8), which, when the program
 *        has not registered it, is registered with the process's registry
 *        and has the environment's DJINTERP_TEST_* read into it. Both
 *        faces' runners call it.
 *
 * @param[out] _options  the options.
 * @param[in]  _program  the program's name, for a refusal's message; may be
 *                       `NULL`.
 * @return 0, or -1 when an environment value was refused (each said on
 *         stderr: the run should end with D_TEST_SUITE_EXIT_ERROR) or
 *         `_options` is `NULL`.
 */
int
d_test_suite_options_load(
    struct dj_test_suite_options* _options,
    const char*                   _program
);

/**
 * @brief Reads a runner's command line into options.
 *
 * @note The arguments are `--failures`, `--tests` and `--checks` (the report's
 *       detail), `--no-table`, `--filter=TEXT`,
 *       `--output=stdout|stderr|none|PATH` and `--help`. Anything else is
 *       refused. `--output` overrides what the program set: stdout or stderr
 *       becomes the stream, with no ostream or output; none or a path
 *       becomes the output, which points into `_argv`.
 *
 * @param[in,out] _options  the options, already initialized.
 * @param[in]     _argc     the argument count, as main received it.
 * @param[in]     _argv     the arguments, as main received them.
 * @return 0 when the arguments were read, 1 when `--help` printed the usage
 *         (the runner should exit with 0), or -1 when an argument was refused
 *         (the usage is printed to stderr).
 */
int
d_test_suite_options_parse(
    struct dj_test_suite_options* _options,
    int                           _argc,
    char**                        _argv
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SUITE_OPTIONS_H
