/*******************************************************************************
* djinterp [cpp][test]                                         test_defaults.hpp
*
*   Default test framework configuration: the six built-in test kinds, the
* framework's default kind set, the node factories that stamp per-node
* metadata (name + descriptor), and an enriched-tree authoring surface that
* turns the plain `bool()` test functions into a rank-checked forest of
* kinded, metadata-carrying nodes.
*
*   This header is the single source of truth for the DTest framework's
* default vocabulary of test types.  All built-in kind constants, rank
* assignments, and leaf/interior flags are defined here and nowhere else.
* The generic infrastructure in test_kind.hpp, test_object.hpp, and
* test_tree.hpp is intentionally kind-agnostic; this header supplies the
* concrete vocabulary they resolve against.
*
* KINDS, NOT A REGISTRY
* ---------------------
*   The old test_type<Container> registry (and its test_type.hpp) is retired.
* Kinds now live as a flat range of test_kind records (test_kind.hpp); the
* resolved-query free functions (rank_of / is_leaf / can_be_child_of / ...)
* read that range directly.  default_test_kinds() returns the six-record set,
* ready to seed a test_tree so its rank-checked append_child structurally
* enforces the nesting suite > module > block > unit_test > {test_fn, assert}.
*
* TEST METADATA (name + descriptor)
* ---------------------------------
*   Presentation metadata is not an option slot (the test_option enum carries
* rendering/packaging knobs only, no metadata key).  It lives on each node's
* DTestMetadata container (test_object.hpp): every factory here stamps a
* "name" and a "descriptor" entry, and those are exactly what the report
* model and the PDF renderer read back out.
*
* BUILT-IN KINDS (ranked lowest to highest)
* -----------------------------------------
*     0  assert       - single boolean assertion             (leaf)
*     1  test_fn      - a wrapper around one bool() function  (leaf)
*     2  unit_test    - one named test (a group of asserts)  (interior)
*     3  test_block   - a section: a group of unit tests     (interior)
*     4  test_module  - a module: a group of blocks          (interior)
*     5  test_suite   - the whole run: a group of modules    (interior)
*
* ENRICHED AUTHORING
* ------------------
*   module_spec / block_spec / test_spec are plain-data descriptions of a
* module's tests (each test carries a name, a descriptor, and its bool()
* pointer).  build_enriched_tree() lowers a module_spec, or a run of one, into
* a six-kind test_tree, each test_fn leaf carrying its function's verdict, so
* the forest carries both structure and verdicts with per-node metadata.
* A runner then hands that same spec to a report_builder for the PDF (name
* -> unit header, descriptor -> the unit's assertion line).
*
* RUNNER BRIDGE (the two views of one spec)
* -----------------------------------------
*   The one-call runners that lower a spec into both framework models live
* here too.  They were factored out into test_spec_runner.hpp while that stayed
* a separate file; that header is now a thin shim onto this one.  run_module /
* run_suite build the six-kind tree and describe it (view 1: structure +
* per-node metadata) and project the same spec onto a report_builder feeding
* the console and an optional PDF (view 2: the roll-up the document renders).
* describe_tree / tree_summary / drive_report are the lower-level pieces, so a
* runner can compose its own flow.
*
* ONE RUN, COUNTED CHECKS
* -----------------------
*   The runners run each test once (run_module_tests, a test_run per test) and
* build the tree, the report and the |...| table from that run. run_test
* installs the C face's check sink (test_suite.h) for the test's length, so
* its D_TEST_REQUIRE, D_TEST_EXPECT, D_TEST_SKIP and D_TEST_NOTE are counted
* and kept as a C suite counts and keeps them: a failed expectation fails the
* test, a test with no check is one check of its return, and a skip is
* neither passed nor failed. Each report row carries its test's count, so the
* report's assertion figures are the checks the suite made. Every runner
* links DTest's C face, djinterp_c_test, for the sink.
*
*   Bringing the runners here means this header now pulls in the report / PDF
* stack (test_report_runner.hpp) - the reporter is no longer opt-in per
* translation unit.  A consumer that wants only the kinds / factories / handler
* and not the reporter should include the granular headers it needs
* (test_kind.hpp, test_object.hpp, test_tree.hpp, test_handler.hpp) directly.
*
* PORTABILITY
* -----------
*   C++11 minimum for the authoring surface, the tree, and the handler.  The
* report bridge rides the pdf stack's C++17 gate: below C++17 the document is
* simply skipped and a run stays console-only (see test_report_runner.hpp).
* Uses env.h for version detection and djinterp.hpp for namespace macros and
* constexpr support.
*
* HOW TO USE
* ----------
*   A suite lists its tests as a module_spec of block_specs of test_specs
* (Sections 2 to 7 of docs/djinterp_testing.html), and its runner hands the spec
* over:
*
*     int main()
*     {
*         return run_module(counter_spec(), "test_counter");
*     }
*
*   run_suite runs several modules as one; build_enriched_tree and describe_tree
* are the lower-level pieces.
*
* OPTIONS
* -------
*   A test_option_set (test_options.hpp), whose defaults come from
* default_test_options(). run_module and run_suite take one, and the console and
* PDF reports follow it: colour, timing and its unit, stopping early, the
* filter, the results table, repeating and the update mode run as the C
* face's do. parse_command_line reads the C face's flags into one, and the
* argv overloads of run_module and run_suite are whole runners.
*
* CONFIGURATION
* -------------
*   None of its own: the options' defaults are the C face's knobs
* (cfg_test_suite.h), read where test_options.hpp builds them.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_defaults.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.26
*                                                            revised: 2026.12.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    TEST METADATA TYPE (tag lists)
      ------------------------------

II.   TEST METADATA HELPERS
      ---------------------

III.  BUILT-IN KIND CONSTANTS
      -----------------------

IV.   DEFAULT KIND SET
      ----------------

V.    NODE METADATA HELPERS
      ---------------------

VI.   CONVENIENCE OBJECT FACTORIES (stamp name + descriptor)
      ------------------------------------------------------

VII.  ENRICHED-TREE AUTHORING (module_spec -> six-kind test_tree)
      -----------------------------------------------------------

VIII. TEST-RECORDING HELPERS
      ----------------------

IX.   NUMBERED-LEAF NODE TEMPLATE
      ---------------------------

X.    VALUE-TAGGED EVENT TAGS
      -----------------------

XI.   DEFAULT TEST HANDLER (THRESHOLD-FILTERED)
      -----------------------------------------

XII.  STATUS LABEL                (status_word)
      -----------------------------------------

XIII. TREE VIEW                   (describe_tree, tree_summary)
      ---------------------------------------------------------

XIV.  REPORT VIEW                 (drive_report)
      ------------------------------------------

XV.   ENTRY POINTS                (run_module, run_suite)
XVI.  COMMAND LINE                (parse_command_line, the argv runners)
      ---------------------------------------------------
*/

#ifndef DJINTERP_TEST_DEFAULTS_HPP
#define DJINTERP_TEST_DEFAULTS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but
// core/container/tree/nary/nary_tree.hpp, which it reaches, needs C++17
// (lowered from C++20 by round 3's lane 2). The owner's ruling: compile at
// every level first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::lower_bound, std::max
#include <atomic>       // std::atomic, std::memory_order_acquire
#include <cstddef>      // std::size_t
#include <cstdio>       // std::printf, std::fputs, stdout
#include <string>       // std::string, std::to_string
#include <type_traits>  // unused here
#include <utility>      // unused here
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"             // framework root
#include "../../../c/util/timer/timer.h"        // d_clock_ns
#include "../c/test_suite.h"                     // dj_test_check_sink,
                                                 // the display width
#include "./test_common.hpp"                     // DTestTypeId, test_status,
                                                 // skipped
#include "./test_event.hpp"                      // basic_test
#include "./test_handler.hpp"                    // DTestPrinter, test_handler
#include "./test_options.hpp"                    // test_option_set, word
#include "./test_printer.hpp"                    // DTestPrinter, pass_rate,
                                                 // print_node
#include "./test_object.hpp"                     // basic_test, make_interior,
                                                 // status_type
#include "./test_callable.hpp"                   // deferred thunk table (the
                                                 // test_fn leaves)
#include "./test_kind.hpp"                       // test_kind record + kind-set
                                                 // + resolved queries
#include "./test_tree.hpp"                       // rank-checked forest
                                                 // (supersedes retired
                                                 // test_type.hpp)
#include "./output/test_report_runner.hpp"       // report_builder - the report
                                                 // / PDF view the
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int8_t,
                                                       // int16_t,
                                             // int32_t, int64_t, ...
                                     //   run_module / run_suite bridge drives
                                     //   (formerly reached via
                                     //   test_spec_runner.hpp)


NS_DJINTERP
NS_TEST

///////////////////////////////////////////////////////////////////////////////
///                I.   TEST METADATA TYPE                                   ///
///////////////////////////////////////////////////////////////////////////////

// test_metadata_type
//   type: a sorted vector of tag strings - a convenience container for the
// optional "tags" a node may carry (labels, categories, owners) alongside
// its "name" / "descriptor" entries.  The sorted invariant is maintained by
// the insertion helpers below.  (This is NOT an option slot: the test_option
// enum carries rendering / packaging knobs only.)
using test_metadata_type = std::vector<std::string>;


///////////////////////////////////////////////////////////////////////////////
///                II.  TEST METADATA HELPERS                                ///
///////////////////////////////////////////////////////////////////////////////

// metadata_insert
//   function: inserts a tag into a sorted metadata vector
// at its sorted position.  Duplicates are silently ignored.
inline
void metadata_insert(
    test_metadata_type& _meta,
    const std::string&  _tag
)
{
    auto pos = std::lower_bound(_meta.begin(),
                                _meta.end(),
                                _tag);

    // skip duplicate
    if ( (pos != _meta.end()) &&
         (*pos == _tag) )
    {
        return;
    }

    _meta.insert(pos, _tag);

    return;
}

// metadata_contains
//   function: returns true if _tag is present in the sorted
// metadata vector.  Uses binary search.
inline
bool metadata_contains(
    const test_metadata_type& _meta,
    const std::string&        _tag
)
{
    return std::binary_search(_meta.begin(),
                              _meta.end(),
                              _tag);
}

// metadata_remove
//   function: removes _tag from the sorted metadata vector.
// Returns true if the tag was found and removed.
inline
bool metadata_remove(
    test_metadata_type& _meta,
    const std::string&  _tag
)
{
    auto pos = std::lower_bound(_meta.begin(),
                                _meta.end(),
                                _tag);

    if ( (pos == _meta.end()) ||
         (*pos != _tag) )
    {
        return false;
    }

    _meta.erase(pos);

    return true;
}


///////////////////////////////////////////////////////////////////////////////
///                III. BUILT-IN KIND CONSTANTS                              ///
///////////////////////////////////////////////////////////////////////////////
//
//   Six kinds, ranked lowest to highest.  The two leaves (assert, test_fn)
// carry work; the four interior kinds carry structure.  Rank monotonicity
// (child rank <= parent rank) plus the leaf flag is what test_tree's
// append_child enforces, so the nesting
//
//     test_suite > test_module > test_block > unit_test > {test_fn, assert}
//
// is structural, not merely conventional.  The prior names (D_TEST_KIND_TEST,
// D_TEST_KIND_MODULE) are kept as aliases so existing call sites keep
// compiling against the renamed unit_test / test_module ids.

// D_TEST_KIND_ASSERT
//   constant: id for a single boolean assertion.  Rank 0, leaf.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_ASSERT      = 0;

// D_TEST_KIND_TEST_FN
//   constant: id for a wrapper around one bool() test function.  Rank 1,
// leaf.  This is the "fancy wrapper to a test function pointer" - the leaf
// whose verdict is the value the wrapped function returns.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_TEST_FN     = 1;

// D_TEST_KIND_UNIT_TEST
//   constant: id for one named unit test (a logical group of assertions,
// typically the body of one tests_* function).  Rank 2, interior.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_UNIT_TEST   = 2;

// D_TEST_KIND_TEST_BLOCK
//   constant: id for a test block - a named section grouping unit tests.
// Rank 3, interior.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_TEST_BLOCK  = 3;

// D_TEST_KIND_TEST_MODULE
//   constant: id for a test module - a group of blocks covering one header.
// Rank 4, interior.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_TEST_MODULE = 4;

// D_TEST_KIND_TEST_SUITE
//   constant: id for the whole run - a group of modules.  Rank 5, interior,
// top of the hierarchy.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_TEST_SUITE  = 5;

// D_TEST_KIND_COUNT
//   constant: number of built-in kind constants.
D_STATIC_CONSTEXPR std::size_t  D_TEST_KIND_COUNT       = 6;

// ---- back-compat aliases (old spellings -> new ids) ----

// D_TEST_KIND_TEST
//   alias: the pre-rename spelling of D_TEST_KIND_UNIT_TEST.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_TEST        = D_TEST_KIND_UNIT_TEST;

// D_TEST_KIND_MODULE
//   alias: the pre-rename spelling of D_TEST_KIND_TEST_MODULE.
D_STATIC_CONSTEXPR DTestTypeId D_TEST_KIND_MODULE     = D_TEST_KIND_TEST_MODULE;


///////////////////////////////////////////////////////////////////////////////
///                IV.  DEFAULT KIND SET                                     ///
///////////////////////////////////////////////////////////////////////////////

// default_test_kinds
//   function: the framework's default six-record kind set, ranked lowest to
// highest, ready to seed a test_tree so its rank-checked append_child
// structurally enforces suite > module > block > unit_test > {test_fn,
// assert}.  Returned as a flat std::vector<test_kind> - the resolved-query
// free functions in test_kind.hpp (rank_of / is_leaf / name_of /
// can_be_child_of) accept any range of records, so this drops straight into
// test_tree<basic_test>(default_test_kinds()).  default_options is left null
// on every record; a caller that wants per-kind rendering defaults owns a
// test_option_set and points the record at it.
D_INLINE
std::vector<test_kind> default_test_kinds()
{
    std::vector<test_kind> kinds;

    kinds.reserve(D_TEST_KIND_COUNT);

    kinds.push_back(
        make_test_kind(D_TEST_KIND_ASSERT,      "assert",      0, true));
    kinds.push_back(
        make_test_kind(D_TEST_KIND_TEST_FN,     "test_fn",     1, true));
    kinds.push_back(
        make_test_kind(D_TEST_KIND_UNIT_TEST,   "unit_test",   2, false));
    kinds.push_back(
        make_test_kind(D_TEST_KIND_TEST_BLOCK,  "test_block",  3, false));
    kinds.push_back(
        make_test_kind(D_TEST_KIND_TEST_MODULE, "test_module", 4, false));
    kinds.push_back(
        make_test_kind(D_TEST_KIND_TEST_SUITE,  "test_suite",  5, false));

    return kinds;
}

// DEnrichedTree
//   type: the framework's default enriched forest - a test_tree of basic_test
// nodes classified by the six default kinds.  Named here (rather than in
// test_tree.hpp) because it needs basic_test and the default kind set, both
// of which land in this header.
using DEnrichedTree = test_tree<basic_test>;

// make_enriched_tree
//   function: a test_tree seeded with default_test_kinds(), so every
// append_child is rank/leaf checked against the six-kind vocabulary.
D_INLINE
DEnrichedTree make_enriched_tree()
{
    return DEnrichedTree(default_test_kinds());
}


///////////////////////////////////////////////////////////////////////////////
///                V.   NODE METADATA HELPERS                                ///
///////////////////////////////////////////////////////////////////////////////
//   Presentation metadata is per-NODE, carried on basic_test's DTestMetadata
// container - never an option slot.  These two helpers are the canonical way
// to stamp / read the "name" and "descriptor" every factory below writes.

// set_identity
//   helper: writes the "name" and (when non-null) "descriptor" metadata
// entries onto a node.  The single choke point every factory routes through,
// so the two keys are spelled once.
D_INLINE
void set_identity(
    basic_test& _node,
    const char* _name,
    const char* _descriptor = nullptr
)
{
    if (_name != nullptr)
    {
        _node.metadata().set("name", _name);
    }

    if (_descriptor != nullptr)
    {
        _node.metadata().set("descriptor", _descriptor);
    }

    return;
}

// node_name / node_descriptor
//   helpers: read the "name" / "descriptor" back out (empty string if unset).
D_INLINE
std::string node_name(
    const basic_test& _node
)
{
    return _node.metadata().get("name");
}

D_INLINE
std::string node_descriptor(
    const basic_test& _node
)
{
    return _node.metadata().get("descriptor");
}


///////////////////////////////////////////////////////////////////////////////
///                VI.  CONVENIENCE OBJECT FACTORIES                         ///
///////////////////////////////////////////////////////////////////////////////

//   Every factory routes its name / descriptor through set_identity, so the
// two presentation keys are spelled in exactly one place (section V).  The
// two leaves take a result; the four interior nodes are born pending and are
// resolved by their descendants once the tree is walked.

// make_assert
//   function: an assertion-level leaf (rank 0).  Stamps "name" and (when
// given) "descriptor", plus the optional pass / fail message strings.  Not
// D_CONSTEXPR / D_NOEXCEPT: populating the metadata container may allocate.
D_INLINE
basic_test make_assert(
    bool        _result,
    const char* _name = nullptr,
    const char* _descriptor = nullptr,
    const char* _message_pass = nullptr,
    const char* _message_fail = nullptr
)
{
    basic_test t(D_TEST_KIND_ASSERT, _result);

    set_identity(t, _name, _descriptor);

    if (_message_pass != nullptr)
    {
        t.metadata().set("message_pass", _message_pass);
    }
    if (_message_fail != nullptr)
    {
        t.metadata().set("message_fail", _message_fail);
    }

    return t;
}

// make_test_fn
//   function: a test_fn-level leaf (rank 1) - the "fancy wrapper around one
// bool() function".  Its verdict is _result, i.e. what the wrapped function
// returned.  Stamps "name" and (when given) "descriptor".
D_INLINE
basic_test make_test_fn(
    bool        _result,
    const char* _name = nullptr,
    const char* _descriptor = nullptr
)
{
    basic_test t(D_TEST_KIND_TEST_FN, _result);

    set_identity(t, _name, _descriptor);

    return t;
}

// make_unit_test
//   function: a unit_test-level interior node (rank 2) - one named test (the
// body of one tests_* function), grouping its assertions or its test_fn leaf.
D_INLINE
basic_test make_unit_test(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    basic_test t = make_interior(D_TEST_KIND_UNIT_TEST, _name);

    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor", _descriptor);
    }

    return t;
}

// make_test_block
//   function: a test_block-level interior node (rank 3) - a named section
// grouping unit tests (one translation unit's worth of them).
D_INLINE
basic_test make_test_block(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    basic_test t = make_interior(D_TEST_KIND_TEST_BLOCK, _name);

    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor", _descriptor);
    }

    return t;
}

// make_test_module
//   function: a test_module-level interior node (rank 4) - a group of blocks
// covering one header / subsystem.
D_INLINE
basic_test make_test_module(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    basic_test t = make_interior(D_TEST_KIND_TEST_MODULE, _name);

    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor", _descriptor);
    }

    return t;
}

// make_test_suite
//   function: the test_suite root (rank 5) - the whole run, a group of
// modules; the intended argument to test_tree::add_root.
D_INLINE
basic_test make_test_suite(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    basic_test t = make_interior(D_TEST_KIND_TEST_SUITE, _name);

    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor", _descriptor);
    }

    return t;
}

// ---- back-compat spellings (old factory names -> new nodes) ----

// make_test_case
//   alias factory: the pre-rename spelling for a unit_test interior node.
D_INLINE
basic_test make_test_case(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    return make_unit_test(_name, _descriptor);
}

// make_module
//   alias factory: the pre-rename spelling for a test_module interior node.
D_INLINE
basic_test make_module(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    return make_test_module(_name, _descriptor);
}

// ---- the template string ----
D_STATIC const char* const D_TEST_TPL_MASTER_SUITE =
    "============================================"
    "====================================\n"
    "  TESTING:     %module_name%\n"
    "============================================"
    "====================================\n"
    "  description: %module_description%\n"
    "  path:        %module_path%\n"
    "  date/time:   %timestamp_start%\n"
    "============================================"
    "====================================\n"

    "\n"

    "--------------------------------------------"
    "------------------------------------\n"
    "  MODULE: %description_short%\n"
    "  %description_long%\n"
    "--------------------------------------------"
    "------------------------------------\n"

    "\n"

    "%test_modules%"

    "\n"

    "--------------------------------------------"
    "------------------------------------\n"
    "  COMPREHENSIVE TEST RESULTS\n"
    "--------------------------------------------"
    "------------------------------------\n"

    "  MODULE SUMMARY:\n"
    "    Modules Tested:       %modules_tested%\n"
    "    Modules Passed:       %modules_passed%\n"
    "    Module Success Rate:  %modules_percent%\n"

    "\n"

    "  ASSERTION SUMMARY:\n"
    "    Total Assertions:     %asserts_total%\n"
    "    Assertions Passed:    %asserts_passed%\n"
    "    Assertions Failed:    %asserts_failed%\n"
    "    Assertion Pass Rate:  %asserts_percent%\n"

    "\n"

    "  UNIT TEST SUMMARY:\n"
    "    Total Unit Tests:     %tests_total%\n"
    "    Unit Tests Passed:    %tests_passed%\n"
    "    Unit Tests Failed:    %tests_failed%\n"
    "    Unit Test Pass Rate:  %tests_percent%\n"

    "\n"

    "  EXECUTION TIME:\n"
    "    Total Time:           %time_total%\n"

    "--------------------------------------------"
    "------------------------------------\n"

    "\n"

    "============================================"
    "====================================\n"
    "  MODULE RESULTS: %module_name%\n"
    "============================================"
    "====================================\n"
    "  Assertions: %asserts_passed% / %asserts_total%"
    " (%asserts_percent%)\n"
    "  Unit Tests: %tests_passed% / %tests_total%"
    " (%tests_percent%)\n"
    "  Status:     %has_passed%\n"
    "============================================"
    "====================================\n";


///////////////////////////////////////////////////////////////////////////////
///                VII. ENRICHED-TREE AUTHORING                             ///
///////////////////////////////////////////////////////////////////////////////
//
//   The plain bool() test functions become a rank-checked forest of kinded,
// metadata-carrying nodes in two moves: describe the shape as plain data
// (module_spec / block_spec / test_spec - trivially constructible aggregates
// of string literals and function pointers), then lower that data into a
// six-kind test_tree.  The lowering stamps a "name" and a "descriptor" onto
// every node and records each test function's verdict on a test_fn leaf,
// from one run of the module (run_module_tests).  The very same run is what
// a runner hands to a report_builder for the PDF - so the tree and the
// document are two views of one description and one run, and the name /
// descriptor reach both.
//
//   A tests_* function returns a single aggregate bool, and its checks are
// counted by run_test (below) for the report; in the tree each maps to one
// unit_test wrapping one test_fn leaf carrying its verdict.  The assert leaf
// (rank 0) is a valid child of unit_test; make_assert builds one directly.

// test_fn_ptr
//   type: the signature every unit test presents - a nullary predicate
// returning true iff all its checks passed.  Mirrors the report runner's
// DTestPredicateFn (test_report_runner.hpp, pulled in above); kept as a local
// spelling so the authoring aggregates below read without a cross-header type.
using test_fn_ptr = bool (*)();

// test_spec
//   aggregate: one unit test - a name, a descriptor, and the predicate to
// run.  Lowered to a unit_test node wrapping a test_fn leaf.  In all three
// specs the names default to "" and test_spec's fn to nullptr, so a spec
// declared without braces is empty rather than indeterminate.
struct test_spec
{
    const char* name       = "";
    const char* descriptor = "";
    test_fn_ptr fn         = nullptr;
};

// block_spec
//   aggregate: a named section grouping unit tests.  Lowered to a test_block
// node.
struct block_spec
{
    const char*            name       = "";
    const char*            descriptor = "";
    std::vector<test_spec> tests;
};

// module_spec
//   aggregate: one header's worth of blocks.  Lowered to a test_module node.
struct module_spec
{
    const char*             name       = "";
    const char*             descriptor = "";
    std::vector<block_spec> blocks;
};

// test_run
//   aggregate: what one run of a test function gave: its status (passed,
// failed or skipped), the checks it made, counted as the C face counts them,
// how many of those failed, and what it said, in order (each failed check as
// "FAIL file:line: text", a skip's reason, its notes).  run_test makes one,
// and every view of a run is built from these, so a test runs once.  A timed
// run carries its time; a test the run stopped before is not run, and stays
// pending; a test the options' filter leaves out is not selected, and no
// view shows it; and the checks that rewrote their expected text are
// counted.
struct test_run
{
    test_status              status         = test_status::pending;
    std::size_t              checks         = 0;
    std::size_t              checks_failed  = 0;
    std::vector<std::string> said;
    bool                     timed          = false;
    double                   elapsed_ns     = 0.0;
    bool                     not_run        = false;
    bool                     selected       = true;
    std::size_t              checks_updated = 0;

    // passed
    //   true iff the test passed.
    D_NODISCARD bool passed() const D_NOEXCEPT
    {
        return (status == test_status::passed);
    }
};

// module_run
//   aggregate: a module_spec's tests, each run once: a test_run per test, per
// block, in the spec's order.  It refers to its spec, which must outlive it.
struct module_run
{
    const module_spec*                 module = nullptr;
    std::vector<std::vector<test_run>> blocks;
};

// test_run_control
//   aggregate: what carries from one test of a run to the next, across every
// module the run holds: the tests failed so far, and whether the run has
// stopped, by the options' stop_on_failure or max_failures, or by a test's
// d_test_suite_stop.
struct test_run_control
{
    std::size_t failures = 0;
    bool        stopped  = false;
};

namespace internal
{
    // test_run_tally
    //   the check sink's context while run_test runs one test.  A thread the
    // test starts may check too, so the counts are atomic and the lines are
    // taken under a lock; the test joins its threads before it returns, which
    // is when run_test reads them.
    struct test_run_tally
    {
        std::atomic<std::size_t> checks;
        std::atomic<std::size_t> failed;
        std::atomic_flag         lock;
        bool                     skipped;
        std::vector<std::string> said;

        test_run_tally()
            : checks(0),
              failed(0),
              skipped(false),
              said()
        {
            lock.clear();
        }

        // say
        //   keeps a line, and marks the test skipped if _skip.
        void say(
            std::string _line,
            bool        _skip
        )
        {
            while (lock.test_and_set(std::memory_order_acquire))
            {
                // another thread of the test is saying something
            }

            said.push_back(static_cast<std::string&&>(_line));

            if (_skip)
            {
                skipped = true;
            }

            lock.clear(std::memory_order_release);

            return;
        }
    };

    // test_run_check / test_run_skip / test_run_note
    //   the check sink's three functions: a check is counted, and a failed
    // one kept as a line; a skip and a note are kept as lines.
    inline
    void test_run_check(
        void*       _context,
        bool        _result,
        const char* _text,
        const char* _message,
        const char* _file,
        int         _line
    )
    {
        test_run_tally* const tally = static_cast<test_run_tally*>(_context);

        tally->checks.fetch_add(1, std::memory_order_relaxed);

        if (_result)
        {
            return;
        }

        tally->failed.fetch_add(1, std::memory_order_relaxed);

        std::string line("FAIL ");

        if (_file != nullptr)
        {
            line += _file;
            line += ':';
            line += std::to_string(_line);
            line += ": ";
        }

        line += (_text != nullptr) ? _text : "";

        if (_message != nullptr)
        {
            line += " - ";
            line += _message;
        }

        tally->say(static_cast<std::string&&>(line), false);

        return;
    }

    inline
    void test_run_skip(
        void*       _context,
        const char* _reason
    )
    {
        static_cast<test_run_tally*>(_context)->say(
            std::string("skipped: ") +
                ((_reason != nullptr) ? _reason : "no reason given"),
            true);

        return;
    }

    inline
    void test_run_note(
        void*       _context,
        const char* _text
    )
    {
        static_cast<test_run_tally*>(_context)->say(
            std::string((_text != nullptr) ? _text : ""),
            false);

        return;
    }

    // test_run_sink_guard
    //   installs a check sink for its scope, and gives back the one it found
    // when the scope ends, the test having returned or thrown.
    class test_run_sink_guard
    {
    public:
        explicit test_run_sink_guard(
            const dj_test_check_sink* _sink
        )
            : m_previous(d_test_suite_set_check_sink(_sink))
        {}

        ~test_run_sink_guard()
        {
            d_test_suite_set_check_sink(m_previous);
        }

        test_run_sink_guard(const test_run_sink_guard&)            = delete;
        test_run_sink_guard& operator=(const test_run_sink_guard&) = delete;

    private:
        const dj_test_check_sink* m_previous;
    };
}

// run_test
//   function: runs one test function once, with a check sink installed for
// its length (test_suite.h), so its D_TEST_REQUIRE, D_TEST_EXPECT,
// D_TEST_SKIP and D_TEST_NOTE are counted and kept as a C suite counts and
// keeps them, and returns what it gave.  As in a C suite: returning false
// fails the test unless a check already did, a failed D_TEST_EXPECT fails it
// whatever it returns, a test that made no check is one check of its return,
// and a skip is neither passed nor failed.  A spec row with no function
// fails, as one failed check.
inline
test_run run_test(
    const test_spec& _test,
    bool             _timed = false
)
{
    test_run run;

    run.timed = _timed;

    // a row with no function fails its test
    if (_test.fn == nullptr)
    {
        run.status        = test_status::failed;
        run.checks        = 1;
        run.checks_failed = 1;
        run.said.push_back("FAIL no test function");

        return run;
    }

    internal::test_run_tally tally;

    const dj_test_check_sink sink = { &internal::test_run_check,
                                      &internal::test_run_skip,
                                      &internal::test_run_note,
                                      &tally };

    bool           returned = false;
    const size_t   updated  = d_test_suite_updated_count();
    const uint64_t started  = (_timed) ? d_clock_ns() : 0u;

    {
        internal::test_run_sink_guard guard(&sink);

        returned = _test.fn();
    }

    // the test's time, and the expected texts it rewrote
    if (_timed)
    {
        const uint64_t ended = d_clock_ns();

        run.elapsed_ns = (ended >= started)
                             ? static_cast<double>(ended - started)
                             : 0.0;
    }

    run.checks_updated = d_test_suite_updated_count() - updated;
    run.checks        = tally.checks.load(std::memory_order_relaxed);
    run.checks_failed = tally.failed.load(std::memory_order_relaxed);
    run.said          = static_cast<std::vector<std::string>&&>(tally.said);

    // returning false fails the test, unless a check already did; a test
    // that made no check, and was not skipped, is one check of its return
    if ( (!returned) &&
         (run.checks_failed == 0) )
    {
        ++run.checks;
        ++run.checks_failed;
        run.said.push_back("FAIL the test returned false");
    }
    else if ( (returned)         &&
              (run.checks == 0)  &&
              (!tally.skipped) )
    {
        run.checks = 1;
    }

    // a skip is neither passed nor failed, as in a C suite
    run.status = (tally.skipped)          ? test_status::skipped
               : (run.checks_failed != 0) ? test_status::failed
                                          : test_status::passed;

    return run;
}

namespace internal
{
    // test_selected
    //   whether a filter selects a test: as the C face's --filter, by its
    // "module/block/test" path.  An empty filter selects every test.
    inline
    bool test_selected(
        const std::string& _filter,
        const char*        _module,
        const char*        _block,
        const char*        _test
    )
    {
        if (_filter.empty())
        {
            return true;
        }

        const std::string path = std::string((_module != nullptr) ? _module
                                                                  : "") +
                                 "/" + ((_block != nullptr) ? _block : "") +
                                 "/" + ((_test != nullptr) ? _test : "");

        return (path.find(_filter) != std::string::npos);
    }

    // block_selected / run_selected
    //   whether a block of a run, or the run, holds a test the filter
    // selected: a heading with none beneath it is left out of every view.
    inline
    bool block_selected(
        const module_run& _run,
        std::size_t       _block
    )
    {
        std::size_t ti = 0;

        for (ti = 0; ti < _run.blocks[_block].size(); ++ti)
        {
            if (_run.blocks[_block][ti].selected)
            {
                return true;
            }
        }

        return false;
    }

    inline
    bool run_selected(
        const module_run& _run
    )
    {
        std::size_t bi = 0;

        for (bi = 0; bi < _run.blocks.size(); ++bi)
        {
            if (block_selected(_run, bi))
            {
                return true;
            }
        }

        return false;
    }
}

// run_module_tests
//   function: runs every test of a module_spec once, in order (run_test), as
// the options say: those the filter selects, timed when they ask, until the
// run stops, with the update mode set for the run's length; and returns the
// runs.  _control carries the failures and the stop from module to module.
// The tree, the report and the |...| table are all built from what it
// returns.
inline
module_run run_module_tests(
    const module_spec&     _module,
    const test_option_set& _opts,
    test_run_control&      _control
)
{
    module_run run;

    run.module = &_module;
    run.blocks.resize(_module.blocks.size());

    const bool timed      = show_timing(_opts);
    const bool update_was = d_test_suite_set_update_default(run_update(_opts));

    // a stop left from before is not this run's
    (void)d_test_suite_take_stop();

    std::size_t bi = 0;
    for (bi = 0; bi < _module.blocks.size(); ++bi)
    {
        const block_spec& b = _module.blocks[bi];

        run.blocks[bi].reserve(b.tests.size());

        std::size_t ti = 0;
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            test_run one;

            // a test the filter leaves out; one the run stopped before
            if (!internal::test_selected(run_filter(_opts),
                                         _module.name,
                                         b.name,
                                         b.tests[ti].name))
            {
                one.selected = false;
            }
            else if (_control.stopped)
            {
                one.not_run = true;
            }
            else
            {
                one = run_test(b.tests[ti], timed);

                // a test that asked for the stop, or enough failures
                if (d_test_suite_take_stop())
                {
                    _control.stopped = true;
                }

                if (one.status == test_status::failed)
                {
                    ++_control.failures;

                    if ( (stop_on_failure(_opts)) ||
                         ( (max_failures(_opts) != 0) &&
                           (_control.failures >= max_failures(_opts)) ) )
                    {
                        _control.stopped = true;
                    }
                }
            }

            run.blocks[bi].push_back(static_cast<test_run&&>(one));
        }
    }

    (void)d_test_suite_set_update_default(update_was);

    return run;
}

// run_module_tests (one module, the default options)
//   convenience overload: one module, run as the framework's defaults - the
// build's knobs - say.
inline
module_run run_module_tests(
    const module_spec& _module
)
{
    test_run_control control;

    return run_module_tests(_module, default_test_options(), control);
}

// build_module_subtree
//   function: lowers a module run (run_module_tests) into _tree beneath
// _parent (normally the suite root), creating test_module > test_block >
// unit_test > test_fn nodes, stamping name + descriptor at every level, each
// test_fn leaf carrying its test's verdict from the run, which runs nothing
// again.  Every insertion goes through the tree's rank-checked append_child,
// so the nesting is validated, not assumed.  Returns the new test_module node
// (nullptr if _parent was rejected).
inline
DEnrichedTree::node_type* build_module_subtree(
    DEnrichedTree&            _tree,
    DEnrichedTree::node_type* _parent,
    const module_run&         _run
)
{
    const module_spec& _module = *_run.module;

    DEnrichedTree::node_type* mod =
        _tree.append_child(_parent,
                           make_test_module(_module.name, _module.descriptor));

    if (mod == nullptr)
    {
        return nullptr;
    }

    std::size_t bi = 0;
    for (bi = 0; bi < _module.blocks.size(); ++bi)
    {
        const block_spec& b = _module.blocks[bi];

        // a block the filter emptied is left out
        if (!internal::block_selected(_run, bi))
        {
            continue;
        }

        DEnrichedTree::node_type* blk =
            _tree.append_child(mod, make_test_block(b.name, b.descriptor));

        if (blk == nullptr)
        {
            continue;
        }

        std::size_t ti = 0;
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            const test_spec& t = b.tests[ti];

            // a test the filter left out
            if (!_run.blocks[bi][ti].selected)
            {
                continue;
            }

            DEnrichedTree::node_type* ut =
                _tree.append_child(blk,
                                   make_unit_test(t.name, t.descriptor));

            if (ut == nullptr)
            {
                continue;
            }

            // the run's verdict; a skip is not a failure, a test not run no
            // pass
            const bool verdict =
                ( (_run.blocks[bi][ti].status != test_status::failed) &&
                  (!_run.blocks[bi][ti].not_run) );

            _tree.append_child(ut,
                               make_test_fn(verdict, t.name, t.descriptor));
        }
    }

    return mod;
}

// build_module_subtree (from a spec)
//   convenience overload: runs the spec's tests once (run_module_tests), then
// lowers that run.
inline
DEnrichedTree::node_type* build_module_subtree(
    DEnrichedTree&            _tree,
    DEnrichedTree::node_type* _parent,
    const module_spec&        _module
)
{
    return build_module_subtree(_tree,
                                _parent,
                                run_module_tests(_module));
}

// build_enriched_tree
//   function: the whole-run entry point.  Seeds a fresh six-kind tree, roots
// it at a test_suite carrying its own name + descriptor, lowers every module
// beneath it, and returns the built tree.  Running each predicate as it
// lowers means the returned tree is already evaluated: count_passed() /
// all_passed() are meaningful the instant it returns.
inline
DEnrichedTree build_enriched_tree(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<module_spec>& _modules
)
{
    DEnrichedTree tree = make_enriched_tree();

    DEnrichedTree::node_type* suite =
        tree.add_root(make_test_suite(_suite_name, _suite_descriptor));

    std::size_t i = 0;
    for (i = 0; i < _modules.size(); ++i)
    {
        build_module_subtree(tree, suite, _modules[i]);
    }

    return tree;
}

// build_enriched_tree (from runs)
//   the same whole-run tree, lowered from modules already run
// (run_module_tests), so nothing runs again.
inline
DEnrichedTree build_enriched_tree(
    const char*                    _suite_name,
    const char*                    _suite_descriptor,
    const std::vector<module_run>& _runs
)
{
    DEnrichedTree tree = make_enriched_tree();

    DEnrichedTree::node_type* suite =
        tree.add_root(make_test_suite(_suite_name, _suite_descriptor));

    std::size_t i = 0;
    for (i = 0; i < _runs.size(); ++i)
    {
        build_module_subtree(tree, suite, _runs[i]);
    }

    return tree;
}

// build_enriched_tree (single module)
//   convenience overload: a suite of exactly one module.
inline
DEnrichedTree build_enriched_tree(
    const char*        _suite_name,
    const char*        _suite_descriptor,
    const module_spec& _module
)
{
    return build_enriched_tree(_suite_name,
                               _suite_descriptor,
                               std::vector<module_spec>(1, _module));
}


///////////////////////////////////////////////////////////////////////////////
///                VIII. TEST-RECORDING HELPERS                             ///
///////////////////////////////////////////////////////////////////////////////
//   These bridges run a leaf assertion through the handler so the
// session counters stay authoritative - no shadow accounting on
// the call site.  They replace ad-hoc per-translation-unit macros
// and give every test file a uniform, debuggable entry point.

// status_for
//   helper: maps a boolean result to test_status::passed or
// test_status::failed.  Other statuses are reachable via the
// explicit record_status() entry point.
D_CONSTEXPR_INLINE
test_status status_for(
    bool _ok
) D_NOEXCEPT
{
    return _ok ? test_status::passed
               : test_status::failed;
}

// record_assertion
//   helper: appends an assertion-level basic_test to the handler's
// internal sink AND advances the handler's counters via
// test_handler::record.  One source of truth for the "did this
// assertion pass?" signal - both the printed leaf and the counter
// tally come from the same expression.
template<typename Handler>
inline
void record_assertion(
    Handler&    _handler,
    bool        _ok,
    const char* _name,
    const char* _msg_pass = nullptr,
    const char* _msg_fail = nullptr
)
{
    _handler.push_assertion(make_assert(_ok, _name, _msg_pass, _msg_fail));
    _handler.record(status_for(_ok));
    return;
}

// record_status
//   helper: variant for non-boolean outcomes (skip / error /
// pending).  Appends a basic_test stamped with the requested
// status to the handler's internal sink and forwards to the
// handler's counter.
template<typename Handler>
inline
void record_status(
    Handler&    _handler,
    test_status _status,
    const char* _name
)
{
    basic_test t = make_assert(false, _name);
    t.set_status(static_cast<basic_test::status_type>(_status));
    _handler.push_assertion(t);
    _handler.record(_status);
    return;
}


// DUnitTestTally
//   struct: per-suite summary of "unit tests" - each unit test
// is one logical grouping of assertions, typically the body of
// one test_array_* function.  Distinct from the handler's
// DSessionResult, which counts at assertion granularity.
struct DUnitTestTally
{
    std::size_t total;
    std::size_t passed;
    std::size_t failed;

    DUnitTestTally() D_NOEXCEPT
        : total(0),
          passed(0),
          failed(0)
    {}

    // pass_rate
    //   returns the pass percentage on [0.0, 100.0].
    double pass_rate() const D_NOEXCEPT
    {
        return (total == 0)
                   ? 0.0
                   : (100.0 *
                        static_cast<double>(passed) /
                        static_cast<double>(total));
    }
};


// run_unit_test
//   helper: runs a unit-test functor, observing the handler's
// fail/error counters across the call to decide whether the
// unit test as a whole passed (delta zero) or failed (any new
// failures or errors).  Records the unit test as a test_fn-kind
// leaf in the handler's sink for printer rendering and updates
// the tally.
//
//   The functor runs ALL its `record_assertion` calls into the
// same handler - which in turn pushes each leaf into the
// handler's sink.  Together they mirror the C-side framework's
// "Total Unit Tests / Total Assertions" split: each assertion
// is a leaf row, the wrapper adds a single roll-up leaf per
// unit test.
template<typename Handler,
         typename Fn>
inline
void run_unit_test(
    Handler&        _handler,
    DUnitTestTally& _tally,
    const char*     _name,
    Fn&&            _body
)
{
    const std::size_t fails_before  = _handler.failed();
    const std::size_t errors_before = _handler.errors();

    _body();

    const bool ok =
          (_handler.failed() == fails_before)
       && (_handler.errors() == errors_before);

    // Append a test_fn-kind leaf so the printer (and any future
    // tree-shaped reporter) can show the unit-test row inline
    // with its assertion children.
    _handler.push_assertion(make_test_fn(ok, _name));

    ++_tally.total;
    if (ok)
    {
        ++_tally.passed;
    }
    else
    {
        ++_tally.failed;
    }

    return;
}


///////////////////////////////////////////////////////////////////////////////
///                IX.  NUMBERED-LEAF NODE TEMPLATE                        ///
///////////////////////////////////////////////////////////////////////////////
//   Used by suite printers that want left-aligned numbering on
// every leaf node, matching the "[1/97] name ... [PASS]"
// cadence of the C-side reference output.  The %number%
// specifier comes from the printer's print_context (leaf_number,
// pre-incremented at emission).

// D_TEST_TPL_NODE_NUMBERED
//   template: leaf-only node line with left-aligned counter,
// space-separated name, and right-aligned status tag.
D_STATIC const char* const D_TEST_TPL_NODE_NUMBERED =
    "  [%number%/%total%] %name% %status%\n";

// D_TEST_TPL_SECTION_HEADER_NUMBERED
//   template: numbered section header for grouping rows in the
// inner walk.  The printer fills %section_number% and %name%.
D_STATIC const char* const D_TEST_TPL_SECTION_HEADER_NUMBERED =
    "\n"
    "  [%section_number%] %name%\n"
    "  ----------------------------------------------"
    "----------------------------\n";

// D_TEST_TPL_SECTION_FOOTER
//   template: per-section footer with a passed/total tally
// and a status verdict.
D_STATIC const char* const D_TEST_TPL_SECTION_FOOTER =
    "  --- %name% Summary ---\n"
    "    Assertions: %asserts_passed%/%asserts_total% "
    "(%asserts_percent%)\n"
    "    Status:     %has_passed%\n";


// ---------------------------------------------------------------------------
//  DTestRunner module / section templates and live-progress formats
//   These are consumed by test_runner.hpp (which includes this header):
// the D_TEST_TPL_* strings are rendered through DTextTemplate with the
// placeholders the runner binds; the D_TEST_FMT_PROGRESS_* strings are
// printf format strings written straight to stdout for live progress.
// Defaults below are intentionally plain - tune the wording later; the
// %placeholder% set is what the runner binds, and any unbound token
// simply renders empty.
// ---------------------------------------------------------------------------

// D_TEST_TPL_MODULE_BANNER
//   template: rendered when a module begins. Binds: name / display_name,
// description_short.
D_STATIC const char* const D_TEST_TPL_MODULE_BANNER =
    "--------------------------------------------"
    "------------------------------------\n"
    "  MODULE: %display_name%\n"
    "  %description_short%\n"
    "--------------------------------------------"
    "------------------------------------\n";

// D_TEST_TPL_MODULE_FOOTER
//   template: rendered when a module ends. Binds: time_total, has_passed
// (plus any assertion / test rollups the runner provides).
D_STATIC const char* const D_TEST_TPL_MODULE_FOOTER =
    "  --- Module Summary ---\n"
    "    Time:   %time_total%\n"
    "    Status: %has_passed%\n";

// D_TEST_TPL_SECTION_BANNER
//   template: rendered when a section begins. Binds: name.
D_STATIC const char* const D_TEST_TPL_SECTION_BANNER =
    "\n  --- %name% ---\n";

// D_TEST_TPL_SECTION_RESULT
//   template: rendered when a section ends. Binds: time_total,
// has_passed (plus any per-section rollups the runner provides).
D_STATIC const char* const D_TEST_TPL_SECTION_RESULT =
    "  --- %name% Result ---\n"
    "    Time:   %time_total%\n"
    "    Status: %has_passed%\n";

// D_TEST_FMT_PROGRESS_MODULE_BEGIN
//   printf format: live module-start line. Args: const char* short name.
D_STATIC const char* const D_TEST_FMT_PROGRESS_MODULE_BEGIN =
    "  >> module: %s\n";

// D_TEST_FMT_PROGRESS_MODULE_END
//   printf format: live module-end line. Args: const char* short name,
// int verdict, double seconds, size_t sections passed, size_t total.
D_STATIC const char* const D_TEST_FMT_PROGRESS_MODULE_END =
    "  << module: %s [verdict %d] %.3fs (%zu/%zu sections)\n";

// D_TEST_FMT_PROGRESS_SECTION_BEGIN
//   printf format: live section-start line. Args: const char* name.
D_STATIC const char* const D_TEST_FMT_PROGRESS_SECTION_BEGIN =
    "    -- section: %s\n";

// D_TEST_FMT_PROGRESS_SECTION_END
//   printf format: live section-end line. Args: const char* name,
// int verdict, double seconds, size_t passed, size_t total.
D_STATIC const char* const D_TEST_FMT_PROGRESS_SECTION_END =
    "    -- section: %s [verdict %d] %.3fs (%zu/%zu checks)\n";


///////////////////////////////////////////////////////////////////////////////
///                X.   VALUE-TAGGED EVENT TAGS                              ///
///////////////////////////////////////////////////////////////////////////////
//
//   Value-tagged events carry a severity / magnitude VALUE alongside a name
// and a message, so a listener can gate rendering on the value (see
// DDefaultTestHandler's threshold below).  Rather than a payload struct,
// each tag spells its payload explicitly through D_EVENT (from event.hpp):
// the integer value domain, then two C-string domains (name, message).  A
// separate tag per integer width lets a caller bind listeners distinctly per
// width.
//
//   The naming pattern is `test.test_event_N`, N the bit width (8, 16, 32,
// 64), mirroring the integer's numeric suffix and keeping fire / bind sites
// self-documenting.  These live in the same `events` namespace as the
// built-in lifecycle alphabet declared in test_event.hpp.

// DOnTestEvent8
//   value-tagged event.  Payload: (value, name, message).
D_EVENT(DOnTestEvent8,  "test.test_event_8",
        re_std::int8_t,  const char*, const char*);

// DOnTestEvent16
//   value-tagged event.  Payload: (value, name, message).
D_EVENT(DOnTestEvent16, "test.test_event_16",
        re_std::int16_t, const char*, const char*);

// DOnTestEvent32
//   value-tagged event.  Payload: (value, name, message).
D_EVENT(DOnTestEvent32, "test.test_event_32",
        re_std::int32_t, const char*, const char*);

// DOnTestEvent64
//   value-tagged event.  Payload: (value, name, message).
D_EVENT(DOnTestEvent64, "test.test_event_64",
        re_std::int64_t, const char*, const char*);



///////////////////////////////////////////////////////////////////////////////
///                XI.  DEFAULT TEST HANDLER (THRESHOLD-FILTERED)            ///
///////////////////////////////////////////////////////////////////////////////
//
//   DDefaultTestHandler extends test_handler with a printer
// listener bundle that:
//
//     - Lifecycle events (DOnTestPassed, DOnTestFailed, etc.)
//       ALWAYS forward to the printer; there is no value gate.
//
//     - Value-tagged events (on_test_event_N) are forwarded to
//       the printer only when the carried value is GREATER THAN
//       OR EQUAL TO the configured threshold.  Below-threshold
//       events still dispatch to other listeners - only the
//       printer's listener is gated.
//
//   The threshold is a single int64_t value used to compare
// against payloads of any narrower width.  Each value-tagged
// listener widens its int8_t / int16_t / int32_t / int64_t
// payload to int64_t before the comparison; the widening is
// always lossless because every signed narrow type's range is
// a subset of int64_t's range.
//
//   THRESHOLD DEFAULT:
//   The default threshold is INT64_MIN - i.e. every value-tagged
// event is printed.  Callers who want to silence below-warning
// events use set_threshold() with a higher value.

// DDefaultTestHandler
//   class: standard test_handler with the framework's default
// printer-listener bundle.  When a printer is attached via
// set_printer(), this class installs:
//
//     1. Lifecycle listeners - one per built-in lifecycle event
//        - that always render through the printer.
//     2. Value-tagged listeners - one per value-tagged event tag
//        in section X - that gate the printer call on
//        `value >= threshold()`.
class DDefaultTestHandler : public test_handler
{
public:
    // -----------------------------------------------------------------
    //  type aliases
    // -----------------------------------------------------------------

    // threshold_type
    //   the integer type used for threshold comparisons.
    // Wide enough to losslessly accept any value-tagged
    // payload's value.
    using threshold_type = re_std::int64_t;

    // -----------------------------------------------------------------
    //  construction
    // -----------------------------------------------------------------

    // default
    //   constructs a DDefaultTestHandler with threshold set to
    // the minimum representable threshold_type value, so every
    // value-tagged event passes the gate and reaches the
    // printer.
    DDefaultTestHandler() D_NOEXCEPT
        : test_handler(),
          m_threshold(threshold_min())
    {}

    // from threshold
    //   constructs a DDefaultTestHandler with the supplied
    // threshold.  Any value-tagged event with `value < _t`
    // will be dropped from the printer's view.
    explicit DDefaultTestHandler(
        threshold_type _t
    ) D_NOEXCEPT
        : test_handler(),
          m_threshold(_t)
    {}

    // -----------------------------------------------------------------
    //  threshold accessors
    // -----------------------------------------------------------------

    // set_threshold
    //   updates the threshold.  Takes effect immediately for
    // subsequent dispatches; in-flight listener bodies that
    // already evaluated the threshold will complete with the
    // pre-update value.  Does not require re-installing the
    // listener bundle.
    void set_threshold(
        threshold_type _t
    ) D_NOEXCEPT
    {
        m_threshold = _t;

        return;
    }

    // threshold
    //   returns the current threshold value.
    D_CONSTEXPR
    threshold_type threshold() const D_NOEXCEPT
    {
        return m_threshold;
    }

    // threshold_min
    //   returns the minimum representable threshold_type value
    // - i.e. the threshold that admits every payload.  Provided
    // as a static helper so callers can write
    // `handler.set_threshold(DDefaultTestHandler::threshold_min())`
    // instead of pulling in <limits> at the call site.
    static D_CONSTEXPR
    threshold_type threshold_min() D_NOEXCEPT
    {
        // INT64_MIN is the most-negative representable int64_t.
        // We avoid <limits> here so this header stays light;
        // <cstdint> is already included for re_std::int64_t.
        return static_cast<threshold_type>(INT64_MIN);
    }

protected:
    // install_printer_listeners
    //   override: installs the framework's default printer
    // bundle on top of the base class's empty default.  The
    // base class's m_printer pointer is already set when this
    // is called (set_printer stored it before calling here).
    //
    //   Every binding's listener_id is appended to
    // m_printer_listener_ids so that the inherited
    // uninstall_printer_listeners() can tear the bundle down
    // on clear_printer() or destruction.
    virtual
    void install_printer_listeners()
    {
        // capture-by-value of the printer pointer keeps the
        // listener bodies independent of any later mutation
        // of m_printer.  The handler's destructor unbinds the
        // bundle before the pointer is invalidated; we never
        // outlive the printer the user attached.
        DTestPrinter* const printer = m_printer;

        if (printer == nullptr)
        {
            return;
        }

        bind_lifecycle_listeners(printer);
        bind_value_tagged_listeners(printer);

        return;
    }

private:
    // bind_lifecycle_listeners
    //   helper: binds one listener per built-in lifecycle
    // event whose body forwards to the printer's per-node
    // rendering.  All lifecycle listeners are unconditional
    // - there is no value gate here.
    void bind_lifecycle_listeners(
        DTestPrinter* _printer
    )
    {
        // DOnTestPassed: render the leaf with passed status.
        m_printer_listener_ids.push_back(
            events().bind<DOnTestPassed>(
                [_printer](const basic_test* _obj) D_NOEXCEPT
                {
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        test_status::passed,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_pass"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestFailed: render the leaf with failed status.
        m_printer_listener_ids.push_back(
            events().bind<DOnTestFailed>(
                [_printer](const basic_test* _obj) D_NOEXCEPT
                {
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        test_status::failed,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_fail"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestSkipped: render the leaf with skipped status.
        m_printer_listener_ids.push_back(
            events().bind<DOnTestSkipped>(
                [_printer](const basic_test* _obj) D_NOEXCEPT
                {
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        test_status::skipped,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_pass"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestError: render the leaf with error status and
        // the diagnostic message carried by the event.
        m_printer_listener_ids.push_back(
            events().bind<DOnTestError>(
                [_printer](const basic_test* _obj,
                           const char*       _msg) D_NOEXCEPT
                {
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        test_status::error,
                        _obj->metadata().get("name"),
                        std::string(_msg ? _msg : ""),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        return;
    }

    // bind_value_tagged_listeners
    //   helper: binds one listener per value-tagged event tag
    // (one per integer width) whose body widens the payload
    // value to threshold_type and forwards to the printer
    // ONLY IF the value is at or above the configured
    // threshold.  Listeners capture `this` so the threshold
    // is read at dispatch time, not at bind time - set_threshold
    // calls take effect immediately without re-binding.
    void bind_value_tagged_listeners(
        DTestPrinter* _printer
    )
    {
        // 8-bit
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent8>(
                [_printer, this](re_std::int8_t _value,
                                 const char* _name,
                                 const char* _message) D_NOEXCEPT
                {
                    print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 16-bit
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent16>(
                [_printer, this](re_std::int16_t _value,
                                 const char*  _name,
                                 const char*  _message) D_NOEXCEPT
                {
                    print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 32-bit
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent32>(
                [_printer, this](re_std::int32_t _value,
                                 const char*  _name,
                                 const char*  _message) D_NOEXCEPT
                {
                    print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 64-bit
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent64>(
                [_printer, this](re_std::int64_t _value,
                                 const char*  _name,
                                 const char*  _message) D_NOEXCEPT
                {
                    print_value_event_if_above_threshold(
                        _printer,
                        _value,
                        _name,
                        _message);

                    return;
                }));

        return;
    }

    // print_value_event_if_above_threshold
    //   helper: shared body for every value-tagged listener.
    // Compares the widened value against the current threshold
    // and forwards to the printer if the gate passes.  The
    // printed `number` field is set to the value cast to
    // size_t so the printer can render it as a decimal token.
    void print_value_event_if_above_threshold(
        DTestPrinter*  _printer,
        threshold_type _value,
        const char*    _name,
        const char*    _message
    ) D_NOEXCEPT
    {
        if (_printer == nullptr)
        {
            return;
        }

        if (_value < m_threshold)
        {
            return;
        }

        _printer->print_node(
            test_status::passed,
            std::string(_name    ? _name    : ""),
            std::string(_message ? _message : ""),
            static_cast<std::size_t>(0),
            static_cast<std::size_t>(_value));

        return;
    }


    threshold_type m_threshold;
};


///////////////////////////////////////////////////////////////////////////////
///                XII.  STATUS LABEL                                       ///
///////////////////////////////////////////////////////////////////////////////

// status_word
//   maps a node status code to a short label for the structural dump.
D_INLINE
const char* status_word(
    basic_test::status_type _s
)
{
    switch (_s)
    {
        case basic_test::status_passed:  return "passed";
        case basic_test::status_failed:  return "failed";
        case basic_test::status_skipped: return "skipped";
        case basic_test::status_pending: return "pending";
        default:                         return "error";
    }
}


///////////////////////////////////////////////////////////////////////////////
///                XIII. TREE VIEW                                          ///
///////////////////////////////////////////////////////////////////////////////

// describe_tree
//   flat-walks the forest, printing every named node indented by its kind's
// rank (suite outermost, leaves deepest) with its resolved kind name and
// status.  Interior nodes stay pending - only the test_fn leaves carry a
// verdict, since rolling child results up into parents is the report model's
// job, not the tree's.  The anonymous conjunctive root is skipped.  It
// prints where _opts sends the console report: its ostream when one is set,
// else stdout.
inline
void describe_tree(
    const DEnrichedTree&   _tree,
    const test_option_set& _opts
)
{
    internal::write_reportf(_opts, stdout,
                            "  six-kind tree (%zu nodes):\n", _tree.size());

    for (auto it = _tree.begin(); it != _tree.end(); ++it)
    {
        const basic_test& node = *it;

        const std::string name = node.metadata().get("name");
        if (name.empty())
        {
            continue;                       // the implied conjunctive root
        }

        const DTestTypeId  id   = node.type_id();
        const char*         kind = name_of(_tree.kinds(), id);
        const re_std::uint16_t rank = rank_of(_tree.kinds(), id);

        // indent by rank: suite(5) -> 0, ..., test_fn(1) -> 8, assert(0) -> 10.
        const int indent = (5 - static_cast<int>(rank)) * 2;

        internal::write_reportf(_opts, stdout,
                                "  %*s[%-11s] %-30s (%s)\n",
                                indent, "",
                                kind ? kind : "?",
                                name.c_str(),
                                status_word(node.status()));
    }

    return;
}

// describe_tree
//   the same, to stdout.
inline
void describe_tree(
    const DEnrichedTree& _tree
)
{
    describe_tree(_tree, default_test_options());

    return;
}

// tree_summary
//   prints the compact roll-up for a built tree: node count and leaf
// verdicts.  Interior nodes are pending by construction, so the health
// signal is the leaf failure count, not all_passed().  It prints where _opts
// sends the console report.
inline
void tree_summary(
    const DEnrichedTree&   _tree,
    const test_option_set& _opts
)
{
    internal::write_reportf(_opts, stdout,
                            "  six-kind tree: %zu nodes, leaves passed %zu, "
                            "failed %zu\n",
                            _tree.size(),
                            _tree.count_passed(),
                            _tree.count_failed());

    return;
}

// tree_summary
//   the same, to stdout.
inline
void tree_summary(
    const DEnrichedTree& _tree
)
{
    tree_summary(_tree, default_test_options());

    return;
}


///////////////////////////////////////////////////////////////////////////////
///                XIV.  REPORT VIEW                                        ///
///////////////////////////////////////////////////////////////////////////////

// drive_report
//   projects a module run (run_module_tests) onto a report_builder,
// PRESERVING the block level so the whole nested tree reaches the document:
// one module band, then one UNIT per block (its "name" the card header, its
// "descriptor" the card description line), each carrying one row per test
// (the test's "name" the TEST cell, its "descriptor" the DESCRIPTION cell).
// So module > block > test lands as report module > unit > check, and every
// name + descriptor the runner authored is rendered.  Each row is counted: it
// carries the checks its test made, so the report's assertion figures are
// the checks the suite made, and what the test said follows its console
// line.  Nothing runs again.
inline
void drive_report(
    report_builder&   _rb,
    const module_run& _run
)
{
    // const char* -> std::string, tolerating a null descriptor.
    struct DToStr { static std::string of(const char* _p) {
        return _p ? std::string(_p) : std::string(); } };

    const module_spec& _module = *_run.module;

    // a module the filter emptied is left out
    if (!internal::run_selected(_run))
    {
        return;
    }

    _rb.module(_module.name, DToStr::of(_module.descriptor));

    std::size_t bi = 0;
    for (bi = 0; bi < _module.blocks.size(); ++bi)
    {
        const block_spec& b = _module.blocks[bi];

        // a block the filter emptied is left out
        if (!internal::block_selected(_run, bi))
        {
            continue;
        }

        // block -> card
        _rb.open_unit(DToStr::of(b.name), DToStr::of(b.descriptor));

        std::size_t ti = 0;
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            const test_spec& t = b.tests[ti];
            const test_run&  r = _run.blocks[bi][ti];

            // a test the filter left out
            if (!r.selected)
            {
                continue;
            }

            // test -> row; a test not run stays pending
            report_check row(DToStr::of(t.descriptor),
                             (r.not_run) ? test_status::pending : r.status);

            row.expression   = DToStr::of(t.name);
            row.counted      = true;
            row.count        = r.checks;
            row.count_failed = r.checks_failed;
            row.said         = r.said;
            row.timed        = r.timed;
            row.elapsed_ns   = r.elapsed_ns;
            row.not_run      = r.not_run;

            _rb.check(row);
        }

        _rb.close_unit();
    }

    return;
}

// drive_report (from a spec)
//   convenience overload: runs the spec's tests once (run_module_tests), then
// projects that run.
inline
void drive_report(
    report_builder&    _rb,
    const module_spec& _module
)
{
    drive_report(_rb, run_module_tests(_module));

    return;
}


///////////////////////////////////////////////////////////////////////////////
///                XIV-b. PIPE-TABLE VIEW                                   ///
///////////////////////////////////////////////////////////////////////////////
//   A results table in the Markdown |...| grammar that parse_table_text<>()
// reads back: a header row, a full-width dash rule (the header/body split),
// then one body row per test.  This is the ONE place the |...| representation
// is defined, so a format tweak happens here and every runner picks it up (the
// runners themselves only choose options).  Kept dependency-free - plain string
// assembly over <string> / <vector>, no link against the table subframework -
// so this widely-included header stays light; the text it emits is what that
// subframework parses.

// pipe_escape
//   neutralises a cell's text for the grid: a literal '|' would read as a
// column delimiter and a newline would break the row, so fold both away.  We
// substitute rather than backslash-escape so the result parses regardless of
// whether the grammar supports an escape sequence.  Test names and descriptors
// rarely contain either, so this is almost always a no-op.
inline
std::string pipe_escape(
    const std::string& _s
)
{
    std::string _out;
    _out.reserve(_s.size());

    std::size_t i = 0;
    for (i = 0; i < _s.size(); ++i)
    {
        const char _c = _s[i];

        if      (_c == '|')  { _out += '/';  }   // delimiter -> slash
        else if (_c == '\n') { _out += ' ';  }   // newline   -> space
        else if (_c == '\r') { /* drop */    }
        else                 { _out += _c;   }
    }

    return _out;
}


// pipe_table_row_helper
//   internal: append one "| a | b | c | d |\n" row, each cell left-padded to a
// common column width so the text is both human-readable and grid-parseable.
// Widths are display columns (cell_width), as the C face's table counts them,
// so a name in a wide script still lines its row up.
namespace internal
{
    // cell_width
    //   internal: the columns _s takes on a terminal, by the C face's rule
    // (d_internal_test_suite_display_width): a wide character two, a
    // combining mark none.
    inline
    std::size_t cell_width(
        const std::string& _s
    )
    {
        return d_internal_test_suite_display_width(_s.data(),
                                                   _s.size());
    }

    inline
    std::string pipe_table_row_helper(
        const std::string& _a,
        std::size_t        _wa,
        const std::string& _b,
        std::size_t        _wb,
        const std::string& _c,
        std::size_t        _wc,
        const std::string& _d,
        std::size_t        _wd
    )
    {
        std::string _o;

        _o += "| "; _o += _a; _o.append(_wa - cell_width(_a), ' '); _o += ' ';
        _o += "| "; _o += _b; _o.append(_wb - cell_width(_b), ' '); _o += ' ';
        _o += "| "; _o += _c; _o.append(_wc - cell_width(_c), ' '); _o += ' ';
        _o += "| "; _o += _d; _o.append(_wd - cell_width(_d), ' ');
        _o += " |\n";

        return _o;
    }

    // pipe_table_rule_helper
    //   internal: a full-width dash rule the width of _header (the header/body
    // split, the form the table-parser tests use - interior pipes optional,
    // columns resolve off the data rows).
    inline
    std::string pipe_table_rule_helper(
        const std::string& _header
    )
    {
        const std::size_t _inner = (_header.size() >= 3)
                                   ? (_header.size() - 3) : 0;

        std::string _sep = "|";
        _sep.append(_inner, '-');
        _sep += "|\n";

        return _sep;
    }
}


// render_run_pipe_table
//   renders a module run's tests (run_module_tests) as a |...| table with
// columns RESULT | # | TEST | DESCRIPTION, one row per test the filter
// selected across every block, each RESULT cell (PASS / FAIL / SKIP / NOT
// RUN) from the run, which runs nothing again.  A timed run adds a TIME
// column last, in _unit; with _color each result is in its colour.  The
// columns are the C face's, so tooling reads both.
inline
std::string render_run_pipe_table(
    const module_run& _run,
    DTestTimeUnit     _unit  = DTestTimeUnit::automatic,
    bool              _color = false
)
{
    const module_spec& _module = *_run.module;

    struct cell { static std::string of(const char* _p)
        { return pipe_escape(_p ? std::string(_p) : std::string()); } };

    // 1) gather the rows -----------------------------------------------------
    std::vector<std::vector<std::string>> _rows;
    bool                                  _timed = false;

    std::size_t _n = 0;
    std::size_t bi = 0;
    for (bi = 0; bi < _module.blocks.size(); ++bi)
    {
        const block_spec& _b = _module.blocks[bi];

        std::size_t ti = 0;
        for (ti = 0; ti < _b.tests.size(); ++ti)
        {
            const test_spec& _t = _b.tests[ti];
            const test_run&  _r = _run.blocks[bi][ti];

            // a test the filter left out has no row
            if (!_r.selected)
            {
                continue;
            }

            char _time[48] = {0};

            (void)d_test_suite_format_time(_r.elapsed_ns,
                                           static_cast<int>(_unit),
                                           _time,
                                           sizeof(_time));
            ++_n;
            _timed = ( (_timed) ||
                       (_r.timed) );
            _rows.push_back(std::vector<std::string>{
                (_r.not_run)                         ? "NOT RUN"
                : (_r.status == test_status::skipped) ? "SKIP"
                : _r.passed()                         ? "PASS"
                                                      : "FAIL",
                std::to_string(_n),
                cell::of(_t.name),
                cell::of(_t.descriptor),
                std::string(_time) });
        }
    }

    // 2) column widths (header vs widest cell) -------------------------------
    const std::vector<std::string> _head{ "RESULT", "#", "TEST", "DESCRIPTION",
                                          "TIME" };
    const std::size_t              _cols = (_timed) ? 5u : 4u;
    std::vector<std::size_t>       _w(5, 0);

    std::size_t i = 0;
    std::size_t c = 0;
    for (c = 0; c < _cols; ++c)
    {
        _w[c] = internal::cell_width(_head[c]);

        for (i = 0; i < _rows.size(); ++i)
        {
            _w[c] = std::max(_w[c], internal::cell_width(_rows[i][c]));
        }
    }

    // 3) assemble ------------------------------------------------------------
    struct row { static std::string of(const std::vector<std::string>& _r,
                                       const std::vector<std::size_t>& _w,
                                       std::size_t                     _cols,
                                       bool                            _color)
        {
            std::string _o;
            std::size_t k = 0;

            for (k = 0; k < _cols; ++k)
            {
                _o += "| ";

                // the result in its colour, padded by its plain width
                if ( (k == 0) &&
                     (_color) )
                {
                    _o += (_r[0] == "PASS") ? D_TEST_SUITE_SGR_PASS
                        : (_r[0] == "FAIL") ? D_TEST_SUITE_SGR_FAIL
                                            : D_TEST_SUITE_SGR_SKIP;
                    _o += _r[0];
                    _o += D_TEST_SUITE_SGR_RESET;
                }
                else
                {
                    _o += _r[k];
                }

                _o.append(_w[k] - internal::cell_width(_r[k]), ' ');
                _o += ' ';
            }

            _o += "|\n";

            return _o;
        } };

    std::string _out;
    const std::string _hdr = row::of(_head, _w, _cols, false);

    _out += _hdr;
    _out += internal::pipe_table_rule_helper(_hdr);

    for (i = 0; i < _rows.size(); ++i)
    {
        _out += row::of(_rows[i], _w, _cols, _color);
    }

    return _out;
}


// render_spec_pipe_table
//   convenience overload: runs the spec's tests once (run_module_tests), then
// renders that run.  A caller that has run them already renders its run with
// render_run_pipe_table, so nothing runs twice.
inline
std::string render_spec_pipe_table(
    const module_spec& _module
)
{
    return render_run_pipe_table(run_module_tests(_module));
}


// render_report_pipe_table
//   the same idea sourced from an already-populated test_report (module ->
// units -> checks), so it runs NO predicates.  Columns
// MODULE | UNIT | RESULT | CHECK, one row per check.
inline
std::string render_report_pipe_table(
    const test_report& _report
)
{
    struct word { static const char* of(test_status _s)
        {
            switch (_s)
            {
                case test_status::passed:  return "PASS";
                case test_status::failed:  return "FAIL";
                case test_status::skipped: return "SKIP";
                case test_status::error:   return "ERROR";
                default:                   return "PENDING";   // incl. pending
            }
        } };

    std::vector<std::string> _mod;
    std::vector<std::string> _unit;
    std::vector<std::string> _res;
    std::vector<std::string> _chk;

    std::size_t mi = 0;
    for (mi = 0; mi < _report.modules.size(); ++mi)
    {
        const report_module& _m = _report.modules[mi];

        std::size_t ui = 0;
        for (ui = 0; ui < _m.units.size(); ++ui)
        {
            const report_unit& _u = _m.units[ui];

            std::size_t ci = 0;
            for (ci = 0; ci < _u.checks.size(); ++ci)
            {
                const report_check& _c = _u.checks[ci];

                _mod.push_back(pipe_escape(_m.name));
                _unit.push_back(pipe_escape(_u.name));
                _res.push_back(word::of(_c.status));
                _chk.push_back(pipe_escape(_c.description));
            }
        }
    }

    const std::string _h_mod = "MODULE", _h_unit = "UNIT", _h_res = "RESULT",
    _h_chk = "CHECK";

    std::size_t _w_mod  = _h_mod.size();
    std::size_t _w_unit = _h_unit.size();
    std::size_t _w_res  = _h_res.size();
    std::size_t _w_chk  = _h_chk.size();

    std::size_t i = 0;
    for (i = 0; i < _res.size(); ++i)
    {
        _w_mod  = std::max(_w_mod,  internal::cell_width(_mod[i]));
        _w_unit = std::max(_w_unit, internal::cell_width(_unit[i]));
        _w_res  = std::max(_w_res,  internal::cell_width(_res[i]));
        _w_chk  = std::max(_w_chk,  internal::cell_width(_chk[i]));
    }

    std::string _out;

    const std::string _hdr =
        internal::pipe_table_row_helper(_h_mod, _w_mod, _h_unit, _w_unit,
                                        _h_res, _w_res, _h_chk, _w_chk);
    _out += _hdr;
    _out += internal::pipe_table_rule_helper(_hdr);

    for (i = 0; i < _res.size(); ++i)
    {
        _out += internal::pipe_table_row_helper(_mod[i], _w_mod, _unit[i],
                                                _w_unit,
                                                _res[i], _w_res, _chk[i],
                                                _w_chk);
    }

    return _out;
}


// emit_spec_pipe_table
//   internal: print a module's |...| results table to stdout, bracketed by a
// caption line so it is easy to find (and to slice back out of) the console
// stream.  The one emission seam the entry points share.
namespace internal
{
    inline
    void emit_spec_pipe_table(
        const module_run&      _run,
        const test_option_set& _opts
    )
    {
        // no table asked for, or no test selected to put in one
        if ( (!show_table(_opts)) ||
             (!run_selected(_run)) )
        {
            return;
        }

        std::FILE* const   _to     = (report_console(_opts) != nullptr)
                                         ? report_console(_opts)
                                         : stdout;
        const bool         _color  =
            d_test_suite_color_on(static_cast<int>(color(_opts)),
                                  _to,
                                  report_ostream(_opts));
        const module_spec& _module = *_run.module;
        const std::string  _table  = render_run_pipe_table(_run,
                                                           time_unit(_opts),
                                                           _color);

        write_reportf(_opts, stdout, "\n|-- results table (%s) --|\n",
                      (_module.name != nullptr) ? _module.name : "");
        write_report(_opts, stdout, _table.data(), _table.size());

        return;
    }

    inline
    void emit_spec_pipe_table(
        const module_run& _run
    )
    {
        emit_spec_pipe_table(_run, default_test_options());

        return;
    }
}


///////////////////////////////////////////////////////////////////////////////
///                XV.   ENTRY POINTS                                       ///
///////////////////////////////////////////////////////////////////////////////

namespace internal
{
    // tally_run
    //   adds a module run's counts to a C face summary, as the C face counts
    // its own: the tests the filter selected, by verdict, their checks, the
    // checks that rewrote their expected text, and their time.
    inline
    void tally_run(
        const module_run& _run,
        dj_test_summary&  _summary
    )
    {
        std::size_t bi = 0;

        _summary.modules += (run_selected(_run)) ? 1u : 0u;

        for (bi = 0; bi < _run.blocks.size(); ++bi)
        {
            std::size_t ti = 0;

            for (ti = 0; ti < _run.blocks[bi].size(); ++ti)
            {
                const test_run& r = _run.blocks[bi][ti];

                if (!r.selected)
                {
                    continue;
                }

                ++_summary.tests;
                _summary.checks         += r.checks;
                _summary.checks_failed  += r.checks_failed;
                _summary.checks_updated += r.checks_updated;
                _summary.elapsed_ns     += r.elapsed_ns;

                if (r.not_run)
                {
                    ++_summary.tests_not_run;
                }
                else if (r.status == test_status::skipped)
                {
                    ++_summary.tests_skipped;
                }
                else if (r.status == test_status::failed)
                {
                    ++_summary.tests_failed;
                }
            }
        }

        return;
    }

    // colored
    //   whether the console report is in colour, as the options ask and
    // where it goes (d_test_suite_color_on).
    inline
    bool colored(
        const test_option_set& _opts
    )
    {
        return d_test_suite_color_on(
            static_cast<int>(color(_opts)),
            (report_console(_opts) != nullptr) ? report_console(_opts)
                                               : stdout,
            report_ostream(_opts));
    }

    // note_updates
    //   the closing note of a run whose checks rewrote expected texts, as the
    // C face writes it.
    inline
    void note_updates(
        const test_option_set& _opts,
        std::size_t            _updated
    )
    {
        if (_updated == 0)
        {
            return;
        }

        write_reportf(_opts,
                      stdout,
                      "\n%lu expected %s updated: review %s (git diff), "
                      "then run again\n",
                      static_cast<unsigned long>(_updated),
                      (_updated == 1) ? "text" : "texts",
                      (_updated == 1) ? "it" : "them");

        return;
    }

    // write_runs
    //   a repeated run's totals, as the C face prints them.
    inline
    void write_runs(
        const test_option_set& _opts,
        const dj_test_summary& _total,
        std::size_t            _runs,
        std::size_t            _failed
    )
    {
        const bool  passed = (_failed == 0);
        const char* sgr    = (passed) ? D_TEST_SUITE_SGR_PASS
                                      : D_TEST_SUITE_SGR_FAIL;
        const bool  paint  = colored(_opts);

        write_reportf(_opts,
                      stdout,
                      "\n-- runs --\n"
                      "  runs:    %lu (%lu passed, %lu failed)\n"
                      "  tests:   %lu (%lu failed, %lu skipped, %lu not run)\n"
                      "  checks:  %lu (%lu failed)\n",
                      static_cast<unsigned long>(_runs),
                      static_cast<unsigned long>(_runs - _failed),
                      static_cast<unsigned long>(_failed),
                      static_cast<unsigned long>(_total.tests),
                      static_cast<unsigned long>(_total.tests_failed),
                      static_cast<unsigned long>(_total.tests_skipped),
                      static_cast<unsigned long>(_total.tests_not_run),
                      static_cast<unsigned long>(_total.checks),
                      static_cast<unsigned long>(_total.checks_failed));

        // the runs' time, when they were timed
        if (show_timing(_opts))
        {
            char text[48] = {0};

            (void)d_test_suite_format_time(_total.elapsed_ns,
                                           static_cast<int>(time_unit(_opts)),
                                           text,
                                           sizeof(text));
            write_reportf(_opts, stdout, "  time:    %s\n", text);
        }

        write_reportf(_opts,
                      stdout,
                      "  result:  %s%s%s\n",
                      (paint) ? sgr : "",
                      (passed) ? "PASSED" : "FAILED",
                      (paint) ? D_TEST_SUITE_SGR_RESET : "");

        return;
    }

    // run_specs
    //   the one flow every entry point runs: each module's tests run once a
    // run (run_module_tests), as the options say; then the six-kind tree,
    // described (one module) or summed (a suite); the report, with an
    // optional PDF; and each module's |...| table.  A repeated run does all
    // of it a run at a time, each under its own heading, then prints the
    // runs' totals.  Returns 0 when every run passed, else 1.
    inline
    int run_specs(
        const std::vector<const module_spec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const char*                            _pdf,
        const test_option_set&                 _opts
    )
    {
        const std::size_t runs   = (run_repeat(_opts) != 0) ? run_repeat(_opts) : 1;
        dj_test_summary   total  = {};
        std::size_t       ran    = 0;
        std::size_t       failed = 0;
        int               code   = 0;

        std::size_t n = 0;
        for (n = 0; n < runs; ++n)
        {
            std::vector<module_run> each;
            test_run_control        control;
            dj_test_summary         summary = {};

            // a repeated run's own heading
            if (runs > 1)
            {
                write_reportf(_opts,
                              stdout,
                              "\n-- run %lu of %lu --\n",
                              static_cast<unsigned long>(n + 1),
                              static_cast<unsigned long>(runs));
            }

            each.reserve(_modules.size());

            std::size_t m = 0;
            for (m = 0; m < _modules.size(); ++m)
            {
                each.push_back(run_module_tests(*_modules[m], _opts, control));
                tally_run(each.back(), summary);
            }

            // view 1: the six-kind tree ---------------------------------------
            if (_one)
            {
                const module_spec& module = *_modules[0];
                DEnrichedTree      tree   =
                    build_enriched_tree(module.name,
                                        (module.descriptor != nullptr)
                                            ? module.descriptor : "",
                                        each);

                describe_tree(tree, _opts);
            }
            else
            {
                DEnrichedTree tree = build_enriched_tree(_suite_name,
                                                         _suite_descriptor,
                                                         each);

                tree_summary(tree, _opts);
            }

            // view 2: the report, and its PDF when one is asked for -----------
            report_builder rb(_opts);

            rb.set_title(_title);

            if (_subtitle != nullptr) { rb.set_subtitle(_subtitle); }

            const char* const description = (_one) ? _modules[0]->descriptor
                                                   : _suite_descriptor;

            rb.set_description((description != nullptr) ? description : "");

            if (_pdf != nullptr)      { rb.use_pdf(_pdf); }

            for (m = 0; m < each.size(); ++m)
            {
                drive_report(rb, each[m]);
                emit_spec_pipe_table(each[m], _opts);  // the |...| table
            }

            const int this_code = rb.finish();

            note_updates(_opts, summary.checks_updated);

            total.modules        += summary.modules;
            total.tests          += summary.tests;
            total.tests_failed   += summary.tests_failed;
            total.tests_skipped  += summary.tests_skipped;
            total.tests_not_run  += summary.tests_not_run;
            total.checks         += summary.checks;
            total.checks_failed  += summary.checks_failed;
            total.checks_updated += summary.checks_updated;
            total.elapsed_ns     += summary.elapsed_ns;
            ++ran;

            // a failing run; hunting a flaky test ends at the first
            if (this_code != 0)
            {
                ++failed;
                code = 1;

                if (run_repeat_until(_opts) == DTestRepeatUntil::failure)
                {
                    break;
                }
            }
        }

        // a repeated run's totals
        if (runs > 1)
        {
            write_runs(_opts, total, ran, failed);
        }

        flush_report(_opts);

        return code;
    }

    // module_pointers
    //   the modules of a suite, as run_specs takes them.
    inline
    std::vector<const module_spec*> module_pointers(
        const std::vector<module_spec>& _modules
    )
    {
        std::vector<const module_spec*> out;
        std::size_t                     m = 0;

        out.reserve(_modules.size());

        for (m = 0; m < _modules.size(); ++m)
        {
            out.push_back(&_modules[m]);
        }

        return out;
    }
}

// run_module
//   the whole flow for ONE suite, as the framework's defaults - the build's
// knobs - say: run each test once a run (run_module_tests), its checks
// counted through the C face's check sink, then lower the run into the
// six-kind tree and describe it, and project the same run onto a
// report_builder feeding the console and (when _pdf is non-null) a PDF, and
// onto the |...| table.  Returns the report's process exit code.
inline
int run_module(
    const module_spec& _module,
    const char*        _title,
    const char*        _subtitle = nullptr,
    const char*        _pdf = nullptr
)
{
    return internal::run_specs(std::vector<const module_spec*>(1, &_module),
                               true,
                               nullptr,
                               nullptr,
                               _title,
                               _subtitle,
                               _pdf,
                               default_test_options());
}

// run_suite
//   the whole flow for the UNION of suites: run every module's tests once a
// run, then build one tree rooted at a test_suite carrying every module as a
// subtree (compact summary), then a single report with one module band per
// spec, to the console and (when _pdf is non-null) one PDF covering them
// all.  A stop in one module leaves the later ones not run.  Returns the
// report's exit code.
inline
int run_suite(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<module_spec>& _modules,
    const char*                     _title,
    const char*                     _pdf = nullptr
)
{
    return internal::run_specs(internal::module_pointers(_modules),
                               false,
                               _suite_name,
                               _suite_descriptor,
                               _title,
                               nullptr,
                               _pdf,
                               default_test_options());
}


// run_module  (options-driven overload)
//   the same one-suite flow as the convenience overload above, but the report
// / PDF view is configured by a caller-supplied test_option_set
// (test_options.hpp) instead of the bare _pdf char*.  The option set already
// carries the document / output_file / split / show decisions, so this overload
// SEEDS the report_builder from it and does NOT call use_pdf().  Select the PDF
// face the documented way -
//     opts.set<test_option::document>(test_doc_type::pdf);
//     opts.set<test_option::output_file>("suite.pdf");
// - or leave `document` at its `text` default for a console-only run.  The
// run's settings (colour, timing, stopping, the filter, the table,
// repeating, updating) come from the set too.  Each test runs once a run.
inline
int run_module(
    const module_spec&     _module,
    const char*            _title,
    const char*            _subtitle,
    const test_option_set& _opts
)
{
    return internal::run_specs(std::vector<const module_spec*>(1, &_module),
                               true,
                               nullptr,
                               nullptr,
                               _title,
                               _subtitle,
                               nullptr,
                               _opts);
}

// run_suite  (options-driven overload)
//   the union-of-suites flow, configured by a caller-supplied test_option_set
// instead of the bare _pdf char*: the option set decides document /
// output_file / split / show and the run's settings, so the builder is seeded
// from it and use_pdf() is not called.  With split == per_module the run
// writes one document per module; whole_run (the default) writes a single
// document covering every suite.  Each test runs once a run.
inline
int run_suite(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<module_spec>& _modules,
    const char*                     _title,
    const test_option_set&          _opts
)
{
    return internal::run_specs(internal::module_pointers(_modules),
                               false,
                               _suite_name,
                               _suite_descriptor,
                               _title,
                               nullptr,
                               nullptr,
                               _opts);
}


///////////////////////////////////////////////////////////////////////////////
///                XVI.  COMMAND LINE                                       ///
///////////////////////////////////////////////////////////////////////////////

// parse_command_line
//   reads the C face's flags (d_test_suite_options_parse) into _opts, over
// what it holds: --failures, --tests, --checks, --no-table, --filter=TEXT,
// --output=WHERE, --color=WHEN, --timing, --time-unit=UNIT,
// --stop-on-failure, --max-failures=N, --repeat=N, --repeat-until=WHEN,
// --update and --help.  --failures shows failures and skips; --tests and
// --checks show every result, the C++ report listing no check by itself.
// --output=stdout or stderr is the console; none turns the console off; a
// path is given back in _output, for the caller to open, since the set
// holds no file it owns.  Returns 0, 1 after --help, or -1 for a refused
// argument, the usage then printed where the report goes.
inline
int parse_command_line(
    int              _argc,
    char**           _argv,
    test_option_set& _opts,
    std::string*     _output = nullptr
)
{
    dj_test_suite_options c;

    d_test_suite_options_init(&c);

    const bool failures = ( (show(_opts) == DTestShow::failures_only) ||
                            (show(_opts) == DTestShow::failures_and_skipped) );

    c.show            = (failures) ? D_TEST_SUITE_SHOW_FAILURES
                                   : D_TEST_SUITE_SHOW_TESTS;
    c.table           = show_table(_opts);
    c.color           = static_cast<int>(color(_opts));
    c.stream          = report_console(_opts);
    c.filter          = nullptr;
    c.ostream         = report_ostream(_opts);
    c.output          = nullptr;
    c.timing          = show_timing(_opts);
    c.time_unit       = static_cast<int>(time_unit(_opts));
    c.stop_on_failure = stop_on_failure(_opts);
    c.max_failures    = max_failures(_opts);
    c.repeat          = run_repeat(_opts);
    c.repeat_until    = static_cast<int>(run_repeat_until(_opts));
    c.update          = run_update(_opts);

    const int seeded_show = c.show;
    const int parsed      = d_test_suite_options_parse(&c, _argc, _argv);

    // --help, or a refused argument: the set is left as it was
    if (parsed != 0)
    {
        return parsed;
    }

    // a show the command line changed; any other keeps its finer value
    if (c.show != seeded_show)
    {
        _opts.show = (c.show == D_TEST_SUITE_SHOW_FAILURES)
                         ? DTestShow::failures_and_skipped
                         : DTestShow::all;
    }

    _opts.table           = c.table;
    _opts.color           = static_cast<DTestColor>(c.color);
    _opts.show_timing     = c.timing;
    _opts.time_unit       = static_cast<DTestTimeUnit>(c.time_unit);
    _opts.stop_on_failure = c.stop_on_failure;
    _opts.max_failures    = c.max_failures;
    _opts.repeat          = c.repeat;
    _opts.repeat_until    = static_cast<DTestRepeatUntil>(c.repeat_until);
    _opts.update          = c.update;

    if (c.filter != nullptr)
    {
        _opts.filter = c.filter;
    }

    // the output: none, a path for the caller, or a console stream
    if ( (c.output != nullptr) &&
         (std::string(c.output) == D_TEST_SUITE_OUTPUT_NONE) )
    {
        _opts.sinks = static_cast<DTestSink>(
            static_cast<unsigned>(_opts.sinks) &
            ~static_cast<unsigned>(DTestSink::console));
    }
    else if (c.output != nullptr)
    {
        _opts.ostream = nullptr;

        if (_output != nullptr)
        {
            *_output = c.output;
        }
    }
    else
    {
        _opts.ostream = c.ostream;

        if (c.stream != nullptr)
        {
            _opts.console = c.stream;
        }
    }

    return 0;
}

namespace internal
{
    // run_argv
    //   the argv runners' common part: the default options, the command
    // line over them, the output file opened for the run's length, then
    // run_specs.  --help passes; a refused argument, or an output that
    // cannot be opened, is an error (2), as in the C face.
    inline
    int run_argv(
        int                                    _argc,
        char**                                 _argv,
        const std::vector<const module_spec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle
    )
    {
        test_option_set opts = default_test_options();
        std::string     path;
        const int       parsed = parse_command_line(_argc, _argv, opts, &path);

        if (parsed != 0)
        {
            return (parsed > 0) ? D_TEST_SUITE_EXIT_PASSED
                                : D_TEST_SUITE_EXIT_ERROR;
        }

        std::FILE* file = nullptr;

        // a path: the console report goes to the file, opened here
        if (!path.empty())
        {
#if D_ENV_COMPILER_MSVC_FAMILY
            if (fopen_s(&file, path.c_str(), "w") != 0)
            {
                file = nullptr;
            }
#else
            file = std::fopen(path.c_str(), "w");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

            if (file == nullptr)
            {
                std::fprintf(stderr,
                             "error: could not open the report's output "
                             "'%s'\n",
                             path.c_str());

                return D_TEST_SUITE_EXIT_ERROR;
            }

            opts.console = file;
        }

        const int code = run_specs(_modules,
                                   _one,
                                   _suite_name,
                                   _suite_descriptor,
                                   _title,
                                   _subtitle,
                                   nullptr,
                                   opts);

        if (file != nullptr)
        {
            std::fclose(file);
        }

        return code;
    }
}

// run_module  (command line)
//   a whole runner for one module: the framework's defaults, the command
// line over them (parse_command_line), then the one-suite flow.  A runner's
// main is one call:
//     return run_module(argc, argv, my_spec(), "my tests");
inline
int run_module(
    int                _argc,
    char**             _argv,
    const module_spec& _module,
    const char*        _title,
    const char*        _subtitle = nullptr
)
{
    return internal::run_argv(_argc,
                              _argv,
                              std::vector<const module_spec*>(1, &_module),
                              true,
                              nullptr,
                              nullptr,
                              _title,
                              _subtitle);
}

// run_suite  (command line)
//   a whole runner for several modules, as run_module's is for one.
inline
int run_suite(
    int                             _argc,
    char**                          _argv,
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<module_spec>& _modules,
    const char*                     _title
)
{
    return internal::run_argv(_argc,
                              _argv,
                              internal::module_pointers(_modules),
                              false,
                              _suite_name,
                              _suite_descriptor,
                              _title,
                              nullptr);
}

NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_DEFAULTS_HPP
