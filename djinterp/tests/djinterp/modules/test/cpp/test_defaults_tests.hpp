/*******************************************************************************
* djinterp [test]                                        test_defaults_tests.hpp
*
*   Declarations for the unit-test suite covering test_defaults.hpp - the
* top-level test-authoring surface.  This suite exercises the plain-data +
* pure-function core: the sorted tag-metadata helpers (metadata_insert /
* _contains / _remove), the six built-in kind constants and their back-compat
* aliases, default_test_kinds and its resolved queries (rank_of / is_leaf /
* name_of), the node-identity helpers (set_identity / node_name /
* node_descriptor) and the object factories that route through them
* (make_assert / make_test_fn / make_unit_test / make_test_block /
* make_test_module / make_test_suite), the authoring aggregates (DTestSpec /
* DBlockSpec / DModuleSpec), status_for, the DUnitTestTally roll-up, and
* status_word.  Each free function exercises one facet and returns true iff
* every check inside it passed.  Sections (one translation unit each):
*
*   - test_defaults_tests_metadata.cpp    -> II   sorted tag-metadata helpers
*   - test_defaults_tests_kinds.cpp       -> III/IV kind constants + default set
*   - test_defaults_tests_factories.cpp   -> V/VI  identity helpers + factories
*   - test_defaults_tests_authoring.cpp   -> spec aggregates, status_for,
*                                              DUnitTestTally, status_word
*   - test_defaults_tests_integration.cpp -> integration tier:
*     build_enriched_tree
*                                              / drive_report / run_module /
*                                              run_suite, observed on the real
*                                              DTestTree and DReportBuilder
*                                              (rb.report() model + exit codes)
*
*   Tests live, flat, in djinterp::testing; the authoring surface lives in
* djinterp::test.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_defaults_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_TEST_DEFAULTS_TESTS_
#define DJINTERP_TEST_DEFAULTS_TESTS_ 1

// std
#include <cstddef>  // unused here
#include <cstdio>   // std::printf
#include <string>   // unused here
#include <vector>   // unused here
// djinterp
// djinterp  - framework header first, then the header under test.
// test_defaults.hpp is BOTH the header under test (normal mode) AND the
// authoring surface that supplies DModuleSpec / run_module (spec mode), so it
// is included in both modes.
#include <djinterp/cpp/djinterp.hpp>                    // framework root
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // the header under test

NS_DJINTERP
NS_TESTING

// dt names the authoring surface (djinterp::test).
namespace dt = ::djinterp::test;

#ifndef DTEST_SPEC_MODE  // check helpers: normal (section-file) mode only

// =========================================================================
//  shared check helpers
// =========================================================================

// test_defaults_check
//   reports a single check.  On failure prints the stringized expression with
// its source location; always returns the condition so callers fold it into a
// running result.
inline
bool test_defaults_check(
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

// double_eq
//   tolerant floating comparison for the pass_rate checks.
inline
bool double_eq(
    double _a,
    double _b
)
{
    double d = _a - _b;
    if (d < 0.0) { d = -d; }
    return d < 1e-9;
}

#endif  // !DTEST_SPEC_MODE  (check helpers)

// =========================================================================
//  test declarations (defined in the section TUs)
// =========================================================================

// metadata helpers
bool tests_metadata_insert_sorted();

bool tests_metadata_insert_duplicate();

bool tests_metadata_contains();

bool tests_metadata_remove();

bool tests_metadata_interleaved_order();

// kind constants + default set
bool tests_kinds_constant_values();

bool tests_kinds_aliases();

bool tests_kinds_default_set_size();

bool tests_kinds_default_ranks();

bool tests_kinds_default_leaf_flags();

bool tests_kinds_default_names();

bool tests_kinds_default_options_null();

// identity helpers + factories
bool tests_factory_set_identity();

bool tests_factory_node_readers();

bool tests_factory_make_assert();

bool tests_factory_make_assert_messages();

bool tests_factory_make_test_fn();

bool tests_factory_interior_nodes();

bool tests_factory_leaf_verdicts();

// authoring aggregates, status_for, tally, status_word
bool tests_authoring_spec_shape();

bool tests_authoring_status_for();

bool tests_authoring_tally_default();

bool tests_authoring_tally_pass_rate();

bool tests_authoring_status_word();

// integration tier (build_enriched_tree / drive_report / run_module /
// run_suite)
bool tests_integration_tree_shape();

bool tests_integration_tree_kinds();

bool tests_integration_tree_all_pass();

bool tests_integration_tree_all_fail();

bool tests_integration_tree_multi_module();

bool tests_integration_drive_report();

bool tests_integration_drive_report_events();

bool tests_integration_run_module_pass();

bool tests_integration_run_module_fail();

bool tests_integration_run_suite();

bool tests_integration_run_module_ostream();

bool tests_integration_pipe_table_columns();

bool tests_integration_describe_summary();

// settings
bool tests_settings_defaults();
bool tests_settings_parse();
bool tests_settings_color();
bool tests_settings_timing();
bool tests_settings_stop();
bool tests_settings_filter_table();
bool tests_settings_repeat();
bool tests_settings_update();
bool tests_settings_argv();
// lifecycle
bool tests_life_listeners();
bool tests_life_hooks();
bool tests_life_module_hooks();
bool tests_life_pausing();
bool tests_life_limit();
bool tests_life_arrays();
bool tests_life_break();
bool tests_life_scope();
bool tests_life_leaks();
bool tests_life_selection();
bool tests_life_junit();
bool tests_life_streams();
bool tests_life_memory();
bool tests_life_registered();
bool tests_life_parse();
bool tests_life_loop();
bool tests_life_shard();
bool tests_life_typed();
bool tests_life_clock();
bool tests_life_faults();
bool tests_life_child();

#ifdef DTEST_SPEC_MODE

// =========================================================================
//  suite spec provider (spec mode)
//    Descriptors are drawn from what each test actually asserts.
// =========================================================================

inline
dt::DModuleSpec defaults_spec()
{
    return dt::DModuleSpec{
        "test_defaults",
        "test_defaults.hpp - the top-level authoring surface: the sorted "
        "tag-metadata helpers, the six kind constants and default kind set "
        "with its resolved queries, the identity helpers and object factories, "
        "the authoring aggregates / status_for / tally / status_word, and the "
        "integration tier (build_enriched_tree / drive_report / run_module / "
        "run_suite).",
        {
            dt::DBlockSpec{
                "metadata",
                "The sorted tag-metadata helpers: insert / contains / remove.",
                {
                    { "tests_metadata_insert_sorted",
                      "metadata_insert keeps the tag list sorted and "
                      "de-duplicated", &tests_metadata_insert_sorted },
                    { "tests_metadata_insert_duplicate",
                      "inserting an existing tag is a no-op (no duplicate)",
                      &tests_metadata_insert_duplicate },
                    { "tests_metadata_contains",
                      "metadata_contains reports whether a tag is present",
                      &tests_metadata_contains },
                    { "tests_metadata_remove",
                      "metadata_remove erases a present tag and reports "
                      "whether it removed anything", &tests_metadata_remove },
                    { "tests_metadata_interleaved_order",
                      "interleaved inserts still yield a fully sorted tag list",
                      &tests_metadata_interleaved_order },
                }
            },
            dt::DBlockSpec{
                "kinds",
                "The six kind constants, the back-compat aliases, and "
                "default_test_kinds with its resolved queries.",
                {
                    { "tests_kinds_constant_values",
                      "the six kind constants carry their documented id values",
                      &tests_kinds_constant_values },
                    { "tests_kinds_aliases",
                      "the back-compat kind aliases resolve to their "
                      "canonical constants", &tests_kinds_aliases },
                    { "tests_kinds_default_set_size",
                      "default_test_kinds holds exactly the built-in kinds",
                      &tests_kinds_default_set_size },
                    { "tests_kinds_default_ranks",
                      "each default kind carries the hierarchy rank the "
                      "taxonomy requires", &tests_kinds_default_ranks },
                    { "tests_kinds_default_leaf_flags",
                      "the leaf flags mark assert and test_fn as leaves, the "
                      "rest interior", &tests_kinds_default_leaf_flags },
                    { "tests_kinds_default_names",
                      "each default kind resolves to its documented name",
                      &tests_kinds_default_names },
                    { "tests_kinds_default_options_null",
                      "the default kinds carry no per-kind option "
                      "set (all null)", &tests_kinds_default_options_null },
                }
            },
            dt::DBlockSpec{
                "factories",
                "The identity helpers (set_identity / node_name / "
                "node_descriptor) and the object factories.",
                {
                    { "tests_factory_set_identity",
                      "set_identity stores a node's name and descriptor in "
                      "its metadata", &tests_factory_set_identity },
                    { "tests_factory_node_readers",
                      "node_name / node_descriptor return empty for a node "
                      "with no identity set", &tests_factory_node_readers },
                    { "tests_factory_make_assert",
                      "make_assert builds an assert leaf with the "
                      "evaluated verdict", &tests_factory_make_assert },
                    { "tests_factory_make_assert_messages",
                      "make_assert records the pass / fail "
                      "messages in metadata",
                      &tests_factory_make_assert_messages },
                    { "tests_factory_make_test_fn",
                      "make_test_fn builds a test_fn leaf with the "
                      "evaluated verdict", &tests_factory_make_test_fn },
                    { "tests_factory_interior_nodes",
                      "the interior factories (unit_test / block / module / "
                      "suite) build pending grouping nodes",
                      &tests_factory_interior_nodes },
                    { "tests_factory_leaf_verdicts",
                      "a leaf's verdict follows the boolean it was built from",
                      &tests_factory_leaf_verdicts },
                }
            },
            dt::DBlockSpec{
                "authoring",
                "The authoring aggregates, status_for, the unit_test_tally "
                "roll-up, and status_word.",
                {
                    { "tests_authoring_spec_shape",
                      "the authoring aggregates (DTestSpec / DBlockSpec / "
                      "DModuleSpec) store their name / descriptor / children",
                      &tests_authoring_spec_shape },
                    { "tests_authoring_status_for",
                      "status_for maps a boolean to passed / failed",
                      &tests_authoring_status_for },
                    { "tests_authoring_tally_default",
                      "a default unit_test_tally starts at all zeros",
                      &tests_authoring_tally_default },
                    { "tests_authoring_tally_pass_rate",
                      "unit_test_tally::pass_rate is the "
                      "passed/total percentage",
                      &tests_authoring_tally_pass_rate },
                    { "tests_authoring_status_word",
                      "status_word maps each status to its lowercase word",
                      &tests_authoring_status_word },
                }
            },
            dt::DBlockSpec{
                "integration",
                "The integration tier: the six-kind tree build, drive_report, "
                "and the run_module / run_suite entry points.",
                {
                    { "tests_integration_tree_shape",
                      "build_enriched_tree lowers a spec into the six-kind "
                      "tree with the expected node count",
                      &tests_integration_tree_shape },
                    { "tests_integration_tree_kinds",
                      "the enriched tree carries one node of each structural "
                      "kind for a single module",
                      &tests_integration_tree_kinds },
                    { "tests_integration_tree_all_pass",
                      "an all-passing spec builds a tree whose leaves all pass",
                      &tests_integration_tree_all_pass },
                    { "tests_integration_tree_all_fail",
                      "an all-failing spec builds a tree whose leaves all fail",
                      &tests_integration_tree_all_fail },
                    { "tests_integration_tree_multi_module",
                      "a multi-module spec builds one module "
                      "subtree per module",
                      &tests_integration_tree_multi_module },
                    { "tests_integration_drive_report",
                      "drive_report projects a spec onto a DReportBuilder, one "
                      "check per test", &tests_integration_drive_report },
                    { "tests_integration_drive_report_events",
                      "drive_report projects module / unit / check into the "
                      "report model in order",
                      &tests_integration_drive_report_events },
                    { "tests_integration_run_module_pass",
                      "run_module returns exit code 0 for an "
                      "all-passing module",
                      &tests_integration_run_module_pass },
                    { "tests_integration_run_module_fail",
                      "run_module returns exit code 1 when a check fails",
                      &tests_integration_run_module_fail },
                    { "tests_integration_run_suite",
                      "run_suite drives every module and returns the "
                      "aggregate exit code", &tests_integration_run_suite },
                    { "tests_integration_run_module_ostream",
                      "the options' ostream takes run_module's and "
                      "run_suite's whole console",
                      &tests_integration_run_module_ostream },
                    { "tests_integration_pipe_table_columns",
                      "the |...| table pads by display columns, so a wide "
                      "name's row lines up",
                      &tests_integration_pipe_table_columns },
                    { "tests_integration_describe_summary",
                      "describe_tree / tree_summary report the pass / "
                      "fail roll-up", &tests_integration_describe_summary },
                }
            },
            dt::DBlockSpec{
                "settings",
                "The run's settings, as the C face runs them: the knobs, the "
                "command line, colour, timing, stopping, the filter and the "
                "table, repeating, updating, and the argv runners.",
                {
                    { "tests_settings_defaults",
                      "the option set's defaults are the C face's knobs",
                      &tests_settings_defaults },
                    { "tests_settings_parse",
                      "parse_command_line reads the C face's flags",
                      &tests_settings_parse },
                    { "tests_settings_color",
                      "colour wraps the verdicts, the table and the "
                      "assessment, or nothing", &tests_settings_color },
                    { "tests_settings_timing",
                      "a timed run times each row, module and run",
                      &tests_settings_timing },
                    { "tests_settings_stop",
                      "a stopped run reports what it did not run",
                      &tests_settings_stop },
                    { "tests_settings_filter_table",
                      "the filter selects tests; the table can be left out",
                      &tests_settings_filter_table },
                    { "tests_settings_repeat",
                      "a repeated run reports each run, then the totals",
                      &tests_settings_repeat },
                    { "tests_settings_update",
                      "the update mode rewrites a differing file, and fails",
                      &tests_settings_update },
                    { "tests_settings_argv",
                      "the argv runners read the command line, and open "
                      "the output", &tests_settings_argv },
                }
            },
            dt::DBlockSpec{
                "lifecycle",
                "What a run does around its tests, as the C face's suites "
                "do: listeners, hooks, pausing, time limits, the "
                "arrays-equal check's count, the JUnit report and their "
                "flags.",
                {
                    { "tests_life_listeners",
                      "listeners hear the session, modules, blocks, tests "
                      "and failed checks", &tests_life_listeners },
                    { "tests_life_hooks",
                      "a block's hooks run around it; each failure acts as "
                      "set", &tests_life_hooks },
                    { "tests_life_module_hooks",
                      "a module's hooks, a lambda's fixture, none after a "
                      "stop", &tests_life_module_hooks },
                    { "tests_life_pausing",
                      "a paused run's tests are skipped, or left out, until "
                      "resumed", &tests_life_pausing },
                    { "tests_life_limit",
                      "a test returning past its limit fails; a row's "
                      "limit wins", &tests_life_limit },
                    { "tests_life_arrays",
                      "the run's array_diffs reaches the arrays-equal "
                      "check", &tests_life_arrays },
                    { "tests_life_break",
                      "the run's break_on is the stop its checks see, and "
                      "is given back", &tests_life_break },
                    { "tests_life_scope",
                      "a test's directory and variable are undone; a "
                      "failed one's directory kept", &tests_life_scope },
                    { "tests_life_leaks",
                      "a test that leaks fails where the run has a "
                      "checker; unchecked runs say so", &tests_life_leaks },
                    { "tests_life_selection",
                      "the filter, a list and a shuffled order, as the C "
                      "face's", &tests_life_selection },
                    { "tests_life_junit",
                      "the JUnit report, written by a quiet run too",
                      &tests_life_junit },
                    { "tests_life_streams",
                      "the TAP and JSON streams, as the C face writes them",
                      &tests_life_streams },
                    { "tests_life_memory",
                      "a state file's rerun and order, as the C face's",
                      &tests_life_memory },
                    { "tests_life_registered",
                      "registered tests listed, run and filtered",
                      &tests_life_registered },
                    { "tests_life_parse",
                      "the lifecycle's flags reach the set; an unbuilt mode "
                      "is refused", &tests_life_parse },
                    { "tests_life_loop",
                      "marks, the slowest, focus and a watch, as the C "
                      "face's", &tests_life_loop },
                    { "tests_life_shard",
                      "shards and lists, as JSON too, as the C face's",
                      &tests_life_shard },
                    { "tests_life_typed",
                      "typed tests' cases and contracts' blocks, as the C "
                      "face's", &tests_life_typed },
                    { "tests_life_clock",
                      "a test's clock, by its tag and the options, as the C "
                      "face's", &tests_life_clock },
                    { "tests_life_faults",
                      "a test's faults, the thread's or by its tag the "
                      "process's, as the C face's", &tests_life_faults },
                    { "tests_life_child",
                      "how a test's child starts, by the option, as the C "
                      "face's", &tests_life_child },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

// D_TD_CHECK
//   evaluates its expression once and routes the result through
// test_defaults_check, capturing the expression text + source location.
// Variadic so expressions with top-level commas need no extra parentheses.
#define D_TD_CHECK(...)                                                        \
    ::djinterp::testing::test_defaults_check(                                  \
        (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)


#endif  // DJINTERP_TEST_DEFAULTS_TESTS_
