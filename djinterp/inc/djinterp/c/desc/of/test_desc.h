/*******************************************************************************
* djinterp [desc]                                                    test_desc.h
*
*   desc's describers of DTest's C types (desc's decisions 34, 68 and 82): a
* run's summary (struct dj_test_summary) and options (dj_test_suite_options),
* and the specs a suite header provides: a module's, a block's and a test's
* (dj_test_module_spec, dj_test_block_spec, dj_test_case_spec), each a
* struct dj_desc_type, so d_desc_units_say writes it in prose and d_desc_facts
* as facts. They are desc's, in djinterp_c_desc_of: DTest includes nothing of
* desc, and a program that describes none of these links none of this.
*   Each describer reads the type's fields and calls none of DTest's
* functions, so the library needs DTest's C header and not its units. A
* suite is opaque and is not described; its summary is. A module spec's
* contents are its blocks, each a level keyed by its name, and a block's
* are its tests' names. A spec's strings are its own, static. None of these
* types holds a lock or a field another thread writes. The fields each
* describer reads are recorded beside it (section 2), and the layout rows
* check the records against the types and the library's build against the
* caller's (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_test_summary), &summary, ring, layers, 0, put,
* context) writes a run's counts in prose: "a passing test summary with 30
* tests and 275 checks"; d_desc_facts(D_DESC_OF(dj_test_module_spec),
* spec, sink) gives a suite header's spec as facts, its blocks and tests a
* level down each.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.test_summary.ring
* and the other types' names, once d_desc_declare has declared the type.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_TEST (cfg_desc_of.h); desc's knobs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/test_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  Runs
         1.  dj_desc_type_dj_test_summary
         2.  dj_desc_type_dj_test_suite_options
    2.  Specs
         1.  dj_desc_type_dj_test_module_spec
         2.  dj_desc_type_dj_test_block_spec
         3.  dj_desc_type_dj_test_case_spec
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_TEST_DESC_H
#define DJINTERP_C_DESC_OF_TEST_DESC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// djinterp
#include "./desc_of.h"                                   // layout row, knobs
#include "../../../modules/test/c/test_suite.h"          // DTest's C types
#include "../../../modules/test/c/test_suite_options.h"  // DTest's options


D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_TEST


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    Runs
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_test_summary
//   constant: a run's summary: "a passing test summary with 30 tests and
// 275 checks", its failures and skips in the sentence. Its facts: passed,
// tests, tests_passed, tests_failed, tests_skipped, checks, checks_failed
// and modules.
extern const struct dj_desc_type dj_desc_type_dj_test_summary;

// 1.1.2
// dj_desc_type_dj_test_suite_options
//   constant: a run's options: what it lists, its table, its filter and
// where it writes, by DTest's order: an output by name, then an ostream,
// then the stream. Its facts: show, table, color, filter; stream, one of
// "stdout", "stderr", "other", "ostream", "file" and "none"; and output,
// the file's path when the run writes to one.
extern const struct dj_desc_type dj_desc_type_dj_test_suite_options;

// 1.2    Specs
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_test_module_spec
//   constant: a suite header's spec: "a test module named dtime with 1
// block". Its facts: name, descriptor, block_count and test_count; its
// contents, each block, keyed by its name.
extern const struct dj_desc_type dj_desc_type_dj_test_module_spec;

// 1.2.2
// dj_desc_type_dj_test_block_spec
//   constant: a block's spec: "a test block named register with 7 tests".
// Its facts: name, descriptor and test_count; its contents, each test's
// name.
extern const struct dj_desc_type dj_desc_type_dj_test_block_spec;

// 1.2.3
// dj_desc_type_dj_test_case_spec
//   constant: a test's spec: "a test named d_tests_dtime_clocks", or "an
// unbound test" without its function. Its facts: name, descriptor and
// runnable.
extern const struct dj_desc_type dj_desc_type_dj_test_case_spec;

#endif  // D_INTERNAL_DESC_OF_TEST

#if D_INTERNAL_DESC_OF_TEST


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as memory's are
// (mem_desc.h). A pointer the describer does not follow is a void*, and
// a function pointer is fn_test_case or fn_test_hook, the type's own.

// dj_test_desc_summary_record
//   struct: struct dj_test_summary as its describer knows it, the fields it
// reads, in its order.
struct dj_test_desc_summary_record
{
    size_t modules;
    size_t tests;
    size_t tests_failed;
    size_t tests_skipped;
    size_t checks;
    size_t checks_failed;
    size_t tests_not_run;
    size_t checks_updated;
    double elapsed_ns;
    size_t tests_xfail;
    size_t tests_xpass;
    size_t tests_unsup;
    size_t tests_flaky;
    size_t tests_quarantined;
    size_t tests_unresolved;
    size_t tests_unfocused;
    size_t tests_focus_forbidden;
    size_t tests_other_shards;
};

// dj_test_desc_options_record
//   struct: struct dj_test_suite_options as its describer knows it, the fields
// it reads, in its order.
struct dj_test_desc_options_record
{
    int           show;
    bool          table;
    int           color;
    void*         stream;
    const char*   filter;
    void*         ostream;
    const char*   output;
    bool          timing;
    int           time_unit;
    bool          stop_on_failure;
    size_t        max_failures;
    size_t        repeat;
    int           repeat_until;
    bool          update;
    unsigned long timeout_ms;
    int           timeout_mode;
    bool          listeners;
    int           hook_failure;
    int           paused_tests;
    size_t        array_diffs;
    const char*   report_junit;
    int           document;
    int           split;
    const char*   output_file;
    int           break_on;
    int           keep_temp;
    bool          leak_check;
    bool          list;
    bool          shuffle;
    uint32_t      seed;
    const char*   report_tap;
    const char*   report_json;
    const char*   state;
    bool          rerun_failed;
    bool          failed_first;
    size_t        value_width;
    void*         value_format;
    void*         value_context;
    bool          xpass_fails;
    int           each;
    int           snapshot;
    const char*   snapshot_path;
    const char*   snapshot_redact;
    size_t        retries;
    bool          flaky_fails;
    const char*   quarantine;
    const char*   assume;
    const char*   deny;
    bool          unknown_probe_fails;
    bool          list_probes;
    size_t        jobs;
    int           jobs_mode;
    int           jobs_report;
    int           jobs_order;
    int           progress;
    size_t        durations;
    bool          focus_fails;
    bool          watch;
    const char*   watch_paths;
    const char*   watch_run;
    unsigned long watch_interval_ms;
    const char*   shard;
    int           shard_by;
    bool          shard_env;
    int           list_format;
    bool          type_names;
    unsigned long clock_step_us;
    unsigned long clock_rate;
    int           clock_scope;
    int           child;
    int           mock_calls;
    const char*   transcript_shell;
};

// dj_test_desc_case_record
//   struct: struct dj_test_case_spec as its describer knows it, the fields it
// reads, in its order.
struct dj_test_desc_case_record
{
    const char*   name;
    const char*   descriptor;
    fn_test_case  fn;
    unsigned long timeout_ms;
    const char*   tags;
    const void*   each;
    const char*   file;
    unsigned long line;
};

// dj_test_desc_block_record
//   struct: struct dj_test_block_spec as its describer knows it, the fields it
// reads, in its order.
struct dj_test_desc_block_record
{
    const char*  name;
    const char*  descriptor;
    const void*  tests;
    size_t       count;
    fn_test_hook setup;
    fn_test_hook teardown;
    fn_test_hook before_each;
    fn_test_hook after_each;
    const char*  tags;
};

// dj_test_desc_module_record
//   struct: struct dj_test_module_spec as its describer knows it, the fields it
// reads, in its order.
struct dj_test_desc_module_record
{
    const char*  name;
    const char*  descriptor;
    const void*  blocks;
    size_t       count;
    fn_test_hook setup;
    fn_test_hook teardown;
    const char*  tags;
};

#endif  // D_INTERNAL_DESC_OF_TEST


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_TEST_DESC_ROW
//   macro: the layout row of one field of a type and its record, the field
// named once.
// A macro, so that it can stand in a static table's initialiser.
#define D_TEST_DESC_ROW(type_, record_, field_)                                \
    D_DESC_OF_LAYOUT_FIELD(type_,                                              \
                           dj_test_desc_##record_##_record,                    \
                           field_)

#if D_INTERNAL_DESC_OF_TEST

// D_INTERNAL_TEST_DESC_SUMMARY_ROWS
//   macro: the summary's layout rows, the first of the table's.
#define D_INTERNAL_TEST_DESC_SUMMARY_ROWS                                      \
    D_DESC_OF_LAYOUT_SIZE(dj_test_summary, dj_test_desc_summary_record),       \
    D_TEST_DESC_ROW(dj_test_summary, summary, modules),                        \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests),                          \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_failed),                   \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_skipped),                  \
    D_TEST_DESC_ROW(dj_test_summary, summary, checks),                         \
    D_TEST_DESC_ROW(dj_test_summary, summary, checks_failed),                  \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_not_run),                  \
    D_TEST_DESC_ROW(dj_test_summary, summary, checks_updated),                 \
    D_TEST_DESC_ROW(dj_test_summary, summary, elapsed_ns),                     \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_xfail),                    \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_xpass),                    \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_unsup),                    \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_flaky),                    \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_quarantined),              \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_unresolved),               \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_unfocused),                \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_focus_forbidden),          \
    D_TEST_DESC_ROW(dj_test_summary, summary, tests_other_shards)

// D_INTERNAL_TEST_DESC_OPTIONS_ROWS
//   macro: the options' layout rows, after the summary's.
#define D_INTERNAL_TEST_DESC_OPTIONS_ROWS                                      \
    D_DESC_OF_LAYOUT_SIZE(dj_test_suite_options, dj_test_desc_options_record), \
    D_TEST_DESC_ROW(dj_test_suite_options, options, show),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, table),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, color),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, stream),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, filter),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, ostream),                  \
    D_TEST_DESC_ROW(dj_test_suite_options, options, output),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, timing),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, time_unit),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, stop_on_failure),          \
    D_TEST_DESC_ROW(dj_test_suite_options, options, max_failures),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, repeat),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, repeat_until),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, update),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, timeout_ms),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, timeout_mode),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, listeners),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, hook_failure),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, paused_tests),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, array_diffs),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, report_junit),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, document),                 \
    D_TEST_DESC_ROW(dj_test_suite_options, options, split),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, output_file),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, break_on),                 \
    D_TEST_DESC_ROW(dj_test_suite_options, options, keep_temp),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, leak_check),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, list),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, shuffle),                  \
    D_TEST_DESC_ROW(dj_test_suite_options, options, seed),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, report_tap),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, report_json),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, state),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, rerun_failed),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, failed_first),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, value_width),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, value_format),             \
    D_TEST_DESC_ROW(dj_test_suite_options, options, value_context),            \
    D_TEST_DESC_ROW(dj_test_suite_options, options, xpass_fails),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, each),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, snapshot),                 \
    D_TEST_DESC_ROW(dj_test_suite_options, options, snapshot_path),            \
    D_TEST_DESC_ROW(dj_test_suite_options, options, snapshot_redact),          \
    D_TEST_DESC_ROW(dj_test_suite_options, options, retries),                  \
    D_TEST_DESC_ROW(dj_test_suite_options, options, flaky_fails),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, quarantine),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, assume),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, deny),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, unknown_probe_fails),      \
    D_TEST_DESC_ROW(dj_test_suite_options, options, list_probes),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, jobs),                     \
    D_TEST_DESC_ROW(dj_test_suite_options, options, jobs_mode),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, jobs_report),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, jobs_order),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, progress),                 \
    D_TEST_DESC_ROW(dj_test_suite_options, options, durations),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, focus_fails),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, watch),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, watch_paths),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, watch_run),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, watch_interval_ms),        \
    D_TEST_DESC_ROW(dj_test_suite_options, options, shard),                    \
    D_TEST_DESC_ROW(dj_test_suite_options, options, shard_by),                 \
    D_TEST_DESC_ROW(dj_test_suite_options, options, shard_env),                \
    D_TEST_DESC_ROW(dj_test_suite_options, options, list_format),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, type_names),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, clock_step_us),            \
    D_TEST_DESC_ROW(dj_test_suite_options, options, clock_rate),               \
    D_TEST_DESC_ROW(dj_test_suite_options, options, clock_scope),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, child),                   \
    D_TEST_DESC_ROW(dj_test_suite_options, options, mock_calls),              \
    D_TEST_DESC_ROW(dj_test_suite_options, options, transcript_shell)

/**
 * @brief DTest's layout rows as the caller is built: each described type's
 *        size, and the offset and width of each field its describer reads,
 *        as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when DTest's describers
 *                    are not built. May be null.
 * @return the rows' count; 0 when DTest's describers are not built.
 */
D_INLINE
size_t
d_desc_of_test_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
    static const struct dj_desc_of_layout rows[] =
    {
        D_INTERNAL_TEST_DESC_SUMMARY_ROWS,
        D_INTERNAL_TEST_DESC_OPTIONS_ROWS,
        D_DESC_OF_LAYOUT_SIZE(dj_test_case_spec, dj_test_desc_case_record),
        D_TEST_DESC_ROW(dj_test_case_spec, case, name),
        D_TEST_DESC_ROW(dj_test_case_spec, case, descriptor),
        D_TEST_DESC_ROW(dj_test_case_spec, case, fn),
        D_TEST_DESC_ROW(dj_test_case_spec, case, timeout_ms),
        D_TEST_DESC_ROW(dj_test_case_spec, case, tags),
        D_TEST_DESC_ROW(dj_test_case_spec, case, each),
        D_TEST_DESC_ROW(dj_test_case_spec, case, file),
        D_TEST_DESC_ROW(dj_test_case_spec, case, line),
        D_DESC_OF_LAYOUT_SIZE(dj_test_block_spec, dj_test_desc_block_record),
        D_TEST_DESC_ROW(dj_test_block_spec, block, name),
        D_TEST_DESC_ROW(dj_test_block_spec, block, descriptor),
        D_TEST_DESC_ROW(dj_test_block_spec, block, tests),
        D_TEST_DESC_ROW(dj_test_block_spec, block, count),
        D_TEST_DESC_ROW(dj_test_block_spec, block, setup),
        D_TEST_DESC_ROW(dj_test_block_spec, block, teardown),
        D_TEST_DESC_ROW(dj_test_block_spec, block, before_each),
        D_TEST_DESC_ROW(dj_test_block_spec, block, after_each),
        D_TEST_DESC_ROW(dj_test_block_spec, block, tags),
        D_DESC_OF_LAYOUT_SIZE(dj_test_module_spec,
                              dj_test_desc_module_record),
        D_TEST_DESC_ROW(dj_test_module_spec, module, name),
        D_TEST_DESC_ROW(dj_test_module_spec, module, descriptor),
        D_TEST_DESC_ROW(dj_test_module_spec, module, blocks),
        D_TEST_DESC_ROW(dj_test_module_spec, module, count),
        D_TEST_DESC_ROW(dj_test_module_spec, module, setup),
        D_TEST_DESC_ROW(dj_test_module_spec, module, teardown),
        D_TEST_DESC_ROW(dj_test_module_spec, module, tags)
    };

    // the rows, when asked for
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
}

#else

/**
 * @brief DTest's layout rows, in a build without DTest's describers: none.
 *
 * @param[out] _rows  set to null. May be null.
 * @return 0.
 */
D_INLINE
size_t
d_desc_of_test_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
    // no rows, when asked for
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
}

#endif  // D_INTERNAL_DESC_OF_TEST

#undef D_TEST_DESC_ROW

/**
 * @brief DTest's layout rows as the library was built.
 *
 * @param[out] _rows  as d_desc_of_test_layout_here.
 * @return as d_desc_of_test_layout_here.
 */
size_t
d_desc_of_test_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays DTest's described types out as the
 *        caller does, as far as its describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has DTest's describers; else 0.
 */
D_INLINE
int
d_desc_of_test_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_test_layout(&built);
    size_t here_count  = d_desc_of_test_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_TEST_DESC_H
