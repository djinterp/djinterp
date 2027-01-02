/*******************************************************************************
* djinterp [test]                                             test_suite_tests.h
*
* DTest's suite for its own C face, test_suite.h.
*   The suite is written in the form it tests, the C spec form, and is the
* worked example of it: a header with two faces, section translation units,
* and a runner that chooses options.
*
*   - Normal face (the section translation units): the header under test, the
*     shared fixtures, and the test declarations.
*   - Spec face (the runner, which defines DTEST_SPEC_MODE first): the same
*     declarations and the provider, d_tests_test_suite_spec(), whose tables
*     name every test by address.
*
*   Each test builds an inner suite of its own, reporting to a temporary file
* so its report stays out of the console, and checks what the inner suite
* recorded with D_TEST_REQUIRE against the outer one. Inner runs nest: the
* outer test's requires still reach the outer suite after an inner spec run.
* The text block checks the notes a text check writes word for word, as the
* report prints them, since those notes are what a failing suite is read by.
* The output block sends inner reports to a c/util/ostream stream, a path and
* nowhere, and reads each back. The settings block runs inner suites in
* colour, timed, stopped early, repeated and updating expected files, and
* reads what each did.
*   Where the suite is built for worker threads (test_jobs.h), the blocks
* whose tests use what the whole process shares (its environment and
* directory, its output and endings, its leak checker, the defaults checks
* take with no suite, fakes, fixtures, probes, and children of its own) are
* tagged serial, so a run in threads runs each of their tests alone.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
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
    1.  Building
    2.  Specs
    3.  Report and options
    4.  Notes
    5.  Text
    6.  Output
    7.  Settings
    8.  Lifecycle
    9.  A test's scope
    10. Output and endings
    11. Leaks
    12. Selection and order
    13. Streams
    14. Memory between runs
    15. Checks that keep both values
    16. The assertion kit
    17. Static checks
    18. Marks and tags
    19. Cases from a table
    20. Snapshots
    21. Tolerances and matchers
    22. Retries and quarantine
    23. Fakes
    24. Fixtures
    25. Probes
    26. Jobs
    27. The developer loop
    28. Shards and lists
    29. Typed tests and contracts
    30. A test's clock
    31. A test's faults
    32. A test's child
    33. Mocks
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_SUITE_TESTS_H
#define DJINTERP_TESTS_C_TEST_SUITE_TESTS_H 1

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // under test


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// 1.1    Inner suites
//------------------------------------------------------------------------------
// d_tests_test_suite_scratch opens an anonymous temporary file, or answers
// NULL; d_tests_test_suite_quiet makes an inner suite that reports to one,
// handed back through _stream; d_tests_test_suite_report runs the
// suite, frees it, and reads that file back into a buffer the caller frees;
// d_tests_test_suite_contains says whether a report holds a piece of text;
// d_tests_test_suite_read_file reads a file whole into a buffer the caller
// frees, or answers NULL;
// d_tests_test_suite_run_row runs one spec row as a one-block module in a
// quiet inner suite, with an optional filter, and returns the report;
// d_tests_test_suite_path writes a scratch file's path in the leaf's output
// directory, the name led by the process's id where a run's tests can run in
// workers (test_jobs.h), and answers as snprintf does.
FILE*                 d_tests_test_suite_scratch(void);

int                   d_tests_test_suite_path(char*       _path,
                                              size_t      _size,
                                              const char* _name);

struct dj_test_suite* d_tests_test_suite_quiet(int    _show,
                                               FILE** _stream);

char*                 d_tests_test_suite_report(
                          struct dj_test_suite*   _suite,
                          FILE*                   _stream,
                          int*                    _code,
                          struct dj_test_summary* _summary);

bool                  d_tests_test_suite_contains(const char* _report,
                                                  const char* _text);

char*                 d_tests_test_suite_read_file(const char* _path);

char*                 d_tests_test_suite_run_row(
                          const struct dj_test_case_spec* _row,
                          const char*                     _filter,
                          struct dj_test_summary*         _summary,
                          int*                            _code);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Building
//------------------------------------------------------------------------------
bool d_tests_test_suite_new_and_free(void);

bool d_tests_test_suite_counts_checks(void);

bool d_tests_test_suite_open_closes(void);

bool d_tests_test_suite_check_opens_test(void);

bool d_tests_test_suite_null_suite(void);

bool d_tests_test_suite_describe(void);

bool d_tests_test_suite_skip(void);

bool d_tests_test_suite_check_msg(void);

bool d_tests_test_suite_told_once(void);

// 2.2    Specs
//------------------------------------------------------------------------------
bool d_tests_test_suite_spec_runs_once(void);

bool d_tests_test_suite_spec_require(void);

bool d_tests_test_suite_spec_false_return(void);

bool d_tests_test_suite_spec_null_fn(void);

bool d_tests_test_suite_spec_skip(void);

bool d_tests_test_suite_spec_filter(void);

bool d_tests_test_suite_spec_nesting(void);

bool d_tests_test_suite_spec_expect(void);

bool d_tests_test_suite_spec_variadic(void);

bool d_tests_test_suite_spec_case(void);

bool d_tests_test_suite_spec_sink(void);

// 2.3    Report and options
//------------------------------------------------------------------------------
bool d_tests_test_suite_exit_codes(void);

bool d_tests_test_suite_empty_is_failure(void);

bool d_tests_test_suite_table_format(void);

bool d_tests_test_suite_table_escape(void);

bool d_tests_test_suite_show_levels(void);

bool d_tests_test_suite_options_defaults(void);

bool d_tests_test_suite_options_parse(void);

bool d_tests_test_suite_many_checks(void);

bool d_tests_test_suite_str_equal(void);

// 2.4    Notes
//------------------------------------------------------------------------------
bool d_tests_test_suite_note_attaches(void);

bool d_tests_test_suite_note_test_shown(void);

bool d_tests_test_suite_note_heading_shown(void);

bool d_tests_test_suite_note_layout(void);

bool d_tests_test_suite_note_format(void);

bool d_tests_test_suite_note_spec(void);

// 2.5    Text
//------------------------------------------------------------------------------
bool d_tests_test_suite_text_makers(void);

bool d_tests_test_suite_text_same(void);

bool d_tests_test_suite_text_line(void);

bool d_tests_test_suite_text_escapes(void);

bool d_tests_test_suite_text_window(void);

bool d_tests_test_suite_text_runs_out(void);

bool d_tests_test_suite_text_newline(void);

bool d_tests_test_suite_text_files(void);

bool d_tests_test_suite_text_unread(void);

bool d_tests_test_suite_text_spec(void);

bool d_tests_test_suite_text_current(void);

bool d_tests_test_suite_text_local_compares(void);

// 2.6    Output
//------------------------------------------------------------------------------
bool d_tests_test_suite_output_ostream(void);

bool d_tests_test_suite_output_none(void);

bool d_tests_test_suite_output_path(void);

bool d_tests_test_suite_output_parse(void);

bool d_tests_test_suite_output_runner(void);

bool d_tests_test_suite_display_width(void);

bool d_tests_test_suite_table_columns(void);

// 2.7    Settings
//------------------------------------------------------------------------------
bool d_tests_test_suite_settings_knobs(void);

bool d_tests_test_suite_settings_parse(void);

bool d_tests_test_suite_settings_color(void);

bool d_tests_test_suite_settings_timing(void);

bool d_tests_test_suite_settings_stop(void);

bool d_tests_test_suite_settings_repeat(void);

bool d_tests_test_suite_settings_update(void);

bool d_tests_test_suite_settings_sinkless(void);

bool d_tests_test_suite_settings_break(void);

// 2.8    Lifecycle
//------------------------------------------------------------------------------
bool d_tests_test_suite_life_events(void);

bool d_tests_test_suite_life_hooks(void);

bool d_tests_test_suite_life_module_hooks(void);

bool d_tests_test_suite_life_pausing(void);

bool d_tests_test_suite_life_limit(void);

bool d_tests_test_suite_life_arrays(void);

bool d_tests_test_suite_life_junit(void);

// 2.9    A test's scope
//------------------------------------------------------------------------------
bool d_tests_test_suite_scope_dirs(void);

bool d_tests_test_suite_scope_keep(void);

bool d_tests_test_suite_scope_env(void);

bool d_tests_test_suite_scope_unwind(void);

bool d_tests_test_suite_scope_cwd(void);

bool d_tests_test_suite_scope_setup(void);

// 2.10   Output and endings
//------------------------------------------------------------------------------
bool d_tests_test_suite_endings_capture(void);

bool d_tests_test_suite_endings_hold(void);

bool d_tests_test_suite_endings_dir(void);

bool d_tests_test_suite_endings_fail(void);

// 2.11   Leaks
//------------------------------------------------------------------------------
bool d_tests_test_suite_leaks_flags(void);

bool d_tests_test_suite_leaks_unchecked(void);

bool d_tests_test_suite_leaks_found(void);

// 2.12   Selection and order
//------------------------------------------------------------------------------
bool d_tests_test_suite_selection_filter(void);

bool d_tests_test_suite_selection_flags(void);

bool d_tests_test_suite_selection_list(void);

bool d_tests_test_suite_selection_order(void);

bool d_tests_test_suite_selection_shuffle(void);

bool d_tests_test_suite_selection_imperative(void);

// 2.13   Streams
//------------------------------------------------------------------------------
bool d_tests_test_suite_streams_tap(void);

bool d_tests_test_suite_streams_json(void);

bool d_tests_test_suite_streams_any_bytes(void);

bool d_tests_test_suite_streams_imperative(void);

bool d_tests_test_suite_streams_api(void);

// 2.14   Memory between runs
//------------------------------------------------------------------------------
bool d_tests_test_suite_memory_file(void);

bool d_tests_test_suite_memory_refuses(void);

bool d_tests_test_suite_memory_rerun(void);

bool d_tests_test_suite_memory_first(void);

bool d_tests_test_suite_memory_kept(void);

bool d_tests_test_suite_memory_flags(void);

bool d_tests_test_suite_memory_imperative(void);

// 2.15   Checks that keep both values
//------------------------------------------------------------------------------
bool d_tests_test_suite_compare_typed(void);

bool d_tests_test_suite_compare_text(void);

bool d_tests_test_suite_compare_report(void);

bool d_tests_test_suite_compare_cut(void);

bool d_tests_test_suite_compare_format(void);

bool d_tests_test_suite_compare_sink(void);

bool d_tests_test_suite_compare_untyped(void);

bool d_tests_test_suite_compare_outputs(void);

// 2.16   The assertion kit
//------------------------------------------------------------------------------
bool d_tests_test_suite_kit_eventually(void);

bool d_tests_test_suite_kit_plan(void);

bool d_tests_test_suite_kit_changes(void);

// 2.17   Static checks
//------------------------------------------------------------------------------
bool d_tests_test_suite_static_deferred(void);

// 2.18   Marks and tags
//------------------------------------------------------------------------------
bool d_tests_test_suite_marks_outcomes(void);

bool d_tests_test_suite_marks_tags(void);

bool d_tests_test_suite_marks_imperative(void);

// 2.19   Cases from a table
//------------------------------------------------------------------------------
bool d_tests_test_suite_each_sources(void);

bool d_tests_test_suite_each_tests(void);

bool d_tests_test_suite_each_loop(void);

bool d_tests_test_suite_each_for(void);

// 2.20   Snapshots
//------------------------------------------------------------------------------
bool d_tests_test_suite_snapshot_redact(void);

bool d_tests_test_suite_snapshot_path(void);

bool d_tests_test_suite_snapshot_modes(void);

// 2.21   Tolerances and matchers
//------------------------------------------------------------------------------
bool d_tests_test_suite_match_near(void);

bool d_tests_test_suite_match_range(void);

bool d_tests_test_suite_match_strings(void);

// 2.22   Retries and quarantine
//------------------------------------------------------------------------------
bool d_tests_test_suite_flaky_retries(void);

bool d_tests_test_suite_flaky_quarantine(void);

bool d_tests_test_suite_flaky_reports(void);

// 2.23   Fakes
//------------------------------------------------------------------------------
bool d_tests_test_suite_fake_calls(void);

bool d_tests_test_suite_fake_resets(void);

bool d_tests_test_suite_fake_runner(void);

// 2.24   Fixtures
//------------------------------------------------------------------------------
bool d_tests_test_suite_fixture_scopes(void);

bool d_tests_test_suite_fixture_unresolved(void);

// 2.25   Probes
//------------------------------------------------------------------------------
bool d_tests_test_suite_probe_built_in(void);

bool d_tests_test_suite_probe_own(void);

bool d_tests_test_suite_probe_forced(void);

bool d_tests_test_suite_probe_tests(void);

bool d_tests_test_suite_probe_list(void);

// 2.26   Jobs
//------------------------------------------------------------------------------
bool d_tests_test_suite_jobs_count(void);

bool d_tests_test_suite_jobs_flags(void);

bool d_tests_test_suite_jobs_pool(void);

bool d_tests_test_suite_jobs_child(void);

bool d_tests_test_suite_jobs_told(void);

bool d_tests_test_suite_jobs_threads(void);

// 2.27   The developer loop
//------------------------------------------------------------------------------
bool d_tests_test_suite_loop_marks(void);

bool d_tests_test_suite_loop_durations(void);

bool d_tests_test_suite_loop_focus(void);

bool d_tests_test_suite_loop_watch(void);

bool d_tests_test_suite_loop_flags(void);

// 2.28   Shards and lists
//------------------------------------------------------------------------------
bool d_tests_test_suite_shard_parse(void);

bool d_tests_test_suite_shard_split(void);

bool d_tests_test_suite_shard_time(void);

bool d_tests_test_suite_shard_bazel(void);

bool d_tests_test_suite_shard_json(void);

bool d_tests_test_suite_shard_path(void);

bool d_tests_test_suite_shard_imperative(void);

bool d_tests_test_suite_shard_flags(void);

// 2.29   Typed tests and contracts
//------------------------------------------------------------------------------
bool d_tests_test_suite_contract_blocks(void);

bool d_tests_test_suite_contract_current(void);

bool d_tests_test_suite_contract_list(void);

bool d_tests_test_suite_contract_types(void);

bool d_tests_test_suite_contract_flags(void);

// 2.30   A test's clock
//------------------------------------------------------------------------------
bool d_tests_test_suite_clock_frozen(void);

bool d_tests_test_suite_clock_moving(void);

bool d_tests_test_suite_clock_tagged(void);

bool d_tests_test_suite_clock_sources(void);

bool d_tests_test_suite_clock_flags(void);

// 2.31   A test's faults
//------------------------------------------------------------------------------
bool d_tests_test_suite_faults_arm(void);

bool d_tests_test_suite_faults_calls(void);

bool d_tests_test_suite_faults_follow(void);

bool d_tests_test_suite_faults_report(void);

bool d_tests_test_suite_faults_runner(void);

bool d_tests_test_suite_faults_scope(void);

// 2.32   A test's child
//------------------------------------------------------------------------------
bool d_tests_test_suite_child_exception(void);

bool d_tests_test_suite_child_names(void);

bool d_tests_test_suite_child_option(void);

bool d_tests_test_suite_child_strays(void);

bool d_tests_test_suite_child_workers(void);

// 2.33   Mocks
//------------------------------------------------------------------------------
bool d_tests_test_suite_mock_met(void);

bool d_tests_test_suite_mock_matchers(void);

bool d_tests_test_suite_mock_failures(void);

bool d_tests_test_suite_mock_misuse(void);

bool d_tests_test_suite_mock_uninteresting(void);

bool d_tests_test_suite_mock_sequence(void);

bool d_tests_test_suite_mock_frames(void);

bool d_tests_test_suite_mock_flags(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// D_TESTS_TEST_SUITE_PER_THREAD
//   macro: makes a test file's own counter each thread's own where the suite
// is built for worker threads, as DTest's own state is, so tests beside each
// other in threads count apart; nothing elsewhere.
#if D_TEST_SUITE_HAS_JOB_THREADS
    #define D_TESTS_TEST_SUITE_PER_THREAD  D_THREAD_LOCAL
#else
    #define D_TESTS_TEST_SUITE_PER_THREAD
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

// D_TESTS_TEST_SUITE_SHARED
//   constant: the tags of a block whose tests use what the whole process
// shares: serial where the suite is built for worker threads, which would
// otherwise run them beside others; none elsewhere, where each worker is a
// process of its own.
#if D_TEST_SUITE_HAS_JOB_THREADS
    #define D_TESTS_TEST_SUITE_SHARED                                         \
        NULL, NULL, NULL, NULL, D_TEST_JOBS_SERIAL
#else
    #define D_TESTS_TEST_SUITE_SHARED                                         \
        NULL, NULL, NULL, NULL, NULL
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_suite_build_rows
//   constant: the building block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_build_rows[] =
{
    { "d_tests_test_suite_new_and_free",
      "a new suite is empty and frees cleanly, NULL included",
      d_tests_test_suite_new_and_free, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_counts_checks",
      "checks count against the open test, failures apart",
      d_tests_test_suite_counts_checks, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_open_closes",
      "opening a block or module closes the open test",
      d_tests_test_suite_open_closes, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_check_opens_test",
      "a check with no test open opens one named after it",
      d_tests_test_suite_check_opens_test, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_null_suite",
      "every call refuses a NULL suite; a check still returns its result",
      d_tests_test_suite_null_suite, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_describe",
      "a descriptor goes to the node opened last and into the table",
      d_tests_test_suite_describe, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_skip",
      "a skipped test counts as skipped, not passed, failed or empty",
      d_tests_test_suite_skip, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_check_msg",
      "a named check reports its name and message",
      d_tests_test_suite_check_msg, 0u, NULL, NULL, __FILE__, __LINE__ },
    D_TEST_CASE(d_tests_test_suite_told_once,
                "the first check to open a test notes it, once a suite")
};

// dj_internal_tests_test_suite_spec_rows
//   constant: the spec block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_suite_spec_rows[] =
{
    { "d_tests_test_suite_spec_runs_once",
      "adding a spec runs each test function exactly once",
      d_tests_test_suite_spec_runs_once, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_require",
      "D_TEST_REQUIRE counts each require and stops at the first failure",
      d_tests_test_suite_spec_require, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_false_return",
      "a test returning false fails though every require held",
      d_tests_test_suite_spec_false_return,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_null_fn",
      "a row without a function is recorded as failed",
      d_tests_test_suite_spec_null_fn, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_skip",
      "D_TEST_SKIP skips a spec test",
      d_tests_test_suite_spec_skip, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_filter",
      "the filter runs only matching tests and opens no empty headings",
      d_tests_test_suite_spec_filter, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_spec_nesting",
      "an inner spec run gives the outer suite back to D_TEST_REQUIRE",
      d_tests_test_suite_spec_nesting, 0u, NULL, NULL, __FILE__, __LINE__ },
    D_TEST_CASE(d_tests_test_suite_spec_expect,
                "D_TEST_EXPECT counts each check and goes on after a failure"),
    D_TEST_CASE(d_tests_test_suite_spec_variadic,
                "D_TEST_REQUIRE takes an expression with a bare comma"),
    D_TEST_CASE(d_tests_test_suite_spec_case,
                "D_TEST_CASE writes a row named after its function"),
    D_TEST_CASE(d_tests_test_suite_spec_sink,
                "a check sink takes the checks; a spec run hides it")
};

// dj_internal_tests_test_suite_report_rows
//   constant: the report block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_report_rows[] =
{
    { "d_tests_test_suite_exit_codes",
      "the run returns 0, 1 or 2 for passed, failed and error",
      d_tests_test_suite_exit_codes, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_empty_is_failure",
      "a test with no check fails, and so does a run with no test",
      d_tests_test_suite_empty_is_failure, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_table_format",
      "the results table has C++'s caption, columns and rule",
      d_tests_test_suite_table_format, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_table_escape",
      "a table cell turns | into / and a newline into a space",
      d_tests_test_suite_table_escape, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_show_levels",
      "failures, tests and checks each list what they say",
      d_tests_test_suite_show_levels, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_options_defaults",
      "the defaults are every test, the table on, stdout, no filter",
      d_tests_test_suite_options_defaults, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_options_parse",
      "each argument sets its option; --help and a bad argument say so",
      d_tests_test_suite_options_parse, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_many_checks",
      "a hundred thousand passing checks are counted, not kept",
      d_tests_test_suite_many_checks, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_str_equal",
      "the NULL-safe string equality: two NULLs equal, one NULL not",
      d_tests_test_suite_str_equal, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_suite_note_rows
//   constant: the notes block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_suite_note_rows[] =
{
    { "d_tests_test_suite_note_attaches",
      "a note goes to the node opened last, and is not a check",
      d_tests_test_suite_note_attaches, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_note_test_shown",
      "a test's note prints when the test fails, or at --checks",
      d_tests_test_suite_note_test_shown, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_note_heading_shown",
      "a heading's note prints when a test beneath fails, or at --checks",
      d_tests_test_suite_note_heading_shown,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_note_layout",
      "a note prints among its checks in order, its lines indented",
      d_tests_test_suite_note_layout, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_note_format",
      "a note is printf-formatted, whole however long, and via a va_list",
      d_tests_test_suite_note_format, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_note_spec",
      "D_TEST_NOTE notes on the spec test that makes it",
      d_tests_test_suite_note_spec, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_suite_text_rows
//   constant: the text block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_suite_text_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_text_makers,
                "the makers: a buffer, a string, a file; NULL is no text"),
    D_TEST_CASE(d_tests_test_suite_text_same,
                "the same texts pass, a CR before an LF ignored either side"),
    D_TEST_CASE(d_tests_test_suite_text_line,
                "a line that differs is named, with its column and both lines"),
    D_TEST_CASE(d_tests_test_suite_text_escapes,
                "the lines shown escape what would read as something else"),
    D_TEST_CASE(d_tests_test_suite_text_window,
                "a line over 120 bytes shows the 120 around its column"),
    D_TEST_CASE(d_tests_test_suite_text_runs_out,
                "a side that runs out first is named, with the other's next"),
    D_TEST_CASE(d_tests_test_suite_text_newline,
                "a missing final newline is a difference, said last"),
    D_TEST_CASE(d_tests_test_suite_text_files,
                "a file is read whole, in binary, on either side"),
    D_TEST_CASE(d_tests_test_suite_text_unread,
                "no text, or a file that cannot be read, fails and says why"),
    D_TEST_CASE(d_tests_test_suite_text_spec,
                "the spec macros: REQUIRE stops, EXPECT goes on, both placed"),
    D_TEST_CASE(d_tests_test_suite_text_current,
                "with no suite, a text check goes to the spec test running"),
    D_TEST_CASE(d_tests_test_suite_text_local_compares,
                "two suites' local compares, through the helper")
};

// dj_internal_tests_test_suite_output_rows
//   constant: the output block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_output_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_output_ostream,
                "an ostream takes the report, over the stream beside it"),
    D_TEST_CASE(d_tests_test_suite_output_none,
                "an output of none takes no report; the exit code stands"),
    D_TEST_CASE(d_tests_test_suite_output_path,
                "an output by path is a file the run writes, or an error"),
    D_TEST_CASE(d_tests_test_suite_output_parse,
                "--output sets the stream or the output, over the program"),
    D_TEST_CASE(d_tests_test_suite_output_runner,
                "a runner's --output takes the heading and the report"),
    D_TEST_CASE(d_tests_test_suite_display_width,
                "a wide character takes two columns, a combining mark none"),
    D_TEST_CASE(d_tests_test_suite_table_columns,
                "the results table pads by columns, so its bars line up")
};

// dj_internal_tests_test_suite_settings_rows
//   constant: the settings block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_settings_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_settings_knobs,
                "each option starts from its knob"),
    D_TEST_CASE(d_tests_test_suite_settings_parse,
                "each setting's flag sets it; a bad value is refused"),
    D_TEST_CASE(d_tests_test_suite_settings_color,
                "colour wraps the verdicts and the result, or nothing"),
    D_TEST_CASE(d_tests_test_suite_settings_timing,
                "a timed run gives each test, block and run its time"),
    D_TEST_CASE(d_tests_test_suite_settings_stop,
                "a stopped run reports what it did not run; totals add up"),
    D_TEST_CASE(d_tests_test_suite_settings_repeat,
                "a repeated run reports each run, then the runs' totals"),
    D_TEST_CASE(d_tests_test_suite_settings_update,
                "the update mode rewrites a differing file, and fails"),
    D_TEST_CASE(d_tests_test_suite_settings_sinkless,
                "with a sink and no suite, updates and stops still count"),
    D_TEST_CASE(d_tests_test_suite_settings_break,
                "--break chooses when a failing check stops in a debugger")
};

// dj_internal_tests_test_suite_scope_rows
//   constant: the scope block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_scope_dirs,
                "a test's directory is its own, and gone when it ends"),
    D_TEST_CASE(d_tests_test_suite_scope_keep,
                "--keep-temp keeps a failed test's directory, or all"),
    D_TEST_CASE(d_tests_test_suite_scope_env,
                "variables set and removed have their values again"),
    D_TEST_CASE(d_tests_test_suite_scope_unwind,
                "unwinding undoes the changes after a count, the last first"),
    D_TEST_CASE(d_tests_test_suite_scope_cwd,
                "the working directory comes back; cleanups run last first"),
    D_TEST_CASE(d_tests_test_suite_scope_setup,
                "a setup's changes last for the run")
};

// dj_internal_tests_test_suite_endings_rows
//   constant: the output and endings block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_endings_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_endings_capture,
                "a test's stdout and stderr, captured and compared"),
    D_TEST_CASE(d_tests_test_suite_endings_hold,
                "exits and signals that are as asked, and their output"),
    D_TEST_CASE(d_tests_test_suite_endings_dir,
                "an ending's child writes in its test's directory"),
    D_TEST_CASE(d_tests_test_suite_endings_fail,
                "endings that are not, and what each check says")
};

// dj_internal_tests_test_suite_leaks_rows
//   constant: the leaks block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_leaks_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_leaks_flags,
                "--leak-check turns leak checks on; --no-leak-check off"),
    D_TEST_CASE(d_tests_test_suite_leaks_unchecked,
                "a run with no leak checker says so once"),
    D_TEST_CASE(d_tests_test_suite_leaks_found,
                "a test that leaks fails; one that frees passes")
};

// dj_internal_tests_test_suite_selection_rows
//   constant: the selection block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_selection_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_selection_filter,
                "parts, globs, lists, and patterns that leave out"),
    D_TEST_CASE(d_tests_test_suite_selection_flags,
                "--list, --shuffle and --seed, and their knobs"),
    D_TEST_CASE(d_tests_test_suite_selection_list,
                "a spec run names its tests and runs none"),
    D_TEST_CASE(d_tests_test_suite_selection_order,
                "the order a seed gives, and the run's seed"),
    D_TEST_CASE(d_tests_test_suite_selection_shuffle,
                "a shuffled run says its seed and takes its order"),
    D_TEST_CASE(d_tests_test_suite_selection_imperative,
                "an imperative suite filters and lists, in its order")
};

// dj_internal_tests_test_suite_streams_rows
//   constant: the streams block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_streams_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_streams_tap,
                "a run's tests as TAP 14, failures as YAML"),
    D_TEST_CASE(d_tests_test_suite_streams_json,
                "a run's events as JSON, an object a line"),
    D_TEST_CASE(d_tests_test_suite_streams_any_bytes,
                "texts of any bytes in the three reports"),
    D_TEST_CASE(d_tests_test_suite_streams_imperative,
                "a stream bound by hand; a test with no check fails"),
    D_TEST_CASE(d_tests_test_suite_streams_api,
                "the stream's functions, one of each a suite, the flags")
};

// dj_internal_tests_test_suite_memory_rows
//   constant: the memory block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_memory_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_memory_file,
                "a state file written, read back, and its failures found"),
    D_TEST_CASE(d_tests_test_suite_memory_refuses,
                "a file that is not a state file is left alone"),
    D_TEST_CASE(d_tests_test_suite_memory_rerun,
                "a rerun of last time's failures, or every test"),
    D_TEST_CASE(d_tests_test_suite_memory_first,
                "last time's failures run first"),
    D_TEST_CASE(d_tests_test_suite_memory_kept,
                "lines kept for tests not ended; a repeat's failure holds"),
    D_TEST_CASE(d_tests_test_suite_memory_flags,
                "the flags and the failed-first knob"),
    D_TEST_CASE(d_tests_test_suite_memory_imperative,
                "a state bound by hand; a rerun leaves tests out")
};

// dj_internal_tests_test_suite_compare_rows
//   constant: the compare block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_compare_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_compare_typed,
                "each typed comparison's result, every operator"),
    D_TEST_CASE(d_tests_test_suite_compare_text,
                "a value as text, each kind, as snprintf writes"),
    D_TEST_CASE(d_tests_test_suite_compare_report,
                "each side's value beneath a check, literals left out"),
    D_TEST_CASE(d_tests_test_suite_compare_cut,
                "a long value cut around the first difference"),
    D_TEST_CASE(d_tests_test_suite_compare_format,
                "a formatter of one's own, asked again when long"),
    D_TEST_CASE(d_tests_test_suite_compare_sink,
                "a sink takes the values; one of three functions does not"),
    D_TEST_CASE(d_tests_test_suite_compare_untyped,
                "the untyped names choose by the two sides' type"),
    D_TEST_CASE(d_tests_test_suite_compare_outputs,
                "the JSON and TAP streams and JUnit carry the values")
};

// dj_internal_tests_test_suite_kit_rows
//   constant: the kit block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_kit_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_kit_eventually,
                "a check that holds at once, later, or never in time"),
    D_TEST_CASE(d_tests_test_suite_kit_plan,
                "a test's plan kept, broken, or not held for a skip"),
    D_TEST_CASE(d_tests_test_suite_kit_changes,
                "a value's change over an action, or none"),
    D_TEST_CASE(d_tests_test_suite_static_deferred,
                "static checks, deferred to the run, count and fail there")
};

// dj_internal_tests_test_suite_marks_rows
//   constant: the marks block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_marks_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_marks_outcomes,
                "expected failures, unexpected passes, unsupported tests"),
    D_TEST_CASE(d_tests_test_suite_marks_tags,
                "tags picked by the filter, inherited from blocks and modules"),
    D_TEST_CASE(d_tests_test_suite_marks_imperative,
                "marks and a block's tags in an imperative suite")
};

// dj_internal_tests_test_suite_each_rows
//   constant: the cases block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_each_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_each_sources,
                "tables, ranges and products, their cases and names"),
    D_TEST_CASE(d_tests_test_suite_each_tests,
                "each case a test of its own, name[case], filtered and listed"),
    D_TEST_CASE(d_tests_test_suite_each_loop,
                "every case in one test, each failed check labelled"),
    D_TEST_CASE(d_tests_test_suite_each_for,
                "a loop inside a test, nested, its checks labelled")
};

// dj_internal_tests_test_suite_snapshot_rows
//   constant: the snapshots block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_snapshot_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_snapshot_redact,
                "redaction rules: digits, hex, runs, escapes, added rules"),
    D_TEST_CASE(d_tests_test_suite_snapshot_path,
                "a snapshot's path from its template, names made safe"),
    D_TEST_CASE(d_tests_test_suite_snapshot_modes,
                "check, new, pending, rewrite and --update, on files")
};

// dj_internal_tests_test_suite_match_rows
//   constant: the matchers block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_match_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_match_near,
                "near within an absolute, relative or ULP tolerance"),
    D_TEST_CASE(d_tests_test_suite_match_range,
                "in a range, the crossed bound shown"),
    D_TEST_CASE(d_tests_test_suite_match_strings,
                "contains, starts, ends and globs")
};

// dj_internal_tests_test_suite_flaky_rows
//   constant: the retries block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_flaky_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_flaky_retries,
                "a failing test run again, flaky when it then passes"),
    D_TEST_CASE(d_tests_test_suite_flaky_quarantine,
                "failures in quarantine, told as skipped"),
    D_TEST_CASE(d_tests_test_suite_flaky_reports,
                "a flaky test in the streams, JUnit and the state file")
};

// dj_internal_tests_test_suite_fake_rows
//   constant: the fakes block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_fake_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_fake_calls,
                "a fake's calls, arguments, results and order"),
    D_TEST_CASE(d_tests_test_suite_fake_resets,
                "one fake reset, and every one"),
    D_TEST_CASE(d_tests_test_suite_fake_runner,
                "the runner's resets before each test and attempt")
};

// dj_internal_tests_test_suite_fixture_rows
//   constant: the fixtures block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_fixture_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_fixture_scopes,
                "fixtures set up and torn down in their scopes"),
    D_TEST_CASE(d_tests_test_suite_fixture_unresolved,
                "tests a fixture could not be up for")
};

// dj_internal_tests_test_suite_probe_rows
//   constant: the probes block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_probe_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_probe_built_in,
                "DTest's own probes and their answers"),
    D_TEST_CASE(d_tests_test_suite_probe_own,
                "a test's own probe, asked once a run"),
    D_TEST_CASE(d_tests_test_suite_probe_forced,
                "the run's forced answers"),
    D_TEST_CASE(d_tests_test_suite_probe_tests,
                "the tests a probe keeps from running"),
    D_TEST_CASE(d_tests_test_suite_probe_list,
                "--list-probes")
};

// dj_internal_tests_test_suite_jobs_rows
//   constant: the jobs block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_jobs_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_jobs_count,
                "how many jobs a run takes, and why one"),
    D_TEST_CASE(d_tests_test_suite_jobs_flags,
                "--jobs, --jobs-mode, --jobs-report, --jobs-order"),
    D_TEST_CASE(d_tests_test_suite_jobs_pool,
                "a pool of workers: verdicts, crashes, limits, teardowns"),
    D_TEST_CASE(d_tests_test_suite_jobs_child,
                "a child process for each test"),
    D_TEST_CASE(d_tests_test_suite_jobs_told,
                "a jobs run told as its tests end, and stopped"),
    D_TEST_CASE(d_tests_test_suite_jobs_threads,
                "worker threads: verdicts, each thread's own, refusals")
};

// dj_internal_tests_test_suite_loop_rows
//   constant: the developer loop block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_loop_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_loop_marks,
                "--progress=dots: a mark a test, 64 a line, the report after"),
    D_TEST_CASE(d_tests_test_suite_loop_durations,
                "--durations=N: the slowest tests, slowest first"),
    D_TEST_CASE(d_tests_test_suite_loop_focus,
                "a focus tag, the tests it leaves out, and --no-focus"),
    D_TEST_CASE(d_tests_test_suite_loop_watch,
                "--watch: never inside a test; a program's own, again"),
    D_TEST_CASE(d_tests_test_suite_loop_flags,
                "--progress, --durations, --focus, --watch and their kin")
};

// dj_internal_tests_test_suite_shard_rows
//   constant: the shards and lists block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_shard_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_shard_parse,
                "K/N, from 1; one of one, or none, the whole run"),
    D_TEST_CASE(d_tests_test_suite_shard_split,
                "by hash, by order and by time, each test to one shard"),
    D_TEST_CASE(d_tests_test_suite_shard_time,
                "by the state's times, the longest first; none, by hash"),
    D_TEST_CASE(d_tests_test_suite_shard_bazel,
                "Bazel's variables, its file touched; the run's own wins"),
    D_TEST_CASE(d_tests_test_suite_shard_json,
                "--list=json: one document, a test a line, escaped"),
    D_TEST_CASE(d_tests_test_suite_shard_path,
                "path:PATH picks one test exactly"),
    D_TEST_CASE(d_tests_test_suite_shard_imperative,
                "an imperative suite's tests, dealt as the code opens them"),
    D_TEST_CASE(d_tests_test_suite_shard_flags,
                "--shard, --shard-by, --shard-env and --list=FORMAT")
};

// dj_internal_tests_test_suite_contract_rows
//   constant: the typed tests and contracts block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_contract_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_contract_blocks,
                "each implementation a block of its own, its table current"),
    D_TEST_CASE(d_tests_test_suite_contract_current,
                "the current implementation, entered, left and refused"),
    D_TEST_CASE(d_tests_test_suite_contract_list,
                "an instance's tests listed, each at its row's place"),
    D_TEST_CASE(d_tests_test_suite_contract_types,
                "a typed case's name: its type's, ';' for ',', or its index"),
    D_TEST_CASE(d_tests_test_suite_contract_flags,
                "--type-names and --no-type-names")
};

// dj_internal_tests_test_suite_clock_rows
//   constant: a test's clock's block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_clock_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_clock_frozen,
                "frozen, moved by the test and by sleeps, which return"),
    D_TEST_CASE(d_tests_test_suite_clock_moving,
                "a step at each reading, a rate of real time"),
    D_TEST_CASE(d_tests_test_suite_clock_tagged,
                "a tagged test's clock on as it starts, off as it ends"),
    D_TEST_CASE(d_tests_test_suite_clock_sources,
                "dtime's time sources, the thread's before the process's"),
    D_TEST_CASE(d_tests_test_suite_clock_flags,
                "--clock-step, --clock-rate and --clock-scope")
};

// dj_internal_tests_test_suite_faults_rows
//   constant: a test's faults' block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_faults_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_faults_arm,
                "arming, and a fault that fails one call"),
    D_TEST_CASE(d_tests_test_suite_faults_calls,
                "from the Nth on, a stretch, every call, and disarmed"),
    D_TEST_CASE(d_tests_test_suite_faults_follow,
                "descriptors and streams matched by their paths; short"),
    D_TEST_CASE(d_tests_test_suite_faults_report,
                "a line for each fault as they end; DTest's own I/O past"),
    D_TEST_CASE(d_tests_test_suite_faults_runner,
                "a test's runner ends the faults it left armed"),
    D_TEST_CASE(d_tests_test_suite_faults_scope,
                "the thread's, or the process's by the scope")
};

// dj_internal_tests_test_suite_child_rows
//   constant: a test's child's block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_child_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_child_exception,
                "an ending checked by its exception code, or its signal"),
    D_TEST_CASE(d_tests_test_suite_child_names,
                "Windows' exceptions named, and the signals they stand for"),
    D_TEST_CASE(d_tests_test_suite_child_option,
                "--child's names, its default, and who can run again"),
    D_TEST_CASE(d_tests_test_suite_child_strays,
                "run again, a check its test does not reach fails"),
    D_TEST_CASE(d_tests_test_suite_child_workers,
                "a runner's workers' calls, and how a lost one ended")
};

// dj_internal_tests_test_suite_mock_rows
//   constant: the mocks' block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_mock_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_mock_met,
                "a call that meets an expectation is answered by it"),
    D_TEST_CASE(d_tests_test_suite_mock_matchers,
                "each kind of argument matcher, and the counts"),
    D_TEST_CASE(d_tests_test_suite_mock_failures,
                "a call none meets, one too many, one short of the least"),
    D_TEST_CASE(d_tests_test_suite_mock_misuse,
                "a mock asked wrongly fails the test where it was asked"),
    D_TEST_CASE(d_tests_test_suite_mock_uninteresting,
                "an uninteresting call noted, allowed or failed"),
    D_TEST_CASE(d_tests_test_suite_mock_sequence,
                "a sequence's order kept, and a call out of it"),
    D_TEST_CASE(d_tests_test_suite_mock_frames,
                "each test's own mocks, and a check before its end"),
    D_TEST_CASE(d_tests_test_suite_mock_flags,
                "--mock-calls's names, and its default")
};

// dj_internal_tests_test_suite_life_rows
//   constant: the lifecycle block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_suite_life_rows[] =
{
    D_TEST_CASE(d_tests_test_suite_life_events,
                "listeners hear the session, modules, blocks, tests, checks"),
    D_TEST_CASE(d_tests_test_suite_life_hooks,
                "a block's hooks run around it; each failure acts as set"),
    D_TEST_CASE(d_tests_test_suite_life_module_hooks,
                "a module's hooks, an imperative block's, none after a stop"),
    D_TEST_CASE(d_tests_test_suite_life_pausing,
                "a paused run's tests are skipped, or left out, until resumed"),
    D_TEST_CASE(d_tests_test_suite_life_limit,
                "a test returning past its limit fails; a row's limit wins"),
    D_TEST_CASE(d_tests_test_suite_life_arrays,
                "arrays-equal lists the first differences, by bytes or cmp"),
    D_TEST_CASE(d_tests_test_suite_life_junit,
                "the JUnit report: a case per test, failures, skips, escapes")
};

// dj_internal_tests_test_suite_blocks
//   constant: the module's blocks, one per section translation unit.
static const struct dj_test_block_spec dj_internal_tests_test_suite_blocks[] =
{
    { "building",
      "opening nodes, counting checks, describing and skipping",
      dj_internal_tests_test_suite_build_rows,
      sizeof(dj_internal_tests_test_suite_build_rows) /
          sizeof(dj_internal_tests_test_suite_build_rows[0]) },
    { "specs",
      "running declarative module specs",
      dj_internal_tests_test_suite_spec_rows,
      sizeof(dj_internal_tests_test_suite_spec_rows) /
          sizeof(dj_internal_tests_test_suite_spec_rows[0]) },
    { "report",
      "exit codes, the results table, report detail and options",
      dj_internal_tests_test_suite_report_rows,
      sizeof(dj_internal_tests_test_suite_report_rows) /
          sizeof(dj_internal_tests_test_suite_report_rows[0]) },
    { "notes",
      "notes: where they attach, when they print, how they read",
      dj_internal_tests_test_suite_note_rows,
      sizeof(dj_internal_tests_test_suite_note_rows) /
          sizeof(dj_internal_tests_test_suite_note_rows[0]) },
    { "text",
      "comparing texts: what is the same, and what a difference notes",
      dj_internal_tests_test_suite_text_rows,
      sizeof(dj_internal_tests_test_suite_text_rows) /
          sizeof(dj_internal_tests_test_suite_text_rows[0]) },
    { "output",
      "where the report goes, and the columns a cell takes",
      dj_internal_tests_test_suite_output_rows,
      sizeof(dj_internal_tests_test_suite_output_rows) /
          sizeof(dj_internal_tests_test_suite_output_rows[0]) },
    { "settings",
      "colour, timing, stopping early, repeating and updating",
      dj_internal_tests_test_suite_settings_rows,
      sizeof(dj_internal_tests_test_suite_settings_rows) /
          sizeof(dj_internal_tests_test_suite_settings_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "lifecycle",
      "listeners, hooks, pausing, time limits, arrays and JUnit",
      dj_internal_tests_test_suite_life_rows,
      sizeof(dj_internal_tests_test_suite_life_rows) /
          sizeof(dj_internal_tests_test_suite_life_rows[0]) },
    { "scope",
      "what a test changes, undone as it ends",
      dj_internal_tests_test_suite_scope_rows,
      sizeof(dj_internal_tests_test_suite_scope_rows) /
          sizeof(dj_internal_tests_test_suite_scope_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "endings",
      "a test's output, and how an expression ends",
      dj_internal_tests_test_suite_endings_rows,
      sizeof(dj_internal_tests_test_suite_endings_rows) /
          sizeof(dj_internal_tests_test_suite_endings_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "leaks",
      "memory a test leaked, where the run has a checker",
      dj_internal_tests_test_suite_leaks_rows,
      sizeof(dj_internal_tests_test_suite_leaks_rows) /
          sizeof(dj_internal_tests_test_suite_leaks_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "selection",
      "which tests a run takes, and in what order",
      dj_internal_tests_test_suite_selection_rows,
      sizeof(dj_internal_tests_test_suite_selection_rows) /
          sizeof(dj_internal_tests_test_suite_selection_rows[0]) },
    { "streams",
      "a run's tests as TAP and its events as JSON",
      dj_internal_tests_test_suite_streams_rows,
      sizeof(dj_internal_tests_test_suite_streams_rows) /
          sizeof(dj_internal_tests_test_suite_streams_rows[0]) },
    { "memory",
      "what a run remembers between runs",
      dj_internal_tests_test_suite_memory_rows,
      sizeof(dj_internal_tests_test_suite_memory_rows) /
          sizeof(dj_internal_tests_test_suite_memory_rows[0]) },
    { "compare",
      "checks that keep both values",
      dj_internal_tests_test_suite_compare_rows,
      sizeof(dj_internal_tests_test_suite_compare_rows) /
          sizeof(dj_internal_tests_test_suite_compare_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "kit",
      "checks over time, a test's run and an action; static facts",
      dj_internal_tests_test_suite_kit_rows,
      sizeof(dj_internal_tests_test_suite_kit_rows) /
          sizeof(dj_internal_tests_test_suite_kit_rows[0]) },
    { "marks",
      "what a test says of itself: expected to fail, unsupported, tags",
      dj_internal_tests_test_suite_marks_rows,
      sizeof(dj_internal_tests_test_suite_marks_rows) /
          sizeof(dj_internal_tests_test_suite_marks_rows[0]) },
    { "each",
      "tests that take their cases from a table",
      dj_internal_tests_test_suite_each_rows,
      sizeof(dj_internal_tests_test_suite_each_rows) /
          sizeof(dj_internal_tests_test_suite_each_rows[0]) },
    { "snapshot",
      "snapshots: redacted, named by template, and kept as the mode says",
      dj_internal_tests_test_suite_snapshot_rows,
      sizeof(dj_internal_tests_test_suite_snapshot_rows) /
          sizeof(dj_internal_tests_test_suite_snapshot_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "match",
      "checks within a tolerance or of a shape",
      dj_internal_tests_test_suite_match_rows,
      sizeof(dj_internal_tests_test_suite_match_rows) /
          sizeof(dj_internal_tests_test_suite_match_rows[0]) },
    { "flaky",
      "retries, flaky tests and quarantine",
      dj_internal_tests_test_suite_flaky_rows,
      sizeof(dj_internal_tests_test_suite_flaky_rows) /
          sizeof(dj_internal_tests_test_suite_flaky_rows[0]) },
    { "fake",
      "fakes of functions, and their resets",
      dj_internal_tests_test_suite_fake_rows,
      sizeof(dj_internal_tests_test_suite_fake_rows) /
          sizeof(dj_internal_tests_test_suite_fake_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "fixture",
      "named fixtures in their scopes, and unresolved tests",
      dj_internal_tests_test_suite_fixture_rows,
      sizeof(dj_internal_tests_test_suite_fixture_rows) /
          sizeof(dj_internal_tests_test_suite_fixture_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "probe",
      "capability probes, and the tests they keep from running",
      dj_internal_tests_test_suite_probe_rows,
      sizeof(dj_internal_tests_test_suite_probe_rows) /
          sizeof(dj_internal_tests_test_suite_probe_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "jobs",
      "a run's tests side by side",
      dj_internal_tests_test_suite_jobs_rows,
      sizeof(dj_internal_tests_test_suite_jobs_rows) /
          sizeof(dj_internal_tests_test_suite_jobs_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "loop",
      "the developer loop: marks, the slowest, focus and a watch",
      dj_internal_tests_test_suite_loop_rows,
      sizeof(dj_internal_tests_test_suite_loop_rows) /
          sizeof(dj_internal_tests_test_suite_loop_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "shard",
      "shards of a split run, and a list as JSON",
      dj_internal_tests_test_suite_shard_rows,
      sizeof(dj_internal_tests_test_suite_shard_rows) /
          sizeof(dj_internal_tests_test_suite_shard_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "contract",
      "typed tests' names, and contracts, each implementation a block",
      dj_internal_tests_test_suite_contract_rows,
      sizeof(dj_internal_tests_test_suite_contract_rows) /
          sizeof(dj_internal_tests_test_suite_contract_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "clock",
      "a test's clock, which the code's clocks read and its sleeps move",
      dj_internal_tests_test_suite_clock_rows,
      sizeof(dj_internal_tests_test_suite_clock_rows) /
          sizeof(dj_internal_tests_test_suite_clock_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "faults",
      "a test's faults, which djinterp's I/O meets on cue",
      dj_internal_tests_test_suite_faults_rows,
      sizeof(dj_internal_tests_test_suite_faults_rows) /
          sizeof(dj_internal_tests_test_suite_faults_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "child",
      "a test's child, a fork or the program run again",
      dj_internal_tests_test_suite_child_rows,
      sizeof(dj_internal_tests_test_suite_child_rows) /
          sizeof(dj_internal_tests_test_suite_child_rows[0]),
      D_TESTS_TEST_SUITE_SHARED },
    { "mock",
      "a test's mocks: fakes told which calls to expect",
      dj_internal_tests_test_suite_mock_rows,
      sizeof(dj_internal_tests_test_suite_mock_rows) /
          sizeof(dj_internal_tests_test_suite_mock_rows[0]),
      D_TESTS_TEST_SUITE_SHARED }
};

// dj_internal_tests_test_suite_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_suite_module =
{
    "test_suite",
    "DTest's C face: building, running and reporting a suite",
    dj_internal_tests_test_suite_blocks,
    sizeof(dj_internal_tests_test_suite_blocks) /
    sizeof(dj_internal_tests_test_suite_blocks[0])
};

// d_tests_test_suite_spec
//   function: the suite's provider, for its runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_suite_spec(void)
{
    return &dj_internal_tests_test_suite_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_SUITE_TESTS_H
