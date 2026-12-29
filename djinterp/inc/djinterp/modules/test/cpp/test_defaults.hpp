/*******************************************************************************
* djinterp [test]                                              test_defaults.hpp
*
* DTest's default vocabulary and its one-call runners.
*   The six built-in test kinds and the framework's default kind set, the node
* factories that stamp each node's metadata (a name and a descriptor), and an
* enriched-tree authoring surface that turns plain `bool()` test functions
* into a rank-checked forest of kinded, metadata-carrying nodes; and the
* runners that run a module's tests once and show that run as a tree, a
* console report and a document.
*
*   This header is the one source of the framework's default vocabulary of
* test types: every built-in kind id, its rank and its leaf flag are defined
* here and nowhere else. test_kind.hpp, test_object.hpp and test_tree.hpp are
* kind-agnostic on purpose; this header supplies the vocabulary they resolve
* against.
*
*   Kinds, not a registry. The old test_type<Container> registry (and its
* test_type.hpp) is retired. Kinds live as a flat range of DTestKind records
* (test_kind.hpp); the resolved queries (rank_of, is_leaf, can_be_child_of
* and the rest) read that range directly. default_test_kinds() gives the
* six-record set, ready to seed a DTestTree, so its rank-checked append_child
* enforces the nesting suite > module > block > unit_test > {test_fn, assert}
* by structure. The kinds, ranked lowest to highest:
*
*     0  assert       a single boolean assertion             (leaf)
*     1  test_fn      a wrapper around one bool() function   (leaf)
*     2  unit_test    one named test (a group of asserts)    (interior)
*     3  test_block   a section: a group of unit tests       (interior)
*     4  test_module  a module: a group of blocks            (interior)
*     5  test_suite   the whole run: a group of modules      (interior)
*
*   Metadata on the node. A node's presentation metadata is not an option slot
* (DTestOption carries rendering and packaging knobs only): it lives on each
* node's DTestMetadata container (test_object.hpp). Every factory here stamps
* a "name" and a "descriptor" entry, which are what the report model and the
* PDF renderer read back.
*
*   Enriched authoring. DModuleSpec, DBlockSpec and DTestSpec describe a
* module's tests as plain data (each test a name, a descriptor and its bool()
* function). build_enriched_tree() lowers a DModuleSpec, or a run of one, to a
* six-kind DTestTree whose test_fn leaves carry their functions' verdicts. A
* runner hands the same spec to a DReportBuilder for the PDF (the name heads
* the unit; the descriptor is its assertion line).
*
*   The runners. run_module and run_suite build the six-kind tree and describe
* it (the structure, with each node's metadata) and project the same spec onto
* a DReportBuilder that feeds the console and an optional PDF (the roll-up the
* document renders). describe_tree, tree_summary and drive_report are the
* lower-level pieces, so a runner can compose its own flow. They were once
* test_spec_runner.hpp, now a thin shim onto this header, so this header
* reaches the report and PDF stack (test_report_runner.hpp): a unit that wants
* only the kinds, the factories and the handler includes the granular headers
* (test_kind.hpp, test_object.hpp, test_tree.hpp, test_handler.hpp) instead.
*
*   One run, counted checks. The runners run each test once (run_module_tests,
* a DTestRun for each test) and build the tree, the report and the results
* table from that run. run_test installs the C face's check sink
* (test_suite.h) for the test's length, so its D_TEST_REQUIRE, D_TEST_EXPECT,
* D_TEST_SKIP and D_TEST_NOTE are counted and kept as a C suite counts and
* keeps them: a failed expectation fails the test, a test with no check is one
* check of its return, and a skip is neither passed nor failed. Each report
* row carries its test's count, so the report's assertion figures are the
* checks the suite made. Every runner links DTest's C face, djinterp_c_test,
* for the sink.
*
*   C++11 is the floor of the authoring surface, the tree and the handler, but
* the tree's nary_tree.hpp needs C++17, so the header is empty below it; the
* report bridge rides the PDF stack's C++17 gate, below which a run stays
* console-only (test_report_runner.hpp).
*
* HOW TO USE
* ----------
*   A suite lists its tests as a DModuleSpec of DBlockSpecs of DTestSpecs
* (sections 2 to 7 of docs/djinterp_testing.html), and its runner hands the
* spec over:
*
*     int main()
*     {
*         return run_module(counter_spec(), "test_counter");
*     }
*
*   run_suite runs several modules as one; build_enriched_tree and
* describe_tree are the lower-level pieces. Tests that register themselves
* (test_register.h's D_TEST) run through this face by run_registered, or
* D_TEST_CPP_MAIN for a main that does nothing else.
*
* OPTIONS
* -------
*   A DTestOptionSet (test_options.hpp), whose defaults come from
* default_test_options(). run_module and run_suite take one, and the console
* and PDF reports follow it: colour, timing and its unit, stopping early, the
* filter, the results table, repeating and the update mode run as the C
* face's do, and so do a line of marks, the slowest tests and focus
* (c/test_suite.h, 3.17). parse_command_line reads the C face's flags into
* one, and the argv overloads of run_module and run_suite are whole runners,
* which keep a watch where the flags ask for one (--watch).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The options' defaults are the C face's
* knobs (cfg_test_suite.h), read where test_options.hpp builds them.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_defaults.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.26
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  METADATA
    --------
    1.  test_metadata_type
    2.  The tag helpers
2.  THE KINDS
    ---------
    1.  The kind ids
    2.  The default kind set
3.  NODES
    -----
    1.  A node's name and descriptor
    2.  The factories
    3.  The master template
4.  AUTHORING AND RUNNING
    ---------------------
    1.  The specs
    2.  A run's records
    3.  DTestListeners
    4.  DTestRunControl
    5.  Running one test
    6.  Running a module
    7.  Lowering to the tree
5.  RECORDING
    ---------
    1.  The assertions
    2.  The unit tests
6.  THE TEMPLATES
    -------------
    1.  Numbered leaves
    2.  The runner's
7.  VALUE EVENTS
    ------------
8.  THE DEFAULT HANDLER
    -------------------
    1.  DDefaultTestHandler
9.  THE TREE VIEW
    -------------
    1.  status_word
    2.  describe_tree
        tree_summary
10. THE REPORT VIEW
    ---------------
    1.  drive_report
    2.  The results table
11. THE ENTRY POINTS
    ----------------
    1.  The flow
    2.  run_module
        run_suite
12. THE COMMAND LINE
    ----------------
    1.  parse_command_line
    2.  The whole runners
    3.  Registered tests
*/

#ifndef DJINTERP_TEST_DEFAULTS_HPP
#define DJINTERP_TEST_DEFAULTS_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but the nary_tree.hpp it
// reaches needs C++17. Every level compiles first; a port down waits until
// something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>   // std::lower_bound, std::binary_search, std::max,
                       // std::stable_partition
#include <atomic>      // std::atomic, std::atomic_flag
#include <csignal>     // SIGABRT, std::signal
#include <cstddef>     // std::size_t, std::ptrdiff_t
#include <cstdio>      // std::printf, std::snprintf, std::FILE
#include <cstdlib>     // std::free, std::_Exit
#include <cstring>     // std::strcmp
#include <deque>       // std::deque
#include <functional>  // std::function
#include <initializer_list>  // std::initializer_list, the tags' parts
#include <memory>      // std::shared_ptr
#include <string>      // std::string, std::to_string
#include <utility>     // std::pair
#include <vector>      // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"        // framework root
#include "../../../c/util/timer/timer.h"   // d_clock_ns
#include "../../../cpp/event/event_common.hpp"  // D_EVENT
#include "../c/test_suite.h"                // dj_test_check_sink
#include "../c/test_event.h"                // dj_test_event_payload
#include "./test_common.hpp"                // DTestTypeId, DTestStatus
#include "./test_event.hpp"                 // the D_EVENT tags
#include "./test_handler.hpp"               // DTestHandler
#include "./test_options.hpp"               // DTestOptionSet
#include "./test_printer.hpp"               // DTestPrinter
#include "./test_object.hpp"                // DBasicTest, make_interior
#include "./test_kind.hpp"                  // DTestKind, the kind queries
#include "./test_tree.hpp"                  // DTestTree
#include "./output/test_report_runner.hpp"  // DReportBuilder
#include "../config/c/cfg_test_suite.h"     // the knobs
#include "./output/test_report.hpp"         // DTestReport
// posix (where test_suite.h finds fork)
#if ( ( D_TEST_SUITE_HAS_ISOLATE || D_TEST_SUITE_HAS_JOBS ) &&               \
      !defined(_WIN32) )
    #include <cerrno>      // errno, EINTR
    #include <poll.h>      // poll
    #include <signal.h>    // kill, SIGKILL, sigaction, SIGPIPE
    #include <sys/wait.h>  // waitpid, WIFSIGNALED
    #include <unistd.h>    // fork, pipe, read, write, close, _exit
#endif  // D_TEST_SUITE_HAS_ISOLATE || D_TEST_SUITE_HAS_JOBS
// windows (worker processes, the program run again, read and write their
// pipes through the runtime's descriptors)
#if ( D_TEST_SUITE_HAS_JOBS &&                                                \
      defined(_WIN32) )
    #include <io.h>        // _read, _write, _close
#endif  // D_TEST_SUITE_HAS_JOBS and _WIN32
// std (where test_suite.h builds worker threads)
#if D_TEST_SUITE_HAS_JOB_THREADS
    #include <condition_variable>  // std::condition_variable
    #include <mutex>               // std::mutex, std::unique_lock
    #include <new>                 // std::nothrow
    #include <thread>              // std::thread
#endif  // D_TEST_SUITE_HAS_JOB_THREADS
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // the fixed widths

// D_INTERNAL_TEST_JOBS_ANY
//   constant: 1 when a run's jobs are built at all: worker processes, worker
// threads, or both (c/test_jobs.h).
#define D_INTERNAL_TEST_JOBS_ANY                                               \
    ( D_TEST_SUITE_HAS_JOBS || D_TEST_SUITE_HAS_JOB_THREADS )

NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  METADATA
//==============================================================================

// 1.1    test_metadata_type
//------------------------------------------------------------------------------
// test_metadata_type
//   type: a sorted vector of tag strings: the optional tags a node may carry
// (labels, categories, owners) beside its "name" and "descriptor" entries.
// The helpers below keep it sorted. It is not an option slot: DTestOption
// carries rendering and packaging knobs only.
using test_metadata_type = std::vector<std::string>;

// 1.2    The tag helpers
//------------------------------------------------------------------------------
/**
 * @brief Inserts `_tag` into the sorted `_meta` at its sorted place; a tag
 *        already there is left alone.
 *
 * @warning Allocates.
 *
 * @param[in,out] _meta  the sorted tags.
 * @param[in]     _tag   the tag.
 *
 * @pre  `_meta` is sorted.
 * @post `_meta` is sorted and holds `_tag` once.
 */
inline
void
metadata_insert(
    test_metadata_type& _meta,
    const std::string&  _tag
)
{
    auto pos = std::lower_bound(_meta.begin(),
                                _meta.end(),
                                _tag);

    // a tag already there is not inserted again
    if ( (pos != _meta.end()) &&
         (*pos == _tag) )
    {
        return;
    }

    _meta.insert(pos,
                 _tag);

    return;
}

/**
 * @brief Says whether the sorted `_meta` holds `_tag`.
 *
 * @param[in] _meta  the sorted tags.
 * @param[in] _tag   the tag.
 *
 * @pre  `_meta` is sorted.
 * @return `true` when it holds it.
 *
 * A binary search.
 */
inline
bool
metadata_contains(
    const test_metadata_type& _meta,
    const std::string&        _tag
)
{
    return std::binary_search(_meta.begin(),
                              _meta.end(),
                              _tag);
}

/**
 * @brief Removes `_tag` from the sorted `_meta`.
 *
 * @param[in,out] _meta  the sorted tags.
 * @param[in]     _tag   the tag.
 *
 * @pre  `_meta` is sorted.
 * @post `_meta` is sorted and does not hold `_tag`.
 * @return `true` when the tag was there and is removed.
 */
inline
bool
metadata_remove(
    test_metadata_type& _meta,
    const std::string&  _tag
)
{
    auto pos = std::lower_bound(_meta.begin(),
                                _meta.end(),
                                _tag);

    // a tag that is not there
    if ( (pos == _meta.end()) ||
         (*pos != _tag) )
    {
        return false;
    }

    _meta.erase(pos);

    return true;
}


//==============================================================================
// 2.  THE KINDS
//==============================================================================

// 2.1    The kind ids
//------------------------------------------------------------------------------
//   six kinds, ranked lowest to highest. The two leaves (assert, test_fn)
// carry work; the four interior kinds carry structure. A child's rank not
// above its parent's, with the leaf flag, is what DTestTree's append_child
// enforces, so the nesting
//
//     test_suite > test_module > test_block > unit_test > {test_fn, assert}
//
// is structural, not a convention. The older ids test_kind_test and
// test_kind_module are kept as aliases of unit_test's and test_module's.

// test_kind_assert
//   value: the id of a single boolean assertion. Rank 0, a leaf.
D_STATIC_CONSTEXPR DTestTypeId test_kind_assert = 0;

// test_kind_test_fn
//   value: the id of a wrapper around one bool() test function. Rank 1, a
// leaf: its verdict is what the wrapped function returns.
D_STATIC_CONSTEXPR DTestTypeId test_kind_test_fn = 1;

// test_kind_unit_test
//   value: the id of one named unit test (a group of assertions, often the
// body of one tests_* function). Rank 2, interior.
D_STATIC_CONSTEXPR DTestTypeId test_kind_unit_test = 2;

// test_kind_test_block
//   value: the id of a test block, a named section grouping unit tests.
// Rank 3, interior.
D_STATIC_CONSTEXPR DTestTypeId test_kind_test_block = 3;

// test_kind_test_module
//   value: the id of a test module, a group of blocks covering one header.
// Rank 4, interior.
D_STATIC_CONSTEXPR DTestTypeId test_kind_test_module = 4;

// test_kind_test_suite
//   value: the id of the whole run, a group of modules. Rank 5, interior, the
// top of the hierarchy.
D_STATIC_CONSTEXPR DTestTypeId test_kind_test_suite = 5;

// test_kind_count
//   value: how many built-in kinds there are.
D_STATIC_CONSTEXPR std::size_t test_kind_count = 6;

// test_kind_test
//   value: the older spelling of test_kind_unit_test.
D_STATIC_CONSTEXPR DTestTypeId test_kind_test = test_kind_unit_test;

// test_kind_module
//   value: the older spelling of test_kind_test_module.
D_STATIC_CONSTEXPR DTestTypeId test_kind_module = test_kind_test_module;

// 2.2    The default kind set
//------------------------------------------------------------------------------
/**
 * @brief Gives the framework's default kind set: six records, ranked lowest
 *        to highest.
 *
 * @warning Allocates.
 *
 * @return the records, as a flat std::vector<DTestKind>.
 *
 * Ready to seed a DTestTree, so its rank-checked append_child enforces suite >
 * module > block > unit_test > {test_fn, assert}: test_kind.hpp's resolved
 * queries (rank_of, is_leaf, name_of, can_be_child_of) take any range of
 * records, so it drops straight into DTestTree<DBasicTest>. Each record's
 * default_options is left null; a caller that wants per-kind rendering
 * defaults owns a DTestOptionSet and points the record at it.
 */
D_INLINE
std::vector<DTestKind>
default_test_kinds()
{
    std::vector<DTestKind> kinds{};

    kinds.reserve(test_kind_count);

    kinds.push_back(make_test_kind(test_kind_assert,
                                   "assert",
                                   0,
                                   true));
    kinds.push_back(make_test_kind(test_kind_test_fn,
                                   "test_fn",
                                   1,
                                   true));
    kinds.push_back(make_test_kind(test_kind_unit_test,
                                   "unit_test",
                                   2,
                                   false));
    kinds.push_back(make_test_kind(test_kind_test_block,
                                   "test_block",
                                   3,
                                   false));
    kinds.push_back(make_test_kind(test_kind_test_module,
                                   "test_module",
                                   4,
                                   false));
    kinds.push_back(make_test_kind(test_kind_test_suite,
                                   "test_suite",
                                   5,
                                   false));

    return kinds;
}

// DEnrichedTree
//   type: the framework's default enriched forest: a DTestTree of DBasicTest
// nodes classified by the six default kinds. It is named here, not in
// test_tree.hpp, as it needs DBasicTest and the default kind set, both of
// which this header brings.
using DEnrichedTree = DTestTree<DBasicTest>;

/**
 * @brief Gives an empty DEnrichedTree seeded with default_test_kinds(), so
 *        every append_child is checked against the six kinds' ranks and leaf
 *        flags.
 *
 * @warning Allocates.
 *
 * @return the tree.
 */
D_INLINE
DEnrichedTree
make_enriched_tree()
{
    return DEnrichedTree(default_test_kinds());
}


//==============================================================================
// 3.  NODES
//==============================================================================
//   a node's presentation metadata is its own, on DBasicTest's DTestMetadata
// container, never an option slot.

// 3.1    A node's name and descriptor
//------------------------------------------------------------------------------
/**
 * @brief Writes the "name" and the "descriptor" metadata entries onto
 *        `_node`, each when it is given.
 *
 * @warning Allocates.
 *
 * @param[in,out] _node        the node.
 * @param[in]     _name        its name, or `nullptr` for none.
 * @param[in]     _descriptor  its descriptor, or `nullptr` for none.
 *
 * Every factory below goes through it, so the two keys are spelled once.
 */
D_INLINE
void
set_identity(
    DBasicTest& _node,
    const char* _name,
    const char* _descriptor = nullptr
)
{
    // the name, when given
    if (_name != nullptr)
    {
        _node.metadata().set("name",
                             _name);
    }

    // the descriptor, when given
    if (_descriptor != nullptr)
    {
        _node.metadata().set("descriptor",
                             _descriptor);
    }

    return;
}

/**
 * @brief Gives `_node`'s "name" entry.
 *
 * @warning Allocates.
 *
 * @param[in] _node  the node.
 * @return the name, or an empty string when it has none.
 */
D_INLINE
std::string
node_name(
    const DBasicTest& _node
)
{
    return _node.metadata().get("name");
}

/**
 * @brief Gives `_node`'s "descriptor" entry.
 *
 * @warning Allocates.
 *
 * @param[in] _node  the node.
 * @return the descriptor, or an empty string when it has none.
 */
D_INLINE
std::string
node_descriptor(
    const DBasicTest& _node
)
{
    return _node.metadata().get("descriptor");
}

// 3.2    The factories
//------------------------------------------------------------------------------
//   each factory gives its node a name and a descriptor through set_identity
// (3.1). The two leaves take a result; the four interior nodes are made
// pending, and their descendants resolve them once the tree is walked.

/**
 * @brief Makes an assertion leaf (rank 0).
 *
 * @warning Allocates.
 *
 * @param[in] _result        whether it passed.
 * @param[in] _name          its name, or `nullptr` for none.
 * @param[in] _descriptor    its descriptor, or `nullptr` for none.
 * @param[in] _message_pass  its message when it passed, or `nullptr`.
 * @param[in] _message_fail  its message when it failed, or `nullptr`.
 * @return the leaf.
 *
 * Neither D_CONSTEXPR nor D_NOEXCEPT: filling the metadata may allocate.
 */
D_INLINE
DBasicTest
make_assert(
    bool        _result,
    const char* _name = nullptr,
    const char* _descriptor = nullptr,
    const char* _message_pass = nullptr,
    const char* _message_fail = nullptr
)
{
    DBasicTest t(test_kind_assert,
                 _result);

    set_identity(t,
                 _name,
                 _descriptor);

    // the message when it passed, when given
    if (_message_pass != nullptr)
    {
        t.metadata().set("message_pass",
                         _message_pass);
    }

    // and when it failed
    if (_message_fail != nullptr)
    {
        t.metadata().set("message_fail",
                         _message_fail);
    }

    return t;
}

/**
 * @brief Makes a test_fn leaf (rank 1): the wrapper around one bool()
 *        function, whose verdict is what the function returned.
 *
 * @warning Allocates.
 *
 * @param[in] _result      what the function returned.
 * @param[in] _name        its name, or `nullptr` for none.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the leaf.
 */
D_INLINE
DBasicTest
make_test_fn(
    bool        _result,
    const char* _name = nullptr,
    const char* _descriptor = nullptr
)
{
    DBasicTest t(test_kind_test_fn,
                 _result);

    set_identity(t,
                 _name,
                 _descriptor);

    return t;
}

/**
 * @brief Makes a unit_test node (rank 2), pending: one named test (the body of
 *        one tests_* function), grouping its assertions or its test_fn leaf.
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the node.
 */
D_INLINE
DBasicTest
make_unit_test(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    DBasicTest t = make_interior(test_kind_unit_test,
                                 _name);

    // the descriptor, when given
    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor",
                         _descriptor);
    }

    return t;
}

/**
 * @brief Makes a test_block node (rank 3), pending: a named section grouping
 *        unit tests (one translation unit's).
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the node.
 */
D_INLINE
DBasicTest
make_test_block(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    DBasicTest t = make_interior(test_kind_test_block,
                                 _name);

    // the descriptor, when given
    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor",
                         _descriptor);
    }

    return t;
}

/**
 * @brief Makes a test_module node (rank 4), pending: a group of blocks
 *        covering one header or subsystem.
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the node.
 */
D_INLINE
DBasicTest
make_test_module(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    DBasicTest t = make_interior(test_kind_test_module,
                                 _name);

    // the descriptor, when given
    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor",
                         _descriptor);
    }

    return t;
}

/**
 * @brief Makes the test_suite root (rank 5), pending: the whole run, a group
 *        of modules, and what DTestTree::add_root takes.
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the root.
 */
D_INLINE
DBasicTest
make_test_suite(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    DBasicTest t = make_interior(test_kind_test_suite,
                                 _name);

    // the descriptor, when given
    if (_descriptor != nullptr)
    {
        t.metadata().set("descriptor",
                         _descriptor);
    }

    return t;
}

/**
 * @brief The older spelling of make_unit_test.
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the node.
 */
D_INLINE
DBasicTest
make_test_case(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    return make_unit_test(_name,
                          _descriptor);
}

/**
 * @brief The older spelling of make_test_module.
 *
 * @warning Allocates.
 *
 * @param[in] _name        its name.
 * @param[in] _descriptor  its descriptor, or `nullptr` for none.
 * @return the node.
 */
D_INLINE
DBasicTest
make_module(
    const char* _name,
    const char* _descriptor = nullptr
)
{
    return make_test_module(_name,
                            _descriptor);
}

// 3.3    The master template
//------------------------------------------------------------------------------
// TEST_TPL_MASTER_SUITE
//   constant: the whole run's report as one template, its %key% fields filled
// when it is rendered.
D_STATIC const char* const TEST_TPL_MASTER_SUITE =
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


//==============================================================================
// 4.  AUTHORING AND RUNNING
//==============================================================================
//   the plain bool() test functions become a rank-checked forest of kinded,
// metadata-carrying nodes in two moves: the shape is described as plain data
// (DModuleSpec, DBlockSpec and DTestSpec, aggregates of string literals and
// function pointers), and that data is lowered to a six-kind DTestTree. The
// lowering stamps a "name" and a "descriptor" on every node and records each
// test function's verdict on a test_fn leaf, from one run of the module
// (run_module_tests). That same run is what a runner hands a DReportBuilder
// for the PDF, so the tree and the document are two views of one description
// and one run, and the name and descriptor reach both.
//   A tests_* function returns one aggregate bool, and run_test counts its
// checks for the report; in the tree each is one unit_test wrapping one
// test_fn leaf with its verdict. An assert leaf (rank 0) is a valid child of
// a unit_test too; make_assert makes one.

// 4.1    The specs
//------------------------------------------------------------------------------
// DTestFnPtr
//   type: what every unit test is: a function of no arguments returning true
// when all its checks passed. It mirrors the report runner's DTestPredicateFn
// (test_report_runner.hpp), spelled here so the specs below read without a
// type of another header.
using DTestFnPtr = bool (*)();

// DTestHook
//   type: a setup, teardown, before_each or after_each hook, as the C face's
// fn_test_hook: it returns false when it failed. A failed setup or
// before_each acts on the tests it guards as the options' hook_failure says;
// a failed teardown or after_each fails the test it closes (a block's or
// module's last that ran). Any callable: a function, or a lambda holding a
// fixture.
using DTestHook = std::function<bool()>;

// DTestSpec
//   struct: one unit test: a name, a descriptor, the function to run, and its
// own time limit in milliseconds, 0 for the run's (the options' timeout_ms).
// Lowered to a unit_test node wrapping a test_fn leaf. In all three specs the
// names default to "" and DTestSpec's fn to nullptr, so a spec declared
// without braces is empty rather than indeterminate. The C face's
// D_TEST_CASE and D_TEST_CASE_TIMEOUT make its rows too, its place, the file
// and line it is written at, with them (c/test_suite.h, 2.3.2).
struct DTestSpec
{
    const char*         name       = "";       // its name
    const char*         descriptor = "";       // what it verifies
    DTestFnPtr          fn         = nullptr;  // the test
    unsigned long       timeout_ms = 0;        // its own limit; 0 the run's
    const char*         tags       = nullptr;  // its tags (c/test_marks.h)
    const dj_test_each* each       = nullptr;  // its cases (c/test_each.h)
    const char*         file       = nullptr;  // the file it is written in
    unsigned long       line       = 0;        // its line there; 0 not known
    std::size_t         each_index =           // the case a test a case
        static_cast<std::size_t>(-1);          // runs; -1 for every case
};

// DBlockSpec
//   struct: a named section grouping unit tests, with its hooks: setup as it
// opens, before_each and after_each around each test, teardown as it closes.
// Any hook may be left empty. Lowered to a test_block node.
struct DBlockSpec
{
    const char*            name       = "";  // its name
    const char*            descriptor = "";  // what it covers
    std::vector<DTestSpec> tests;            // its tests, in order
    DTestHook              setup;            // as it opens
    DTestHook              teardown;         // as it closes
    DTestHook              before_each;      // before each test
    DTestHook              after_each;       // after each test
    const char*            tags = nullptr;   // its tests' tags
};

// DModuleSpec
//   struct: one header's blocks, with its setup and teardown, run as the
// module opens and closes. Lowered to a test_module node.
struct DModuleSpec
{
    const char*             name       = "";  // its name
    const char*             descriptor = "";  // what it covers
    std::vector<DBlockSpec> blocks;           // its blocks, in order
    DTestHook               setup;            // as it opens
    DTestHook               teardown;         // as it closes
    const char*             tags = nullptr;   // its tests' tags
};

// 4.2    A run's records
//------------------------------------------------------------------------------
// DTestRun
//   struct: what one run of a test function gave: its status (passed, failed
// or skipped, or what a mark, a retry, a quarantine or a fixture made of it:
// xfail, xpass, flaky, quarantined or unresolved, in the C face's verdict
// order), the checks it made, counted as the C face counts them, how
// many of those failed, and what it said, in order (each failed check as
// "FAIL file:line: text", a skip's reason, its notes). run_test makes one,
// and every view of a run is built from these, so a test runs once. A timed
// run carries its time; a test the run stopped before is not run, and stays
// pending; a test the options' filter leaves out, or a paused run omits, is
// not selected, and no view shows it; a skipped test carries its reason; and
// the checks that rewrote their expected text are counted.
struct DTestRun
{
    /**
     * @brief Says whether the test passed.
     *
     * @return `true` when its status is passed, or xpass or flaky, which the
     *         run let through as passes.
     */
    D_NODISCARD
    bool passed() const D_NOEXCEPT
    {
        return test_status_passes(status);
    }

    DTestStatus              status         = DTestStatus::pending;
    std::size_t              checks         = 0;      // checks made
    std::size_t              checks_failed  = 0;      // of them, failed
    std::vector<std::string> said;                    // what it said
    bool                     timed          = false;  // whether it was timed
    double                   elapsed_ns     = 0.0;    // its time
    bool                     not_run        = false;  // the run stopped first
    bool                     selected       = true;   // the filter chose it
    std::size_t              checks_updated = 0;      // texts rewritten
    std::string              skip_reason;             // a skip's reason
    int                      outcome        = 0;      // D_TEST_OUTCOME_*
    std::size_t              attempts       = 0;      // runs past its first
};

// DModuleRun
//   struct: a DModuleSpec's tests, each run once: a DTestRun for each test,
// for each block, in the spec's order. It refers to its spec, which must
// outlive it.
struct DModuleRun
{
    const DModuleSpec*                 module = nullptr;  // the spec
    std::vector<std::vector<DTestRun>> blocks;            // a run per test
};

// 4.3    DTestListeners
//------------------------------------------------------------------------------
// DTestListeners
//   class: a run's listeners, on the C face's event alphabet (test_event.h):
// each is bound to one kind and told, in the order bound, until one returns
// D_TEST_VERDICT_CONSUME. A run tells them what a C suite tells its own
// (d_test_suite_on): the session's start and end (its context a
// dj_test_suite_event_session), each module's and block's start and end and
// each test's start, verdict and end (a dj_test_suite_event_node), and each
// failed check (a dj_test_suite_event_check), so one listener serves both
// faces. Every context is borrowed for the call's length. A C listener binds
// as it is, with its context; the run's JUnit report is one. The typed
// D_EVENT tags of test_event.hpp are the tree walkers', told of a tree
// already run.
class DTestListeners
{
public:
    // listener
    //   type: what a C++ listener is: told the payload, it returns
    // D_TEST_VERDICT_PASS or D_TEST_VERDICT_CONSUME.
    using listener = std::function<int(const dj_test_event_payload&)>;

    // 4.3.1
    // Construction

    /**
     * @brief Makes a set with no listener bound.
     */
    DTestListeners()
        : m_entries(),
          m_next(1)
    {}

    // 4.3.2
    // Binding

    /**
     * @brief Binds `_fn` to the kind `_kind`.
     *
     * @warning Allocates.
     *
     * @param[in] _kind  the kind, from the C face's alphabet.
     * @param[in] _fn    the listener; moved in.
     * @return its handle, for off; 0 for a kind outside the alphabet or an
     *         empty listener.
     */
    std::size_t on(
        int      _kind,
        listener _fn
    )
    {
        return m_bind(_kind,
                      static_cast<listener&&>(_fn),
                      false);
    }

    /**
     * @brief Binds the C listener `_fn` and its context to the kind `_kind`,
     *        as d_test_suite_on does.
     *
     * @warning Allocates.
     *
     * @param[in] _kind     the kind, from the C face's alphabet.
     * @param[in] _fn       the listener, or `nullptr`.
     * @param[in] _context  what it is called with.
     * @return its handle, for off; 0 for a kind outside the alphabet or a
     *         null listener.
     */
    std::size_t on(
        int                 _kind,
        dj_test_listener_fn _fn,
        void*               _context
    )
    {
        return (_fn == nullptr)
                   ? 0u
                   : on(_kind,
                        [_fn, _context](const dj_test_event_payload& _p)
                        {
                            return _fn(_context,
                                       &_p);
                        });
    }

    /**
     * @brief Binds a listener of the run's own (its JUnit report), which a
     *        quiet run still tells.
     *
     * @warning Allocates.
     *
     * @param[in] _kind     the kind, from the C face's alphabet.
     * @param[in] _fn       the C listener, or `nullptr`.
     * @param[in] _context  what it is called with.
     * @return its handle, for off; 0 for a kind outside the alphabet or a
     *         null listener.
     */
    std::size_t own(
        int                 _kind,
        dj_test_listener_fn _fn,
        void*               _context
    )
    {
        return (_fn == nullptr)
                   ? 0u
                   : m_bind(_kind,
                            [_fn, _context](const dj_test_event_payload& _p)
                            {
                                return _fn(_context,
                                           &_p);
                            },
                            true);
    }

    /**
     * @brief Unbinds the listener `_handle` names.
     *
     * @param[in] _handle  the handle on or own gave.
     * @return `true` when it was bound.
     */
    bool off(
        std::size_t _handle
    )
    {
        std::size_t i = 0;

        // the entry with the handle
        for (i = 0; i < m_entries.size(); ++i)
        {
            if (m_entries[i].handle == _handle)
            {
                m_entries.erase(m_entries.begin() +
                                static_cast<std::ptrdiff_t>(i));

                return true;
            }
        }

        return false;
    }

    // 4.3.3
    // Telling

    /**
     * @brief Says how many listeners are bound.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    /**
     * @brief Says whether no listener is bound.
     *
     * @return `true` when none is.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

    /**
     * @brief Tells the listeners bound to `_kind`, in the order bound, until
     *        one consumes the event.
     *
     * @param[in] _kind     the kind.
     * @param[in] _context  the event's context, borrowed for the call.
     * @param[in] _quiet    whether the run is quiet (the options' listeners
     *                      off), when only the run's own are told.
     */
    void fire(
        int         _kind,
        const void* _context,
        bool        _quiet = false
    ) const
    {
        dj_test_event_payload payload{};
        std::size_t           i = 0;

        payload.kind    = static_cast<int32_t>(_kind);
        payload.context = _context;

        // each bound to the kind, until one consumes it
        for (i = 0; i < m_entries.size(); ++i)
        {
            const DEntry& one = m_entries[i];

            if ( (one.kind == _kind)  &&
                 ( (one.own) ||
                   (!_quiet) )        &&
                 (D_TEST_VERDICT_CONSUMED(one.fn(payload))) )
            {
                break;
            }
        }

        return;
    }

private:
    // DEntry
    //   struct: one bound listener: its handle, its kind, the listener, and
    // whether it is the run's own.
    struct DEntry
    {
        std::size_t handle;  // what off takes
        int         kind;    // the kind it is bound to
        listener    fn;      // the listener
        bool        own;     // the run's own, told when quiet
    };

    // 4.3.4
    // Binding, inside

    /**
     * @brief Binds `_fn` to `_kind`, as the run's own when `_own`.
     *
     * @warning Allocates.
     *
     * @param[in] _kind  the kind.
     * @param[in] _fn    the listener; moved from.
     * @param[in] _own   whether it is the run's own.
     * @return its handle; 0 for a kind outside the alphabet, an empty
     *         listener, or a build without the listeners.
     */
    std::size_t m_bind(
        int        _kind,
        listener&& _fn,
        bool       _own
    )
    {
#if !D_INTERNAL_TEST_SUITE_LISTENERS
        // a build without the listeners binds none, as the C face's
        (void)_kind;
        (void)_fn;
        (void)_own;

        return 0;
#endif  // !D_INTERNAL_TEST_SUITE_LISTENERS

        // a kind outside the alphabet, or nothing to call
        if ( (_kind < 0)                                           ||
             (_kind >= static_cast<int>(D_TEST_EVENT_KIND_COUNT))  ||
             (!_fn) )
        {
            return 0;
        }

        DEntry one{};

        one.handle = m_next++;
        one.kind   = _kind;
        one.fn     = static_cast<listener&&>(_fn);
        one.own    = _own;
        m_entries.push_back(static_cast<DEntry&&>(one));

        return m_entries.back().handle;
    }

    std::vector<DEntry> m_entries;  // the listeners, in the order bound
    std::size_t         m_next;     // the next handle
};

// 4.4    DTestRunControl
//------------------------------------------------------------------------------
// DTestArranged
//   struct: where a run's arranged copy of a module came from: the written
// module's place, each block's in it, and each test's in its block, so a
// worker run again finds a test in the program's written specs.
struct DTestArranged
{
    std::size_t                           module = 0;  // the written module's
    std::vector<std::size_t>              blocks;      // each block's
    std::vector<std::vector<std::size_t>> tests;       // each test's
};

// DTestRunControl
//   struct: what carries from one test of a run to the next, across every
// module the run holds: the tests failed so far; whether the run has stopped,
// by the options' stop_on_failure or max_failures, a setup's failure under
// hook_failure stop, or a test's d_test_suite_stop; the listeners the run
// tells, and whether the run is quiet; the nodes' ids, so each node's events
// share one; its line of marks and focus (c/test_suite.h, 3.17); and its
// shard of a split run (3.18).
struct DTestRunControl
{
    std::size_t           failures  = 0;        // tests failed so far
    bool                  stopped   = false;    // whether the run stopped
    bool                  unleaked  = false;    // leaks asked, no checker
    bool                  leaking   = false;    // the open test is judged
    std::size_t           leak_mark = 0;        // and its leak mark
    const DTestListeners* listeners = nullptr;  // whom the run tells
    bool                  quiet     = false;    // the listeners off
    bool                  xpass_fails = (D_INTERNAL_TEST_SUITE_XPASS_FAILS !=
                                         0);     // an unexpected pass fails
    DTestHookFailure      hook_failure = DTestHookFailure::skip;  // what an
                                                 // unresolved test is
    int                   mock_calls = D_INTERNAL_TEST_SUITE_MOCK_CALLS;
                                                 // what an uninteresting
                                                 // call to a mock does
    const dj_test_state*  rerun     = nullptr;  // a rerun's failures, or
                                                // none for every test
    std::size_t           next_id   = 0;        // the next node's id
    int                   jobs_fd   = -1;       // a jobs worker's pipe to its
                                                // parent; -1 for none
    void*                 jobs_mail = nullptr;  // a worker thread's mailbox
                                                // to its parent; none
    std::size_t           jobs_task = 0;        // the task it runs
    dj_test_progress*     progress  = nullptr;  // its line of marks, or none
    bool                  focus     = false;    // only its tests tagged focus
                                                // run
    std::size_t           unfocused = 0;        // the tests focus left out
    dj_test_shard*        shard     = nullptr;  // its share, or the whole run
    std::size_t           other_shards = 0;     // the tests left to the other
                                                // shards
    const std::vector<const DModuleSpec*>*
                          written   = nullptr;  // the run's specs as written
    const std::vector<const DModuleSpec*>*
                          ordered   = nullptr;  // and in its order
    const std::vector<DTestArranged>*
                          arranged  = nullptr;  // where each came from, or
                                                // none where it is written
#if D_TEST_SUITE_HAS_WATCHDOG
    std::shared_ptr<dj_test_watchdog> watchdog;  // started at its first test
#endif  // D_TEST_SUITE_HAS_WATCHDOG
};

// 4.5    Running one test
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The platform's monotonic clock, past any test's clock
     *        (c/test_clock.h): what this face's limits and timings read.
     *
     * @return nanoseconds from a fixed origin.
     */
    inline
    uint64_t
    test_ns()
    {
        return static_cast<uint64_t>(d_test_clock_real_ns());
    }

    // DTestRunRecord
    //   struct: one thing a test said, kept in order by a test run in a child
    // process (isolation), to be told again in the parent: a failed check
    // (kind 0), a skip (1) or a note (2).
    struct DTestRunRecord
    {
        int         kind;         // 0 a failed check, 1 a skip, 2 a note,
                                  // 3 a plan, its count the line, 4 a
                                  // mark, D_TEST_MARK_* the line
        std::string text;         // the check's text, the reason or the note
        std::string message;      // the check's message
        std::string file;         // the check's file
        int         line;         // the check's line
        bool        has_message;  // whether it had a message
        bool        has_file;     // whether it had a file
        bool        has_values;   // whether the check kept its values
        int         op;           // their D_TEST_OP_*
        int         value_kind;   // their D_TEST_VALUE_*
        std::string left_text;    // the left side, as written
        std::string right_text;   // the right, as written
        std::string left;         // the left's value
        std::string right;        // the right's
        bool        has_right;    // whether there is a right side
    };

    // DTestRunTally
    //   struct: the check sink's context while a test runs. A thread the test
    // starts may check too, so the counts are atomic and the lines are taken
    // under a lock; the test joins its threads before it returns, which is
    // when the runner reads them. A failed check is told to the run's
    // listeners, with the test's node, under the same lock; in a child
    // process, each thing said is also kept as a record.
    struct DTestRunTally
    {
        /**
         * @brief Makes an empty tally: no check, no line, not skipped, and
         *        nothing to tell.
         */
        DTestRunTally()
            : checks(0),
              failed(0),
              skipped(false),
              reason(),
              said(),
              control(nullptr),
              view(nullptr),
              records(nullptr),
              planned(false),
              plan(0),
              xfail(false),
              xfail_reason(),
              unsupported(false),
              outcome(0),
              snapshots(0),
              attempts(0),
              after_each_done(false),
              first(),
              unresolved(false)
        {
            lock.clear();
        }

        /**
         * @brief Takes the lock, for a line and what goes with it.
         *
         * @post The calling thread holds the lock.
         *
         * It spins: another thread of the test holds it only for a line.
         */
        void hold()
        {
            // another thread of the test is saying something
            while (lock.test_and_set(std::memory_order_acquire))
            {
                // wait
            }

            return;
        }

        /**
         * @brief Gives the lock back.
         *
         * @pre  The calling thread holds the lock.
         */
        void release()
        {
            lock.clear(std::memory_order_release);

            return;
        }

        /**
         * @brief Keeps `_line`, and marks the test skipped for `_reason` when
         *        `_skip`.
         *
         * @warning Allocates.
         *
         * @param[in] _line    the line; moved in.
         * @param[in] _skip    whether it skips the test.
         * @param[in] _reason  the skip's reason.
         */
        void say(
            std::string        _line,
            bool               _skip,
            const std::string& _reason = std::string()
        )
        {
            hold();

            said.push_back(static_cast<std::string&&>(_line));

            // a skip marks the test
            if (_skip)
            {
                skipped = true;
                reason  = _reason;
            }

            release();

            return;
        }

        std::atomic<std::size_t>     checks;   // checks made
        std::atomic<std::size_t>     failed;   // of them, failed
        std::atomic_flag             lock;     // held for a line
        bool                         skipped;  // whether it skipped
        std::string                  reason;   // why
        std::vector<std::string>     said;     // what it said
        const DTestRunControl*       control;  // the run, for its listeners
        dj_test_suite_event_node*    view;     // the test's node
        std::vector<DTestRunRecord>* records;  // a child's records, or null
        bool                         planned;  // whether it has a plan
        std::size_t                  plan;     // the checks it is to make
        bool                         xfail;    // marked expected to fail
        std::string                  xfail_reason;  // why
        bool                         unsupported;   // marked not applying
        int                          outcome;  // D_TEST_OUTCOME_*, settled
        std::size_t                  snapshots;  // unnamed snapshots checked
        std::size_t                  attempts;   // runs past its first
        bool                         after_each_done;  // ran between them
        std::string                  first;  // the attempt's first failed
                                             // check, "TEXT at FILE:LINE"
        bool                         unresolved;  // a fixture could not be
                                                  // up (c/test_fixture.h)
    };

    /**
     * @brief Counts a failed check: its line kept, its record kept in a
     *        child, and the run's listeners told, with the test's node as it
     *        stands.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally    the test's tally.
     * @param[in]     _text     the check's text, or `nullptr`.
     * @param[in]     _message  its message, or `nullptr`.
     * @param[in]     _file     its file, or `nullptr`.
     * @param[in]     _line     its line.
     * @param[in]     _values   its values, or `nullptr`; each shown side a
     *                          line of its own, after the check's.
     */
    inline
    void
    test_run_fail(
        DTestRunTally&              _tally,
        const char*                 _text,
        const char*                 _message,
        const char*                 _file,
        int                         _line,
        const dj_test_check_values* _values = nullptr
    )
    {
        char              label[D_TEST_EACH_LABEL_MAX] = {0};
        const std::string labelled =
            (d_test_each_label(label,
                               sizeof(label)) == 0u)
                ? std::string()
            : (_message != nullptr)
                ? std::string(label) + ": " + _message
                : std::string(label);
        char* const       shown    = (_values != nullptr)
                                         ? d_test_values_lines(_values,
                                                               "     ")
                                         : nullptr;

        // a check made in a labelled case says which (c/test_each.h)
        if (!labelled.empty())
        {
            _message = labelled.c_str();
        }

        std::string line("FAIL ");

        // where, when it is known
        if (_file != nullptr)
        {
            line += _file;
            line += ':';
            line += std::to_string(_line);
            line += ": ";
        }

        line += (_text != nullptr) ? _text : "";

        // the message, when there is one
        if (_message != nullptr)
        {
            line += " - ";
            line += _message;
        }

        _tally.hold();
        _tally.checks.fetch_add(1,
                                std::memory_order_relaxed);
        _tally.failed.fetch_add(1,
                                std::memory_order_relaxed);
        _tally.said.push_back(static_cast<std::string&&>(line));

        // the attempt's first failure, for a flaky test's note
        if (_tally.first.empty())
        {
            _tally.first = (_text != nullptr) ? _text : "";

            if (_file != nullptr)
            {
                _tally.first += " at ";
                _tally.first += _file;
                _tally.first += ':';
                _tally.first += std::to_string(_line);
            }
        }

        // its values, a line each beneath it
        if (shown != nullptr)
        {
            const char* start = shown;

            for (const char* at = shown; *at != '\0'; ++at)
            {
                if (*at == '\n')
                {
                    _tally.said.push_back(std::string(start,
                                                      at));
                    start = at + 1;
                }
            }

            std::free(shown);
        }

        // a child keeps it for its parent
        if (_tally.records != nullptr)
        {
            DTestRunRecord one{};

            one.kind        = 0;
            one.text        = (_text != nullptr) ? _text : "";
            one.message     = (_message != nullptr) ? _message : "";
            one.file        = (_file != nullptr) ? _file : "";
            one.line        = _line;
            one.has_message = (_message != nullptr);
            one.has_file    = (_file != nullptr);
            one.has_values  = (_values != nullptr);

            // its values, each text kept
            if (_values != nullptr)
            {
                one.op         = _values->op;
                one.value_kind = _values->kind;
                one.left_text  = (_values->left_text != nullptr)
                                     ? _values->left_text : "";
                one.right_text = (_values->right_text != nullptr)
                                     ? _values->right_text : "";
                one.left       = (_values->left != nullptr)
                                     ? _values->left : "";
                one.right      = (_values->right != nullptr)
                                     ? _values->right : "";
                one.has_right  = (_values->right != nullptr);
            }

            _tally.records->push_back(static_cast<DTestRunRecord&&>(one));
        }

        // the run's listeners, told of it with the test's node
        if ( (_tally.control != nullptr)             &&
             (_tally.control->listeners != nullptr)  &&
             (_tally.view != nullptr) )
        {
            dj_test_suite_event_check check{};

            _tally.view->checks        =
                _tally.checks.load(std::memory_order_relaxed);
            _tally.view->checks_failed =
                _tally.failed.load(std::memory_order_relaxed);
            check.node    = _tally.view;
            check.text    = (_text != nullptr) ? _text : "";
            check.message = _message;
            check.file    = _file;
            check.line    = _line;
            check.values  = _values;
            _tally.control->listeners->fire(D_TEST_EVENT_CHECK_FAILED,
                                            &check,
                                            _tally.control->quiet);
        }

        _tally.release();

        return;
    }

    /**
     * @brief The check sink's check: a passed check is counted; a failed one
     *        is counted, kept as a line and told.
     *
     * @warning Allocates, for a failed check.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _result   whether the check passed.
     * @param[in] _text     its text, or `nullptr`.
     * @param[in] _message  its message, or `nullptr`.
     * @param[in] _file     its file, or `nullptr`.
     * @param[in] _line     its line.
     */
    inline
    void
    test_run_check(
        void*       _context,
        bool        _result,
        const char* _text,
        const char* _message,
        const char* _file,
        int         _line
    )
    {
        DTestRunTally* const tally = static_cast<DTestRunTally*>(_context);

        // a passed check is only counted
        if (_result)
        {
            tally->checks.fetch_add(1,
                                    std::memory_order_relaxed);

            return;
        }

        test_run_fail(*tally,
                      _text,
                      _message,
                      _file,
                      _line);

        return;
    }

    /**
     * @brief The check sink's check with values: as test_run_check, a
     *        failed one's values shown beneath it and told.
     *
     * @warning Allocates, for a failed check.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _result   whether the check passed.
     * @param[in] _text     its text, or `nullptr`.
     * @param[in] _values   its values, cut to the run's value_width.
     * @param[in] _file     its file, or `nullptr`.
     * @param[in] _line     its line.
     */
    inline
    void
    test_run_check_values(
        void*                       _context,
        bool                        _result,
        const char*                 _text,
        const dj_test_check_values* _values,
        const char*                 _file,
        int                         _line
    )
    {
        DTestRunTally* const tally = static_cast<DTestRunTally*>(_context);

        // a passed check is only counted
        if (_result)
        {
            tally->checks.fetch_add(1,
                                    std::memory_order_relaxed);

            return;
        }

        test_run_fail(*tally,
                      _text,
                      nullptr,
                      _file,
                      _line,
                      _values);

        return;
    }

    /**
     * @brief The check sink's plan: the test is to make `_count` checks (a
     *        record in a child), held to when it finishes.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _count    the checks it is to make.
     */
    inline
    void
    test_run_plan(
        void*       _context,
        std::size_t _count
    )
    {
        DTestRunTally* const tally = static_cast<DTestRunTally*>(_context);

        tally->hold();
        tally->planned = true;
        tally->plan    = _count;

        // a child keeps it for its parent
        if (tally->records != nullptr)
        {
            DTestRunRecord one{};

            one.kind = 3;
            one.line = static_cast<int>(_count);
            tally->records->push_back(static_cast<DTestRunRecord&&>(one));
        }

        tally->release();

        return;
    }

    /**
     * @brief Marks a test unresolved (c/test_fixture.h), as the C face's
     *        suite does: skipped, its reason the fixture's, or failed,
     *        stopping the run with stop, as the run's hook_failure says; the
     *        first reason holds. In a child, nothing: its parent marks it.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally  the test's tally.
     * @param[in]     _text   "unresolved: " and why.
     */
    inline
    void
    test_run_unresolve(
        DTestRunTally&     _tally,
        const std::string& _text
    )
    {
        const DTestHookFailure how = (_tally.control != nullptr)
                                         ? _tally.control->hook_failure
                                         : DTestHookFailure::skip;

        // the first reason holds; a child's parent marks its own tally
        if ( (_tally.unresolved) ||
             (_tally.records != nullptr) )
        {
            return;
        }

        _tally.hold();
        _tally.unresolved = true;
        _tally.release();

        // skipped, naming the fixture
        if (how == DTestHookFailure::skip)
        {
            _tally.say("skipped: " + _text,
                       true,
                       _text);

            return;
        }

        test_run_fail(_tally,
                      _text.c_str(),
                      nullptr,
                      nullptr,
                      0);

        // with stop, the run ends, as a test that asks for it does
        if (how == DTestHookFailure::stop)
        {
            d_test_suite_stop(nullptr);
        }

        return;
    }

    /**
     * @brief The check sink's mark (c/test_marks.h): expected to fail,
     *        settled as the test finishes; not applying here, a skip whose
     *        reason says so; or unresolved. A record in a child.
     *
     * @warning Allocates.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _mark     D_TEST_MARK_*.
     * @param[in] _reason   why, or `nullptr`.
     */
    inline
    void
    test_run_mark(
        void*       _context,
        int         _mark,
        const char* _reason
    )
    {
        DTestRunTally* const tally  = static_cast<DTestRunTally*>(_context);
        const std::string    reason = (_reason != nullptr)
                                          ? _reason
                                          : "no reason given";

        // a child keeps it for its parent, which marks its own tally
        if (tally->records != nullptr)
        {
            DTestRunRecord one{};

            one.kind = 4;
            one.line = _mark;
            one.text = reason;
            tally->hold();
            tally->records->push_back(static_cast<DTestRunRecord&&>(one));
            tally->release();
        }

        // unresolved: a fixture could not be up (c/test_fixture.h); a
        // child's parent marks it, from the record, so the child's checks
        // carry no second failure
        if (_mark == D_TEST_MARK_UNRESOLVED)
        {
            test_run_unresolve(*tally,
                               "unresolved: " + reason);

            return;
        }

        // expected to fail: settled when the test finishes
        if (_mark == D_TEST_MARK_XFAIL)
        {
            tally->hold();
            tally->xfail        = true;
            tally->xfail_reason = reason;
            tally->release();

            return;
        }

        // not applying here: a skip, counted apart
        tally->hold();
        tally->unsupported = true;
        tally->release();
        tally->say("skipped: unsupported: " + reason,
                   true,
                   "unsupported: " + reason);

        return;
    }

    /**
     * @brief The check sink's skip: the test is skipped, its reason kept as a
     *        line (and as a record in a child).
     *
     * @warning Allocates.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _reason   why, or `nullptr` for "no reason given".
     */
    inline
    void
    test_run_skip(
        void*       _context,
        const char* _reason
    )
    {
        DTestRunTally* const tally  = static_cast<DTestRunTally*>(_context);
        const std::string    reason = (_reason != nullptr)
                                          ? _reason
                                          : "no reason given";

        // a child keeps it for its parent
        if (tally->records != nullptr)
        {
            DTestRunRecord one{};

            one.kind        = 1;
            one.text        = reason;
            one.line        = 0;
            one.has_message = false;
            one.has_file    = false;
            tally->hold();
            tally->records->push_back(static_cast<DTestRunRecord&&>(one));
            tally->release();
        }

        tally->say(std::string("skipped: ") + reason,
                   true,
                   reason);

        return;
    }

    /**
     * @brief The check sink's note: kept as a line (and as a record in a
     *        child).
     *
     * @warning Allocates.
     *
     * @param[in] _context  the test's DTestRunTally.
     * @param[in] _text     the note, or `nullptr` for an empty one.
     */
    inline
    void
    test_run_note(
        void*       _context,
        const char* _text
    )
    {
        DTestRunTally* const tally = static_cast<DTestRunTally*>(_context);
        const std::string    text  = (_text != nullptr) ? _text : "";

        // a child keeps it for its parent
        if (tally->records != nullptr)
        {
            DTestRunRecord one{};

            one.kind        = 2;
            one.text        = text;
            one.line        = 0;
            one.has_message = false;
            one.has_file    = false;
            tally->hold();
            tally->records->push_back(static_cast<DTestRunRecord&&>(one));
            tally->release();
        }

        tally->say(text,
                   false);

        return;
    }

    /**
     * @brief Judges a test that ran for memory it leaked, once its scope has
     *        ended, failing it for a leak; with no leak checker, marks the
     *        run, whose closing note says so.
     *
     * @param[in,out] _tally    the test's tally.
     * @param[in]     _mark     what d_test_leak_mark gave as it started.
     * @param[in,out] _control  the run's control.
     */
    inline
    void
    test_run_leaks(
        DTestRunTally&   _tally,
        std::size_t      _mark,
        DTestRunControl& _control
    )
    {
        char message[192] = {0};

        // no checker: the run's note says so
        if (d_test_leak_checker() == D_TEST_LEAK_NONE)
        {
            _control.unleaked = true;

            return;
        }

        // a leak fails the test
        if (d_test_leak_found(_mark,
                              message,
                              sizeof(message)))
        {
            test_run_fail(_tally,
                          "the test leaked no memory",
                          message,
                          nullptr,
                          0);
        }

        return;
    }

    // DTestRunSinkGuard
    //   class: installs a check sink for its scope, and gives back the one it
    // found when the scope ends, the test having returned or thrown.
    class DTestRunSinkGuard
    {
    public:
        /**
         * @brief Installs `_sink`, keeping the sink it replaces.
         *
         * @param[in] _sink  the sink, which must outlive the guard.
         */
        explicit
        DTestRunSinkGuard(
            const dj_test_check_sink* _sink
        )
            : m_previous(d_test_suite_set_check_sink(_sink))
        {}

        /**
         * @brief Gives back the sink it replaced.
         */
        ~DTestRunSinkGuard()
        {
            d_test_suite_set_check_sink(m_previous);
        }

        DTestRunSinkGuard(
            const DTestRunSinkGuard& _other
        ) = delete;
        DTestRunSinkGuard& operator=(
            const DTestRunSinkGuard& _other
        ) = delete;

    private:
        const dj_test_check_sink* m_previous;  // the sink it replaced
    };

    /**
     * @brief The check sink's snapshot (c/test_snapshot.h): the test's node,
     *        and the number of the unnamed snapshot about to be checked.
     *
     * @param[in]  _context  the test's DTestRunTally.
     * @param[out] _number   receives the number, from 1, counted; `nullptr`
     *                       for a named snapshot, not counted.
     * @return the node, or `nullptr` for a run with none.
     */
    inline
    const dj_test_suite_event_node*
    test_run_snapshot(
        void*        _context,
        std::size_t* _number
    )
    {
        DTestRunTally* const tally = static_cast<DTestRunTally*>(_context);

        // an unnamed snapshot: its number in the test
        if (_number != nullptr)
        {
            tally->hold();
            *_number = ++tally->snapshots;
            tally->release();
        }

        return tally->view;
    }

    /**
     * @brief Gives the check sink over `_tally`.
     *
     * @param[in] _tally  the tally, which must outlive the sink's use.
     * @return the sink.
     */
    inline
    dj_test_check_sink
    test_run_sink(
        DTestRunTally& _tally
    )
    {
        const dj_test_check_sink sink = { &test_run_check,
                                          &test_run_skip,
                                          &test_run_note,
                                          &_tally,
                                          &test_run_check_values,
                                          &test_run_plan,
                                          &test_run_mark,
                                          &test_run_snapshot };

        return sink;
    }

    /**
     * @brief Runs `_hook`, when there is one, under `_tally`'s sink, so its
     *        checks count where it runs: around a test, toward the test.
     *
     * @param[in]     _hook   the hook, or an empty one.
     * @param[in,out] _tally  the tally its checks count toward.
     * @return `true` when it held, or there was none; with D_CFG_TEST_HOOKS 0
     *         hooks are never called, and it is `true`.
     */
    inline
    bool
    test_hook_held(
        const DTestHook& _hook,
        DTestRunTally&   _tally
    )
    {
#if D_INTERNAL_TEST_SUITE_HOOKS
        // no hook holds
        if (!_hook)
        {
            return true;
        }

        const dj_test_check_sink sink = test_run_sink(_tally);
        DTestRunSinkGuard        guard(&sink);

        return _hook();
#else
        (void)_hook;
        (void)_tally;

        return true;
#endif  // D_INTERNAL_TEST_SUITE_HOOKS
    }

    /**
     * @brief Runs a setup or a teardown: its checks are dropped, and its
     *        return decides.
     *
     * @param[in] _hook  the hook, or an empty one.
     * @return `true` when it held, or there was none.
     */
    inline
    bool
    test_hook_held(
        const DTestHook& _hook
    )
    {
        DTestRunTally dropped{};

        return test_hook_held(_hook,
                              dropped);
    }

    /**
     * @brief Gives a failed hook's line, as the C face writes it: "setup of
     *        block basics failed".
     *
     * @warning Allocates.
     *
     * @param[in] _what  the hook: "setup", "teardown" and the like.
     * @param[in] _kind  "block" or "module".
     * @param[in] _name  its block's or module's name, or `nullptr`.
     * @return the line.
     */
    inline
    std::string
    test_hook_text(
        const char* _what,
        const char* _kind,
        const char* _name
    )
    {
        return std::string(_what) + " of " + _kind + " " +
               ((_name != nullptr) ? _name : "") + " failed";
    }

    /**
     * @brief Closes a cursor however its scope is left, an exception too, so
     *        the case found is entered again.
     */
    struct DTestEachCloser
    {
        dj_test_each_cursor* cursor;

        ~DTestEachCloser()
        {
            d_test_each_close(cursor);
        }
    };

    /**
     * @brief Calls a test's function for its cases, as the C face's spec
     *        runner does (c/test_each.h): once, for a test with no table;
     *        for its one case, a test a case; for every case in turn, each
     *        case's checks labelled with it.
     *
     * @warning Allocates.
     *
     * @param[in]     _test   the test.
     * @param[in,out] _tally  its tally.
     * @return what the function returned; for every case in turn, `true`, a
     *         case that returned false having failed with a check of its own.
     *
     * A table with no case skips the test.
     */
    inline
    bool
    test_call(
        const DTestSpec& _test,
        DTestRunTally&   _tally
    )
    {
        const std::size_t   every  = static_cast<std::size_t>(-1);
        dj_test_each_cursor cursor = d_test_each_cursor(
                                         _test.each,
                                         (_test.each_index == every));
        DTestEachCloser     closer = { &cursor };

        // a test run once, or one case of its table's
        if ( (_test.each == nullptr) ||
             (_test.each_index != every) )
        {
            return ( (_test.each == nullptr) ||
                     (d_test_each_seek(&cursor,
                                       _test.each_index)) ) ? _test.fn()
                                                            : false;
        }

        // a table with no case
        if (cursor.count == 0u)
        {
            test_run_skip(&_tally,
                          "no cases");

            return true;
        }

        // every case in turn, each labelled
        while (d_test_each_next(&cursor))
        {
            const std::size_t failed =
                _tally.failed.load(std::memory_order_relaxed);
            const bool        held   = _test.fn();

            d_test_each_resume(&cursor);

            // a case that returned false, with no failed check to say so
            if ( (!held) &&
                 (_tally.failed.load(std::memory_order_relaxed) == failed) )
            {
                test_run_fail(_tally,
                              "the case returned false",
                              nullptr,
                              nullptr,
                              0);
            }
        }

        (void)closer;

        return true;
    }

    /**
     * @brief Settles a test's marks once it has ended, as a C suite does: not
     *        applying here is unsupported; expected to fail and failing, an
     *        expected failure, told as skipped; expected to fail and
     *        passing, an unexpected pass, which fails it as the run says.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally  the test's tally, finished (test_run_finish)
     *                        and held to its limit, as a C suite holds it
     *                        before it settles the marks.
     */
    inline
    void
    test_run_settle(
        DTestRunTally& _tally
    )
    {
        const bool failed =
            ( (_tally.failed.load(std::memory_order_relaxed) != 0) ||
              (_tally.checks.load(std::memory_order_relaxed) == 0) );

        // unresolved: skipped or failed already
        if (_tally.unresolved)
        {
            _tally.outcome = D_TEST_OUTCOME_UNRESOLVED;

            return;
        }

        // not applying here
        if (_tally.unsupported)
        {
            _tally.outcome = D_TEST_OUTCOME_UNSUPPORTED;

            return;
        }

        // no mark, or a skip, which the mark does not turn
        if ( (!_tally.xfail) ||
             (_tally.skipped) )
        {
            return;
        }

        // a failure, as expected
        if (failed)
        {
            _tally.outcome = D_TEST_OUTCOME_XFAIL;
            _tally.say("skipped: expected failure: " + _tally.xfail_reason,
                       true,
                       "expected failure: " + _tally.xfail_reason);

            return;
        }

        // a pass, which was not expected
        _tally.outcome = D_TEST_OUTCOME_XPASS;

        if ( (_tally.control == nullptr) ||
             (_tally.control->xpass_fails) )
        {
            test_run_fail(_tally,
                          "the test passed, but was expected to fail",
                          _tally.xfail_reason.c_str(),
                          nullptr,
                          0);
        }
        else
        {
            _tally.say("an unexpected pass: " + _tally.xfail_reason,
                       false);
        }

        return;
    }

    /**
     * @brief Settles a test's checks once it has ended, as a C suite does.
     *
     * @warning Allocates, when it fails the test.
     *
     * @param[in,out] _tally     the test's tally.
     * @param[in]     _returned  what the test returned.
     *
     * Returning false fails the test unless a check already did; a test that
     * planned its checks (test_kit.h) and made another number fails for it;
     * a test that made no check, and was not skipped, is one check of its
     * return; a skip is neither passed nor failed.
     */
    inline
    void
    test_run_finish(
        DTestRunTally& _tally,
        bool           _returned
    )
    {
        const std::size_t made = _tally.checks.load(std::memory_order_relaxed);

        // false with no failed check: the return is the failure
        if ( (!_returned) &&
             (_tally.failed.load(std::memory_order_relaxed) == 0) )
        {
            test_run_fail(_tally,
                          "the test returned false",
                          nullptr,
                          nullptr,
                          0);
        }

        // a plan broken
        if ( (_tally.planned)   &&
             (!_tally.skipped)  &&
             (made != _tally.plan) )
        {
            const std::string text = "the test planned " +
                                     std::to_string(_tally.plan) +
                                     " checks";
            const std::string made_text = "it made " + std::to_string(made);

            test_run_fail(_tally,
                          text.c_str(),
                          made_text.c_str(),
                          nullptr,
                          0);
        }
        // true with no check at all: the return is the one check
        else if ( (_returned)                                           &&
                  (_tally.checks.load(std::memory_order_relaxed) == 0)  &&
                  (!_tally.skipped) )
        {
            _tally.checks.store(1,
                                std::memory_order_relaxed);
        }

        return;
    }

    /**
     * @brief Gives the status a test's skip, failed checks and outcome make,
     *        in the order of the C face's verdict: a skip first, told by its
     *        outcome; then a failed check; then a pass, told by its outcome.
     *
     * @param[in] _skipped        whether the test was skipped.
     * @param[in] _checks_failed  how many of its checks failed.
     * @param[in] _outcome        its outcome, a D_TEST_OUTCOME_*.
     * @return xfail, quarantined or unresolved for a skip with that outcome,
     *         else skipped; failed for a failed check, whatever the outcome
     *         (an unexpected pass or a flaky test the run does not let
     *         through has failed one); xpass or flaky for a pass with that
     *         outcome, else passed. Not applying here is told as skipped.
     */
    D_NODISCARD
    inline
    DTestStatus
    test_run_status(
        bool        _skipped,
        std::size_t _checks_failed,
        int         _outcome
    ) D_NOEXCEPT
    {
        // a skip, as its outcome tells it
        if (_skipped)
        {
            switch (_outcome)
            {
                case D_TEST_OUTCOME_XFAIL:
                {
                    return DTestStatus::xfail;
                }

                case D_TEST_OUTCOME_QUARANTINED:
                {
                    return DTestStatus::quarantined;
                }

                case D_TEST_OUTCOME_UNRESOLVED:
                {
                    return DTestStatus::unresolved;
                }

                default:
                {
                    return DTestStatus::skipped;
                }
            }
        }

        // a failed check fails the test, whatever its outcome
        if (_checks_failed != 0)
        {
            return DTestStatus::failed;
        }

        // a pass, as its outcome tells it
        switch (_outcome)
        {
            case D_TEST_OUTCOME_XPASS:
            {
                return DTestStatus::xpass;
            }

            case D_TEST_OUTCOME_FLAKY:
            {
                return DTestStatus::flaky;
            }

            default:
            {
                return DTestStatus::passed;
            }
        }
    }

    /**
     * @brief Moves a tally's counts, lines and skip into `_run`, and gives it
     *        the status they make (test_run_status).
     *
     * @param[in,out] _run    the run.
     * @param[in,out] _tally  the tally; its lines are moved out.
     */
    inline
    void
    test_run_take(
        DTestRun&      _run,
        DTestRunTally& _tally
    )
    {
        _run.checks        = _tally.checks.load(std::memory_order_relaxed);
        _run.checks_failed = _tally.failed.load(std::memory_order_relaxed);
        _run.said          = static_cast<std::vector<std::string>&&>(
                                 _tally.said);
        _tally.said.clear();

        // a skip keeps its reason
        if (_tally.skipped)
        {
            _run.skip_reason = _tally.reason;
        }

        _run.status   = test_run_status(_tally.skipped,
                                        _run.checks_failed,
                                        _tally.outcome);
        _run.outcome  = _tally.outcome;
        _run.attempts = _tally.attempts;

        return;
    }

#if ( D_TEST_SUITE_HAS_ISOLATE || D_INTERNAL_TEST_JOBS_ANY )
    // a child's message, a worker process's and a worker thread's: built and
    // read the same way, on every system

    /**
     * @brief Appends `_value` to a child's message, as eight bytes, the least
     *        significant first.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out    the message.
     * @param[in]     _value  the number.
     */
    inline
    void
    test_child_put(
        std::string& _out,
        uint64_t     _value
    )
    {
        int i = 0;

        // a byte at a time, the least significant first
        for (i = 0; i < 8; ++i)
        {
            _out += static_cast<char>((_value >> (8 * i)) & 0xffu);
        }

        return;
    }

    /**
     * @brief Appends `_text` to a child's message, as its length and then
     *        its bytes.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out   the message.
     * @param[in]     _text  the text.
     */
    inline
    void
    test_child_put_text(
        std::string&       _out,
        const std::string& _text
    )
    {
        test_child_put(_out,
                       static_cast<uint64_t>(_text.size()));
        _out += _text;

        return;
    }

    /**
     * @brief Reads a number test_child_put wrote, at `_at`.
     *
     * @param[in]     _in     the message.
     * @param[in,out] _at     where to read; moved past the number.
     * @param[out]    _value  the number.
     * @return `false` when the message ends too soon.
     */
    inline
    bool
    test_child_get(
        const std::string& _in,
        std::size_t&       _at,
        uint64_t&          _value
    )
    {
        int i = 0;

        // too few bytes left
        if (_in.size() - _at < 8)
        {
            return false;
        }

        _value = 0;

        // a byte at a time, the least significant first
        for (i = 0; i < 8; ++i)
        {
            _value |= static_cast<uint64_t>(
                          static_cast<unsigned char>(_in[_at + i]))
                      << (8 * i);
        }

        _at += 8;

        return true;
    }

    /**
     * @brief Reads a text test_child_put_text wrote, at `_at`.
     *
     * @warning Allocates.
     *
     * @param[in]     _in    the message.
     * @param[in,out] _at    where to read; moved past the text.
     * @param[out]    _text  the text.
     * @return `false` when the message ends too soon.
     */
    inline
    bool
    test_child_get_text(
        const std::string& _in,
        std::size_t&       _at,
        std::string&       _text
    )
    {
        uint64_t length = 0;

        // its length, and that many bytes
        if ( (!test_child_get(_in,
                              _at,
                              length)) ||
             (_in.size() - _at < length) )
        {
            return false;
        }

        _text.assign(_in,
                     _at,
                     static_cast<std::size_t>(length));
        _at += static_cast<std::size_t>(length);

        return true;
    }
#endif  // D_TEST_SUITE_HAS_ISOLATE || D_INTERNAL_TEST_JOBS_ANY

#if D_TEST_SUITE_HAS_ISOLATE
    // isolation: the child's side and its message, on every system

    // D_INTERNAL_TEST_CHILD_MAGIC
    //   macro: the first eight bytes of a child's message: "DTSTCPP1".
    #define D_INTERNAL_TEST_CHILD_MAGIC  0x3150504354535444ull

    /**
     * @brief The child's side: runs the test under a tally that keeps
     *        records, sends what it said and how it ended, and leaves.
     *
     * @warning Allocates.
     *
     * @param[in] _test     the test.
     * @param[in] _tell     the pipe's end to write to: a descriptor, or a
     *                      HANDLE on Windows.
     * @param[in] _control  the run's control.
     * @param[in] _view     the test's node, the parent's, which a snapshot
     *                      is named from.
     *
     * It never returns: it leaves by _exit, without the parent's destructors.
     */
    [[noreturn]] inline
    void
    test_child_run(
        const DTestSpec&          _test,
        intptr_t                  _tell,
        const DTestRunControl&    _control,
        dj_test_suite_event_node* _view
    )
    {
        DTestRunTally               tally{};
        std::vector<DTestRunRecord> records{};
        std::string                 out{};
        bool                        returned = false;
        const std::size_t           updated  = d_test_suite_updated_count();
        const bool                  paused   = d_test_suite_paused(nullptr);
        const std::size_t           changes  = d_test_scope_changes();
        dj_test_fixture* const      top      = d_test_fixtures_top();

        tally.records = &records;
        tally.view    = _view;

        {
            const dj_test_check_sink sink = test_run_sink(tally);
            DTestRunSinkGuard        guard(&sink);

            returned = test_call(_test,
                                 tally);
        }

        // the fixtures it set up, as nothing outlives it; its own changes
        // undone, its cleanups run, and what it leaked judged here, where it
        // was leaked; its directory is left for the parent, which notes a
        // run with no checker
        d_test_fixtures_unwind(top);
        d_test_scope_unwind(changes);

        if ( (_control.leaking) &&
             (d_test_leak_checker() != D_TEST_LEAK_NONE) )
        {
            DTestRunControl unused{};

            test_run_leaks(tally,
                           _control.leak_mark,
                           unused);
        }

        test_child_put(out,
                       D_INTERNAL_TEST_CHILD_MAGIC);
        test_child_put(out,
                       returned ? 1u : 0u);
        test_child_put(out,
                       tally.checks.load(std::memory_order_relaxed));
        test_child_put(out,
                       d_test_suite_updated_count() - updated);
        test_child_put(out,
                       d_test_suite_take_stop() ? 1u : 0u);
        test_child_put(out,
                       (d_test_suite_paused(nullptr) != paused)
                           ? (d_test_suite_paused(nullptr) ? 2u : 1u)
                           : 0u);
        test_child_put(out,
                       static_cast<uint64_t>(records.size()));

        std::size_t i = 0;

        // each record: its kind, its texts and their flags, its line
        for (i = 0; i < records.size(); ++i)
        {
            test_child_put(out,
                           static_cast<uint64_t>(records[i].kind));
            test_child_put_text(out,
                                records[i].text);
            test_child_put(out,
                           records[i].has_message ? 1u : 0u);
            test_child_put_text(out,
                                records[i].message);
            test_child_put(out,
                           records[i].has_file ? 1u : 0u);
            test_child_put_text(out,
                                records[i].file);
            test_child_put(out,
                           static_cast<uint64_t>(
                               static_cast<int64_t>(records[i].line)));
            test_child_put(out,
                           records[i].has_values ? 1u : 0u);

            // its values: the operator, the kind, the four texts
            if (records[i].has_values)
            {
                test_child_put(out,
                               static_cast<uint64_t>(records[i].op));
                test_child_put(out,
                               static_cast<uint64_t>(records[i].value_kind));
                test_child_put(out,
                               records[i].has_right ? 1u : 0u);
                test_child_put_text(out,
                                    records[i].left_text);
                test_child_put_text(out,
                                    records[i].right_text);
                test_child_put_text(out,
                                    records[i].left);
                test_child_put_text(out,
                                    records[i].right);
            }
        }

        std::fflush(nullptr);

        // the message, whole, then out without the parent's destructors
        (void)d_test_child_send(_tell,
                                out.data(),
                                out.size());
        ::_exit(0);
    }

    // DTestChildHead
    //   struct: the head of a child's message, after its magic: what the test
    // returned, its checks, the texts it rewrote, whether it stopped or
    // paused the run, and how many records follow.
    struct DTestChildHead
    {
        uint64_t ret;      // what the test returned: 1 true, 0 false
        uint64_t checks;   // the checks it made
        uint64_t updated;  // the expected texts it rewrote
        uint64_t stop;     // 1 when it stopped the run
        uint64_t pause;    // 2 when it paused the run, 1 when it resumed it
        uint64_t count;    // the records that follow
    };

    /**
     * @brief Reads a child's message's head: its magic, then six numbers.
     *
     * @param[in]     _in    the message.
     * @param[in,out] _at    where to read; moved past the head.
     * @param[out]    _head  the head.
     * @return `false` when the message ends too soon or its magic is wrong.
     */
    inline
    bool
    test_child_get_head(
        const std::string& _in,
        std::size_t&       _at,
        DTestChildHead&    _head
    )
    {
        uint64_t magic = 0;

        return ( (test_child_get(_in,
                                 _at,
                                 magic))                 &&
                 (magic == D_INTERNAL_TEST_CHILD_MAGIC)  &&
                 (test_child_get(_in,
                                 _at,
                                 _head.ret))             &&
                 (test_child_get(_in,
                                 _at,
                                 _head.checks))          &&
                 (test_child_get(_in,
                                 _at,
                                 _head.updated))         &&
                 (test_child_get(_in,
                                 _at,
                                 _head.stop))            &&
                 (test_child_get(_in,
                                 _at,
                                 _head.pause))           &&
                 (test_child_get(_in,
                                 _at,
                                 _head.count)) );
    }

    /**
     * @brief Reads a child's message's records, whole, before any is told.
     *
     * @warning Allocates.
     *
     * @param[in]     _in       the message.
     * @param[in,out] _at       where to read; moved past the records.
     * @param[in]     _count    how many there are.
     * @param[out]    _records  the records, appended in order.
     * @return `false` when the message ends too soon.
     */
    inline
    bool
    test_child_get_records(
        const std::string&           _in,
        std::size_t&                 _at,
        uint64_t                     _count,
        std::vector<DTestRunRecord>& _records
    )
    {
        uint64_t i = 0;

        // each record: its kind, its texts and their flags, its line
        for (i = 0; i < _count; ++i)
        {
            DTestRunRecord one{};
            uint64_t       kind = 0;
            uint64_t       has  = 0;
            uint64_t       line = 0;

            // its kind, its text, and whether it has a message
            if ( (!test_child_get(_in,
                                  _at,
                                  kind))           ||
                 (!test_child_get_text(_in,
                                       _at,
                                       one.text))  ||
                 (!test_child_get(_in,
                                  _at,
                                  has)) )
            {
                return false;
            }

            one.has_message = (has != 0);

            // its message, and whether it has a file
            if ( (!test_child_get_text(_in,
                                       _at,
                                       one.message)) ||
                 (!test_child_get(_in,
                                  _at,
                                  has)) )
            {
                return false;
            }

            one.has_file = (has != 0);

            // its file and its line
            if ( (!test_child_get_text(_in,
                                       _at,
                                       one.file)) ||
                 (!test_child_get(_in,
                                  _at,
                                  line)) )
            {
                return false;
            }

            // whether it kept its values, and they
            if (!test_child_get(_in,
                                _at,
                                has))
            {
                return false;
            }

            one.has_values = (has != 0);

            if (one.has_values)
            {
                uint64_t op         = 0;
                uint64_t value_kind = 0;
                uint64_t has_right  = 0;

                if ( (!test_child_get(_in,
                                      _at,
                                      op))                   ||
                     (!test_child_get(_in,
                                      _at,
                                      value_kind))           ||
                     (!test_child_get(_in,
                                      _at,
                                      has_right))            ||
                     (!test_child_get_text(_in,
                                           _at,
                                           one.left_text))   ||
                     (!test_child_get_text(_in,
                                           _at,
                                           one.right_text))  ||
                     (!test_child_get_text(_in,
                                           _at,
                                           one.left))        ||
                     (!test_child_get_text(_in,
                                           _at,
                                           one.right)) )
                {
                    return false;
                }

                one.op         = static_cast<int>(op);
                one.value_kind = static_cast<int>(value_kind);
                one.has_right  = (has_right != 0);
            }

            one.kind = static_cast<int>(kind);
            one.line = static_cast<int>(static_cast<int64_t>(line));
            _records.push_back(static_cast<DTestRunRecord&&>(one));
        }

        return true;
    }

    /**
     * @brief The parent's side of a whole message: each record told again
     *        through the tally, as if the test had run here, so the lines and
     *        the listeners are the same; the passing checks added; and what
     *        the child asked of the run done.
     *
     * @warning Allocates.
     *
     * @param[in]     _in        the message.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned.
     * @return `false` when the message is not whole.
     */
    inline
    bool
    test_child_apply(
        const std::string& _in,
        DTestRunTally&     _tally,
        DTestRun&          _run,
        DTestRunControl&   _control,
        bool&              _returned
    )
    {
        std::size_t                 at      = 0;
        DTestChildHead              head    = {};
        std::vector<DTestRunRecord> records{};
        std::size_t                 failed  = 0;
        std::size_t                 i       = 0;

        // the head, then the records, each whole
        if ( (!test_child_get_head(_in,
                                   at,
                                   head)) ||
             (!test_child_get_records(_in,
                                      at,
                                      head.count,
                                      records)) )
        {
            return false;
        }

        // each record, told again in order
        for (i = 0; i < records.size(); ++i)
        {
            const DTestRunRecord& one = records[i];

            // a failed check, a skip or a note
            if (one.kind == 0)
            {
                const dj_test_check_values values =
                {
                    one.op,
                    one.value_kind,
                    one.left_text.c_str(),
                    (one.has_right) ? one.right_text.c_str() : nullptr,
                    one.left.c_str(),
                    (one.has_right) ? one.right.c_str() : nullptr
                };

                ++failed;
                test_run_fail(_tally,
                              one.text.c_str(),
                              (one.has_message) ? one.message.c_str()
                                                : nullptr,
                              (one.has_file) ? one.file.c_str() : nullptr,
                              one.line,
                              (one.has_values) ? &values : nullptr);
            }
            else if (one.kind == 1)
            {
                test_run_skip(&_tally,
                              one.text.c_str());
            }
            else if (one.kind == 3)
            {
                test_run_plan(&_tally,
                              static_cast<std::size_t>(one.line));
            }
            else if (one.kind == 4)
            {
                test_run_mark(&_tally,
                              one.line,
                              one.text.c_str());
            }
            else
            {
                test_run_note(&_tally,
                              one.text.c_str());
            }
        }

        // the checks that held
        if (head.checks > failed)
        {
            _tally.checks.fetch_add(
                static_cast<std::size_t>(head.checks - failed),
                std::memory_order_relaxed);
        }

        _run.checks_updated = static_cast<std::size_t>(head.updated);
        _returned           = (head.ret != 0);

        // the child stopped the run
        if (head.stop != 0)
        {
            _control.stopped = true;
        }

        // the child paused the run, or resumed it
        if (head.pause == 2)
        {
            d_test_suite_pause(nullptr);
        }
        else if (head.pause == 1)
        {
            d_test_suite_resume(nullptr);
        }

        return true;
    }

    /**
     * @brief Fails a test for how its child ended, a crash, its limit or a
     *        lost message, and notes it so for a child run again after it
     *        (c/test_child.h).
     *
     * @warning Allocates.
     *
     * @param[in]     _text      the failure.
     * @param[in,out] _tally     the test's tally.
     * @param[out]    _returned  `true`, the failure counted.
     */
    inline
    void
    test_child_lost(
        const char*    _text,
        DTestRunTally& _tally,
        bool&          _returned
    )
    {
        test_run_fail(_tally,
                      _text,
                      nullptr,
                      nullptr,
                      0);
        d_test_child_isolate_note(false,
                                  true,
                                  _text,
                                  nullptr,
                                  0u);
        _returned = true;

        return;
    }

    /**
     * @brief Takes a child's message, which ended in time and did not crash:
     *        applied, or the test failed for its loss; noted either way.
     *
     * @warning Allocates.
     *
     * @param[in]     _in        its message.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned.
     */
    inline
    void
    test_child_taken(
        const std::string& _in,
        DTestRunTally&     _tally,
        DTestRun&          _run,
        DTestRunControl&   _control,
        bool&              _returned
    )
    {
        // a message lost on the way fails the test
        if (!test_child_apply(_in,
                              _tally,
                              _run,
                              _control,
                              _returned))
        {
            test_child_lost("the test's child process ended without its "
                            "results",
                            _tally,
                            _returned);

            return;
        }

        d_test_child_isolate_note(false,
                                  _returned,
                                  nullptr,
                                  _in.data(),
                                  _in.size());

        return;
    }

    /**
     * @brief An isolated test run here, where no child can be had: noted
     *        first, so a child run again from inside it runs it here too.
     *
     * @return `false`, for the caller to run it here.
     */
    inline
    bool
    test_isolate_here()
    {
        d_test_child_isolate_note(true,
                                  true,
                                  nullptr,
                                  nullptr,
                                  0u);

        return false;
    }

    /**
     * @brief Passes an isolated test by, in the program run again for an
     *        event after it, as the parent had it: here, where the parent's
     *        child ran it; else its failure or its child's message; noted
     *        again for a child this process starts in turn.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned.
     * @return `false` when the caller runs it here.
     */
    inline
    bool
    test_isolate_skipped(
        DTestRunTally&   _tally,
        DTestRun&        _run,
        DTestRunControl& _control,
        bool&            _returned
    )
    {
        bool        here     = true;
        bool        returned = true;
        const char* failure  = nullptr;
        const void* message  = nullptr;
        std::size_t length   = 0u;

        (void)d_test_child_isolate_given(&here,
                                         &returned,
                                         &failure,
                                         &message,
                                         &length);

        // run here, as the parent's child ran it
        if (here)
        {
            return test_isolate_here();
        }

        // its failure, as the parent counted it
        if (failure != nullptr)
        {
            test_child_lost(failure,
                            _tally,
                            _returned);

            return true;
        }

        // its message, as the parent applied it
        test_child_taken(std::string(static_cast<const char*>(message),
                                     length),
                         _tally,
                         _run,
                         _control,
                         _returned);

        return true;
    }

#if !defined(_WIN32)
    // POSIX's waits, and its fork

    /**
     * @brief Reads a child's message from its pipe until the child closes
     *        its end or its time is up.
     *
     * @warning Allocates.
     *
     * @param[in]  _fd        the pipe's end to read from.
     * @param[in]  _limit_ms  the test's limit in milliseconds; 0 for none.
     * @param[in]  _started   when the child started, by d_clock_ns.
     * @param[out] _in        the message, appended to.
     * @return `true` when its time was up.
     */
    inline
    bool
    test_child_read(
        int           _fd,
        unsigned long _limit_ms,
        uint64_t      _started,
        std::string&  _in
    )
    {
        // until the child closes its end or its time is up
        for (;;)
        {
            char          buffer[4096];  // filled before it is read: by read
            struct pollfd wait_for = {};
            int           wait_ms = -1;

            wait_for.fd      = _fd;
            wait_for.events  = POLLIN;
            wait_for.revents = 0;

            // a limit bounds the wait
            if (_limit_ms != 0)
            {
                const uint64_t spent = (test_ns() - _started) / 1000000u;

                // its time is up
                if (spent >= static_cast<uint64_t>(_limit_ms))
                {
                    return true;
                }

                wait_ms = static_cast<int>(
                              static_cast<uint64_t>(_limit_ms) - spent);
            }

            const int ready = ::poll(&wait_for,
                                     1,
                                     wait_ms);

            // a signal interrupted the wait: again
            if ( (ready < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            // the wait ran out
            if (ready == 0)
            {
                return true;
            }

            const ssize_t got = ::read(_fd,
                                       buffer,
                                       sizeof(buffer));

            // a signal interrupted the read: again
            if ( (got < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            // the child closed its end, or the read failed
            if (got <= 0)
            {
                return false;
            }

            _in.append(buffer,
                       static_cast<std::size_t>(got));
        }
    }

    /**
     * @brief Ends a child: killed and failed at its limit when its time was
     *        up; failed when it crashed; otherwise its message applied, and
     *        failed when the message was lost.
     *
     * @warning Allocates.
     *
     * @param[in]     _child     the child's process.
     * @param[in]     _timeout   whether its time was up.
     * @param[in]     _limit_ms  its limit in milliseconds.
     * @param[in]     _in        its message.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned; `true` when it was
     *                           killed, crashed or lost its message, its
     *                           failure counted.
     */
    inline
    void
    test_child_reap(
        pid_t              _child,
        bool               _timeout,
        unsigned long      _limit_ms,
        const std::string& _in,
        DTestRunTally&     _tally,
        DTestRun&          _run,
        DTestRunControl&   _control,
        bool&              _returned
    )
    {
        int status = 0;

        // past its limit: killed, and failed as timed out
        if (_timeout)
        {
            char text[96] = {0};

            (void)::kill(_child,
                         SIGKILL);
            (void)::waitpid(_child,
                            &status,
                            0);
            (void)std::snprintf(text,
                                sizeof(text),
                                "timed out: killed at its %lu ms limit",
                                _limit_ms);
            test_child_lost(text,
                            _tally,
                            _returned);

            return;
        }

        // the child's end, waited for through signals
        while ( (::waitpid(_child,
                           &status,
                           0) < 0) &&
                (errno == EINTR) )
        {
            // a signal interrupted the wait: again
        }

        // a crash fails the test; the run goes on
        if (WIFSIGNALED(status))
        {
            char text[48] = {0};

            (void)std::snprintf(text,
                                sizeof(text),
                                "crashed: signal %d",
                                WTERMSIG(status));
            test_child_lost(text,
                            _tally,
                            _returned);

            return;
        }

        test_child_taken(_in,
                         _tally,
                         _run,
                         _control,
                         _returned);

        return;
    }

    /**
     * @brief Runs a test in a forked child process held to `_limit_ms`: its
     *        checks come back through the tally; past its limit it is killed
     *        and fails, timed out; a crash fails it; the run goes on.
     *
     * @warning Allocates.
     *
     * @param[in]     _test      the test.
     * @param[in]     _limit_ms  its limit in milliseconds; 0 for none.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned; `true` when it was
     *                           killed or crashed, its failure counted.
     * @return `false` when there was no child to run it in, for the caller
     *         to run it here.
     */
    inline
    bool
    test_isolated_fork(
        const DTestSpec& _test,
        unsigned long    _limit_ms,
        DTestRunTally&   _tally,
        DTestRun&        _run,
        DTestRunControl& _control,
        bool&            _returned
    )
    {
        int            fds[2]  = { -1, -1 };
        std::string    in{};
        const uint64_t started = internal::test_ns();

        // the run's directory first, so a directory the child makes is one
        // this process finds and removes (test_scope.h)
        (void)d_test_scope_before_fork();
        std::fflush(nullptr);

        // no pipe, no child
        if (::pipe(fds) != 0)
        {
            return test_isolate_here();
        }

        const pid_t child = ::fork();

        // no child: the caller runs it here
        if (child < 0)
        {
            ::close(fds[0]);
            ::close(fds[1]);

            return test_isolate_here();
        }

        // the child runs the test, and never comes back
        if (child == 0)
        {
            ::close(fds[0]);
            d_test_child_isolate_note(true,
                                      true,
                                      nullptr,
                                      nullptr,
                                      0u);
            test_child_run(_test,
                           static_cast<intptr_t>(fds[1]),
                           _control,
                           _tally.view);
        }

        ::close(fds[1]);

        const bool timeout = test_child_read(fds[0],
                                             _limit_ms,
                                             started,
                                             in);

        ::close(fds[0]);
        test_child_reap(child,
                        timeout,
                        _limit_ms,
                        in,
                        _tally,
                        _run,
                        _control,
                        _returned);

        return true;
    }

#endif  // !defined(_WIN32)

#if defined(_WIN32)
    /**
     * @brief Ends a child on Windows: killed and failed at its limit when its
     *        time was up; failed by its structured exception's name when it
     *        crashed; otherwise its message taken.
     *
     * @warning Allocates.
     *
     * @param[in]     _process   the child.
     * @param[in]     _job       its job.
     * @param[in]     _timeout   whether its time was up.
     * @param[in]     _limit_ms  its limit in milliseconds.
     * @param[in]     _in        its message.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned.
     */
    inline
    void
    test_child_reap_code(
        intptr_t           _process,
        intptr_t           _job,
        bool               _timeout,
        unsigned long      _limit_ms,
        const std::string& _in,
        DTestRunTally&     _tally,
        DTestRun&          _run,
        DTestRunControl&   _control,
        bool&              _returned
    )
    {
        char text[128] = {0};

        // past its limit: ended with its children, and failed as timed out
        if (_timeout)
        {
            d_test_child_kill(_process,
                              _job);
            (void)d_test_child_wait(_process,
                                    _job);
            (void)std::snprintf(text,
                                sizeof(text),
                                "timed out: killed at its %lu ms limit",
                                _limit_ms);
            test_child_lost(text,
                            _tally,
                            _returned);

            return;
        }

        const unsigned long code = d_test_child_wait(_process,
                                                     _job);
        const char* const   name = d_test_exception_name(code);

        // an abort its child told: SIGABRT, as POSIX has it
        if ( (code == 3ul) &&
             (_in == std::string(D_INTERNAL_TEST_CHILD_ABORTED)) )
        {
            (void)std::snprintf(text,
                                sizeof(text),
                                "crashed: signal %d (abort)",
                                SIGABRT);
            test_child_lost(text,
                            _tally,
                            _returned);

            return;
        }

        // a crash fails the test; the run goes on
        if ( (name != nullptr) ||
             (code >= 0xC0000000ul) )
        {
            (void)std::snprintf(text,
                                sizeof(text),
                                "crashed: %s (exception 0x%08lX)",
                                (name != nullptr) ? name : "an exception",
                                code);
            test_child_lost(text,
                            _tally,
                            _returned);

            return;
        }

        test_child_taken(_in,
                         _tally,
                         _run,
                         _control,
                         _returned);

        return;
    }
#endif  // _WIN32

    /**
     * @brief Runs a test in the program run again for it (c/test_child.h),
     *        held to `_limit_ms`, as a fork's child would run it: Windows'
     *        only way, and POSIX's by --child=exec.
     *
     * @warning Allocates.
     *
     * @param[in]     _limit_ms  its limit in milliseconds; 0 for none.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned.
     * @return `false` when it could not be started, for the caller to run
     *         it here.
     */
    inline
    bool
    test_isolated_exec(
        unsigned long    _limit_ms,
        DTestRunTally&   _tally,
        DTestRun&        _run,
        DTestRunControl& _control,
        bool&            _returned
    )
    {
        std::string    in{};
        const uint64_t started = internal::test_ns();
        intptr_t       process = -1;
        intptr_t       job     = -1;
        intptr_t       said    = -1;

        // the run's directory first, as for a fork (test_scope.h)
        (void)d_test_scope_before_fork();
        std::fflush(nullptr);

        // not started: here
        if (!d_test_child_isolate_start(&process,
                                        &job,
                                        &said))
        {
            return test_isolate_here();
        }

#if defined(_WIN32)
        char*       bytes   = nullptr;
        std::size_t length  = 0u;
        const bool  timeout = d_test_child_collect(said,
                                                   _limit_ms,
                                                   started,
                                                   &bytes,
                                                   &length);

        // its message, whatever it sent
        if (bytes != nullptr)
        {
            in.assign(bytes,
                      length);
            std::free(bytes);
        }

        test_child_reap_code(process,
                             job,
                             timeout,
                             _limit_ms,
                             in,
                             _tally,
                             _run,
                             _control,
                             _returned);
#else
        const bool timeout = test_child_read(static_cast<int>(said),
                                             _limit_ms,
                                             started,
                                             in);

        ::close(static_cast<int>(said));
        (void)job;
        test_child_reap(static_cast<pid_t>(process),
                        timeout,
                        _limit_ms,
                        in,
                        _tally,
                        _run,
                        _control,
                        _returned);
#endif  // _WIN32

        return true;
    }

    /**
     * @brief Runs a test in a child process of its own held to `_limit_ms`
     *        (c/test_child.h): a fork, or the program run again for it; in
     *        the program run again for a later event, passed by as the
     *        parent had it, or run there as the child it was run for.
     *
     * @warning Allocates.
     *
     * @param[in]     _test      the test.
     * @param[in]     _limit_ms  its limit in milliseconds; 0 for none.
     * @param[in,out] _tally     the test's tally.
     * @param[in,out] _run       the test's run.
     * @param[in,out] _control   the run's control.
     * @param[out]    _returned  what the test returned; `true` when it was
     *                           killed or crashed, its failure counted.
     * @return `false` when the caller runs it here.
     */
    inline
    bool
    test_isolated(
        const DTestSpec& _test,
        unsigned long    _limit_ms,
        DTestRunTally&   _tally,
        DTestRun&        _run,
        DTestRunControl& _control,
        bool&            _returned
    )
    {
        const int turn = d_test_child_isolate_turn();

        // the program run again: an isolated test before its own
        if (turn == D_TEST_CHILD_TURN_SKIP)
        {
            return test_isolate_skipped(_tally,
                                        _run,
                                        _control,
                                        _returned);
        }

        // the program run again for this one: it runs it, sends its
        // message, and ends
        if (turn == D_TEST_CHILD_TURN_MINE)
        {
            d_test_child_isolate_mine();
            test_child_run(_test,
                           d_test_child_tell(),
                           _control,
                           _tally.view);
        }

#if !defined(_WIN32)
        // a fork
        if (turn == D_TEST_CHILD_TURN_FORK)
        {
            return test_isolated_fork(_test,
                                      _limit_ms,
                                      _tally,
                                      _run,
                                      _control,
                                      _returned);
        }
#endif  // !defined(_WIN32)

        // the program run again for it, or here where it cannot be found
        return (turn == D_TEST_CHILD_TURN_EXEC)
                   ? test_isolated_exec(_limit_ms,
                                        _tally,
                                        _run,
                                        _control,
                                        _returned)
                   : test_isolate_here();
    }
#endif  // D_TEST_SUITE_HAS_ISOLATE

    // 4.6.3  A run's jobs (c/test_jobs.h)
    //--------------------------------------------------------------------------
    /**
     * @brief How many tests at a time a run's options take, as the C face's
     *        d_test_jobs says, and why one when they ask for more.
     *
     * @warning Allocates, for a reason.
     *
     * @param[in]  _opts  the options.
     * @param[out] _mode  the mode the jobs run in.
     * @param[out] _why   why one, or empty.
     * @return how many; 1 for one at a time.
     */
    inline
    std::size_t
    test_jobs_count(
        const DTestOptionSet& _opts,
        DTestJobsMode&        _mode,
        std::string&          _why
    )
    {
        dj_test_suite_options c{};
        int                   mode     = 0;
        char                  why[160] = {0};

        d_test_suite_options_init(&c);
        c.jobs         = run_jobs(_opts);
        c.jobs_mode    = static_cast<int>(run_jobs_mode(_opts));
        c.list         = run_list(_opts);
        c.list_probes  = run_list_probes(_opts);
        c.break_on     = static_cast<int>(run_break(_opts));
        c.leak_check   = run_leak_check(_opts);
        c.timeout_mode = static_cast<int>(run_timeout_mode(_opts));

        const std::size_t jobs = d_test_jobs(&c,
                                             &mode,
                                             why,
                                             sizeof(why));

        _mode = static_cast<DTestJobsMode>(mode);
        _why  = why;

        return jobs;
    }

#if D_INTERNAL_TEST_JOBS_ANY
    // worker processes are fork's, or the program run again (always so on
    // Windows); POSIX's calls sit in branches of their own, which say so
    // again where check_crt_calls reads it; worker threads are
    // std::thread's, on every system

    // DTestJobKind
    //   enum: a jobs run's messages: a task handed out, the end of the tasks,
    // a test's function begun (with its limit) and returned, a test's
    // result, what a teardown added to the last test a worker ran, and an
    // abort in a worker run again on Windows, whose exit code an exit's
    // could be.
    enum class DTestJobKind
    {
        task    = 1,
        end     = 2,
        begun   = 3,
        ended   = 4,
        result  = 5,
        late    = 6,
        aborted = 7
    };

    // DTestJobState
    //   enum: where a task is: not handed out, out, its result in (more may
    // come from a teardown), final, or told.
    enum class DTestJobState
    {
        waiting = 0,
        out     = 1,
        ended   = 2,
        final   = 3,
        told    = 4
    };

    // DTestJobTask
    //   struct: one test of a jobs run: where it is, its node's id as a run
    // one at a time gives it, and what came of it.
    struct DTestJobTask
    {
        std::size_t   block    = 0;      // its block's place
        std::size_t   test     = 0;      // its place in the block
        std::size_t   id       = 0;      // its node's id
        bool          serial   = false;  // tagged to run alone
        double        last_ns  = 0.0;    // its last time; 0 for none
        DTestJobState state    = DTestJobState::waiting;
        DTestRun      run{};             // its run, from its worker
        std::string   events;            // what it told there, encoded
        std::string   lost;              // a failure the run made of it
        std::string   kept;              // a lost one's directory, kept
        bool          stopped  = false;  // its worker's run stopped
    };

    // DTestJobMail
    //   struct: a worker thread's mailbox (below).
    struct DTestJobMail;

    // DTestJobLine
    //   struct: one way between a jobs run's parent and a worker: a pipe's
    // end, for a worker process; or a worker thread's mailbox, both ways of
    // which the run's lock guards.
    struct DTestJobLine
    {
        int           fd   = -1;       // a pipe's end; -1 for a thread's
        DTestJobMail* mail = nullptr;  // a thread's; none for a pipe
        bool          up   = false;    // the worker's way to its parent
    };

    // DTestJobSlot
    //   struct: a worker as the parent keeps it: a process or a thread.
    struct DTestJobSlot
    {
        bool          alive    = false;  // a worker is in the slot
        long          pid      = 0;      // a process's; 0 for a thread's
        intptr_t      process  = -1;     // its pid, or a HANDLE
        intptr_t      job      = -1;     // its job (Windows), or -1
        DTestJobLine  to{};              // its tasks' line
        int           results  = -1;     // a process's results' pipe end
        DTestJobMail* mail     = nullptr;  // a thread's mailbox, owned
        std::size_t   task     = static_cast<std::size_t>(-1);  // its test
        std::size_t   last     = static_cast<std::size_t>(-1);  // owes late
        bool          ending   = false;  // told there are no more tasks
        bool          aborted  = false;  // told its test aborts
        bool          begun    = false;  // its test's function runs
        uint64_t      begun_ns = 0;      // since then
        unsigned long limit_ms = 0;      // that function's limit; 0 none
        std::string   in;                // what it sent, not yet taken
    };

    // D_INTERNAL_TEST_JOB_NONE
    //   constant: no task.
    #define D_INTERNAL_TEST_JOB_NONE  (static_cast<std::size_t>(-1))

#if D_TEST_SUITE_HAS_JOB_THREADS
    // DTestJobMail
    //   struct: a worker thread's messages, both ways; its wake; its end;
    // and what it starts from: its own copy of the run's tasks, as a fork
    // copies them, which it writes its runs into.
    struct DTestJobMail
    {
        std::mutex*               lock        = nullptr;  // the run's
        std::condition_variable*  parent_wake = nullptr;  // the run's
        std::condition_variable   wake;                   // the worker's
        std::string               down;                   // to the worker
        std::size_t               taken       = 0;        // of down, taken
        std::string               up;                     // to the parent
        bool                      left        = false;    // it has ended
        std::thread               thread;
        std::vector<DTestJobTask> tasks;                  // its own copy
        std::string               run_dir;                // the run's
        long                      number      = 0;        // its own, t1 on
    };
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if defined(_WIN32)
    /**
     * @brief Writes all of a message to a pipe, the runtime's descriptor over
     *        its handle.
     *
     * @param[in] _fd     the pipe.
     * @param[in] _bytes  the message.
     * @return `true` when all of it was written.
     */
    inline
    bool
    test_job_write(
        int                _fd,
        const std::string& _bytes
    )
    {
        std::size_t sent = 0;

        // until all of it is written, or the pipe refuses
        while (sent < _bytes.size())
        {
            const std::size_t left  = _bytes.size() - sent;
            const int         wrote = ::_write(
                                          _fd,
                                          _bytes.data() + sent,
                                          static_cast<unsigned int>(
                                              (left > 0x10000000u)
                                                  ? 0x10000000u
                                                  : left));

            if (wrote <= 0)
            {
                return false;
            }

            sent += static_cast<std::size_t>(wrote);
        }

        return true;
    }

    /**
     * @brief Reads all of a buffer from a pipe, the runtime's descriptor over
     *        its handle.
     *
     * @param[in]  _fd      the pipe.
     * @param[out] _bytes   the buffer.
     * @param[in]  _length  how many.
     * @return `true` when all were read; `false` at its end or on an error.
     */
    inline
    bool
    test_job_read(
        int         _fd,
        char*       _bytes,
        std::size_t _length
    )
    {
        // until every byte is read, or the pipe ends or fails
        while (_length != 0)
        {
            const int got = ::_read(_fd,
                                    _bytes,
                                    static_cast<unsigned int>(
                                        (_length > 0x10000000u)
                                            ? 0x10000000u
                                            : _length));

            if (got <= 0)
            {
                return false;
            }

            _bytes  += got;
            _length -= static_cast<std::size_t>(got);
        }

        return true;
    }
#else
    /**
     * @brief Writes all of a message to a pipe, again where a signal cut it
     *        short.
     *
     * @param[in] _fd     the pipe.
     * @param[in] _bytes  the message.
     * @return `true` when all of it was written.
     */
    inline
    bool
    test_job_write(
        int                _fd,
        const std::string& _bytes
    )
    {
        std::size_t sent = 0;

        // until all of it is written, or the pipe refuses
        while (sent < _bytes.size())
        {
            const ssize_t wrote = ::write(_fd,
                                          _bytes.data() + sent,
                                          _bytes.size() - sent);

            if ( (wrote < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            if (wrote <= 0)
            {
                return false;
            }

            sent += static_cast<std::size_t>(wrote);
        }

        return true;
    }

    /**
     * @brief Reads all of a buffer from a pipe.
     *
     * @param[in]  _fd      the pipe.
     * @param[out] _bytes   the buffer.
     * @param[in]  _length  how many.
     * @return `true` when all were read; `false` at its end or on an error.
     */
    inline
    bool
    test_job_read(
        int         _fd,
        char*       _bytes,
        std::size_t _length
    )
    {
        // until every byte is read, or the pipe ends or fails
        while (_length != 0)
        {
            const ssize_t got = ::read(_fd,
                                       _bytes,
                                       _length);

            if ( (got < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            if (got <= 0)
            {
                return false;
            }

            _bytes  += got;
            _length -= static_cast<std::size_t>(got);
        }

        return true;
    }

#endif  // _WIN32
#endif  // D_TEST_SUITE_HAS_JOBS

    /**
     * @brief Sends one message of a jobs run down a line: its kind, its task
     *        and its length, then its bytes; to a pipe, or into a worker
     *        thread's mailbox, its reader woken.
     *
     * @warning Allocates.
     *
     * @param[in] _line   the line.
     * @param[in] _kind   its kind.
     * @param[in] _task   the task it is about.
     * @param[in] _bytes  its bytes.
     * @return `true` when it was sent whole.
     */
    inline
    bool
    test_job_send(
        const DTestJobLine& _line,
        DTestJobKind        _kind,
        std::size_t         _task,
        const std::string&  _bytes
    )
    {
        std::string out{};

        test_child_put(out,
                       static_cast<uint64_t>(_kind));
        test_child_put(out,
                       static_cast<uint64_t>(_task));
        test_child_put(out,
                       static_cast<uint64_t>(_bytes.size()));
        out += _bytes;

#if D_TEST_SUITE_HAS_JOB_THREADS
        // a thread's: put whole, under the run's lock
        if (_line.mail)
        {
            const std::lock_guard<std::mutex> hold(*_line.mail->lock);

            if (_line.up)
            {
                _line.mail->up += out;
                _line.mail->parent_wake->notify_one();
            }
            else
            {
                _line.mail->down += out;
                _line.mail->wake.notify_one();
            }

            return true;
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
        return test_job_write(_line.fd,
                              out);
#else
        return false;
#endif  // D_TEST_SUITE_HAS_JOBS
    }

    /**
     * @brief Reads a message's header off a line: from a pipe, or from a
     *        worker thread's mailbox, waiting until it is in.
     *
     * @param[in]  _line  the line from the parent.
     * @param[out] _head  the header's bytes.
     * @return `false` when the parent's end closed.
     */
    inline
    bool
    test_job_head(
        const DTestJobLine& _line,
        char                (&_head)[24]
    )
    {
#if D_TEST_SUITE_HAS_JOB_THREADS
        // a thread's: once it is in, under the run's lock
        if (_line.mail)
        {
            DTestJobMail&                mail = *_line.mail;
            std::unique_lock<std::mutex> hold(*mail.lock);

            // a header's 24 bytes
            mail.wake.wait(hold,
                           [&mail]()
                           {
                               return ( (mail.down.size() - mail.taken) >=
                                        24u );
                           });
            std::memcpy(_head,
                        mail.down.data() + mail.taken,
                        sizeof(_head));
            mail.taken += sizeof(_head);

            // all taken: the box starts again
            if (mail.taken == mail.down.size())
            {
                mail.down.clear();
                mail.taken = 0;
            }

            return true;
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
        return test_job_read(_line.fd,
                             _head,
                             sizeof(_head));
#else
        (void)_head;

        return false;
#endif  // D_TEST_SUITE_HAS_JOBS
    }

    /**
     * @brief Reads a message's bytes off a line, after its header: from a
     *        pipe, or from a worker thread's mailbox, where they came with it.
     *
     * @warning Allocates.
     *
     * @param[in]  _line    the line from the parent.
     * @param[in]  _length  how many.
     * @param[out] _bytes   receives them.
     * @return `false` when the parent's end closed first.
     */
    inline
    bool
    test_job_body(
        const DTestJobLine& _line,
        std::size_t         _length,
        std::string&        _bytes
    )
    {
        _bytes.assign(_length,
                      '\0');

        if (_length == 0u)
        {
            return true;
        }

#if D_TEST_SUITE_HAS_JOB_THREADS
        // a thread's: put whole with its header, under the run's lock
        if (_line.mail)
        {
            DTestJobMail&                     mail = *_line.mail;
            const std::lock_guard<std::mutex> hold(*mail.lock);

            if ( (mail.down.size() - mail.taken) < _length )
            {
                return false;
            }

            std::memcpy(&_bytes[0],
                        mail.down.data() + mail.taken,
                        _length);
            mail.taken += _length;

            // all taken: the box starts again
            if (mail.taken == mail.down.size())
            {
                mail.down.clear();
                mail.taken = 0;
            }

            return true;
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
        return test_job_read(_line.fd,
                             &_bytes[0],
                             _length);
#else
        return false;
#endif  // D_TEST_SUITE_HAS_JOBS
    }

    /**
     * @brief A worker takes its next message: a task, or the end. A task
     *        comes with where its test was written, its node's id and
     *        whether it runs alone, which a worker run again, which has no
     *        copy of the run's tasks, takes as its own.
     *
     * @warning Allocates.
     *
     * @param[in]     _line  the line from the parent.
     * @param[out]    _kind  its kind.
     * @param[out]    _task  its task.
     * @param[in,out] _fill  the worker's tasks, which the task's description
     *                       fills; `nullptr` for a copy the worker has.
     * @return `false` when the parent's end closed.
     */
    inline
    bool
    test_job_take(
        const DTestJobLine&        _line,
        DTestJobKind&              _kind,
        std::size_t&               _task,
        std::vector<DTestJobTask>* _fill = nullptr
    )
    {
        char        head[24] = {0};
        std::string in{};
        std::string body{};
        std::size_t at       = 0;
        uint64_t    kind     = 0;
        uint64_t    task     = 0;
        uint64_t    length   = 0;
        uint64_t    place[4] = { 0, 0, 0, 0 };

        if (!test_job_head(_line,
                           head))
        {
            return false;
        }

        in.assign(head,
                  sizeof(head));
        (void)test_child_get(in,
                             at,
                             kind);
        (void)test_child_get(in,
                             at,
                             task);
        (void)test_child_get(in,
                             at,
                             length);
        _kind = static_cast<DTestJobKind>(kind);
        _task = static_cast<std::size_t>(task);

        // its description: the written block's place, the test's, its
        // node's id, and whether it runs alone
        if (!test_job_body(_line,
                           static_cast<std::size_t>(length),
                           body))
        {
            return false;
        }

        at = 0;

        if ( (_fill != nullptr)                    &&
             (_kind == DTestJobKind::task)         &&
             (test_child_get(body, at, place[0]))  &&
             (test_child_get(body, at, place[1]))  &&
             (test_child_get(body, at, place[2]))  &&
             (test_child_get(body, at, place[3])) )
        {
            if (_task >= _fill->size())
            {
                _fill->resize(_task + 1u);
            }

            DTestJobTask& filled = (*_fill)[_task];

            filled.block  = static_cast<std::size_t>(place[0]);
            filled.test   = static_cast<std::size_t>(place[1]);
            filled.id     = static_cast<std::size_t>(place[2]);
            filled.serial = (place[3] != 0u);
        }

        return true;
    }

    /**
     * @brief Says, in a worker, that its test's function begins with its
     *        limit, or has returned, so the parent holds it to its limit.
     *
     * @param[in] _control  the worker's control.
     * @param[in] _begun    `true` as it begins, `false` as it returns.
     * @param[in] _limit    its limit in milliseconds; 0 for none.
     */
    inline
    void
    test_job_said(
        const DTestRunControl& _control,
        bool                   _begun,
        unsigned long          _limit
    )
    {
        std::string  limit{};
        DTestJobLine line{};

        // only a worker's: a thread's mailbox, or a process's pipe
        line.fd   = _control.jobs_fd;
        line.mail = static_cast<DTestJobMail*>(_control.jobs_mail);
        line.up   = true;

        if ( (!line.mail) &&
             (line.fd < 0) )
        {
            return;
        }

        test_child_put(limit,
                       static_cast<uint64_t>(_limit));
        (void)test_job_send(line,
                            (_begun) ? DTestJobKind::begun
                                     : DTestJobKind::ended,
                            _control.jobs_task,
                            limit);

        return;
    }

#endif  // D_INTERNAL_TEST_JOBS_ANY

NS_END  // internal

/**
 * @brief Runs one test function once, with a check sink installed for its
 *        length (test_suite.h), so its D_TEST_REQUIRE, D_TEST_EXPECT,
 *        D_TEST_SKIP and D_TEST_NOTE are counted and kept as a C suite counts
 *        and keeps them.
 *
 * @warning Allocates.
 *
 * @param[in] _test   the test's row.
 * @param[in] _timed  whether to time it.
 * @return what it gave.
 *
 * As in a C suite: returning false fails the test unless a check already
 * did, a failed D_TEST_EXPECT fails it whatever it returns, a test that made
 * no check is one check of its return, and a skip is neither passed nor
 * failed. A test that returns past its own time limit (the row's timeout_ms)
 * fails, as the C face's after mode has it. A row with no function fails, as
 * one failed check. The runners (run_module_tests) add the rest: hooks,
 * listeners, pausing and the other time limit modes.
 */
inline
DTestRun
run_test(
    const DTestSpec& _test,
    bool             _timed = false
)
{
    DTestRun run{};

    run.timed = _timed;

    // a row with no function fails its test
    if (_test.fn == nullptr)
    {
        run.status        = DTestStatus::failed;
        run.checks        = 1;
        run.checks_failed = 1;
        run.said.push_back("FAIL no test function");

        return run;
    }

    internal::DTestRunTally  tally{};
    dj_test_suite_event_node view{};

    // the test's node, which a snapshot is named from; no listener is told
    view.kind       = D_TEST_SUITE_NODE_TEST;
    view.name       = (_test.name != nullptr) ? _test.name : "";
    view.descriptor = _test.descriptor;
    tally.view      = &view;

    bool returned = false;

    // every fake as new (c/test_fake.h), before the test's scope opens
    d_test_fakes_reset_for_test();

    const size_t   updated  = d_test_suite_updated_count();
    const size_t   scope    = d_test_scope_open();
    const bool     clocked  = ( (_timed) ||
                                (_test.timeout_ms != 0) );
    const uint64_t started  = (clocked) ? internal::test_ns() : 0u;
    uint64_t       elapsed  = 0;

    {
        const dj_test_check_sink    sink = internal::test_run_sink(tally);
        internal::DTestRunSinkGuard guard(&sink);

        returned = internal::test_call(_test,
                                       tally);
    }

    // its fixtures and its scope end with it (c/test_fixture.h)
    d_test_fixtures_end(D_TEST_FIXTURE_TEST);
    (void)d_test_scope_close(scope,
                             false,
                             D_TEST_SUITE_KEEP_TEMP_NEVER);

    // the test's time, and the expected texts it rewrote
    if (clocked)
    {
        const uint64_t ended = internal::test_ns();

        elapsed = (ended >= started) ? (ended - started) : 0u;
    }

    // a timed run keeps it
    if (_timed)
    {
        run.elapsed_ns = static_cast<double>(elapsed);
    }

    run.checks_updated = d_test_suite_updated_count() - updated;
    internal::test_run_finish(tally,
                              returned);

    // returned past its own limit
    if ( (_test.timeout_ms != 0)  &&
         (!tally.skipped)         &&
         (elapsed > static_cast<uint64_t>(_test.timeout_ms) * 1000000u) )
    {
        char text[96] = {0};

        (void)std::snprintf(text,
                            sizeof(text),
                            "ran %lu ms, over its %lu ms limit",
                            static_cast<unsigned long>(elapsed / 1000000u),
                            _test.timeout_ms);
        internal::test_run_fail(tally,
                                text,
                                nullptr,
                                nullptr,
                                0);
    }

    // a test that ran as its marks say (c/test_marks.h)
    internal::test_run_settle(tally);
    internal::test_run_take(run,
                            tally);

    return run;
}

// 4.6    Running a module
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Says whether `_filter` selects a test, as the C face's --filter
     *        does, by its "module/block/test" path (d_test_selects), and, in
     *        a rerun, whether it failed last time.
     *
     * @warning Allocates.
     *
     * @param[in] _filter  the filter; empty selects every test.
     * @param[in] _module  the test's module's name, or `nullptr`.
     * @param[in] _block   its block's name, or `nullptr`.
     * @param[in] _test    its name, or `nullptr`.
     * @param[in] _rerun   a rerun's state, whose failures alone run;
     *                     `nullptr` for no rerun.
     * @param[in] _tags    the test's tags, its block's and module's with
     *                     them, for the filter's tag:NAME; may be `nullptr`.
     * @return `true` when the filter picks the path.
     */
    inline
    bool
    test_selected(
        const std::string&   _filter,
        const char*          _module,
        const char*          _block,
        const char*          _test,
        const dj_test_state* _rerun = nullptr,
        const char*          _tags  = nullptr
    )
    {
        const char* const again = d_test_child_target();

        // no filter and no rerun selects everything, but in the program run
        // again for one test (c/test_child.h)
        if ( (_filter.empty())    &&
             (_rerun == nullptr)  &&
             (again == nullptr) )
        {
            return true;
        }

        const std::string path = std::string((_module != nullptr) ? _module
                                                                  : "") +
                                 "/" + ((_block != nullptr) ? _block : "") +
                                 "/" + ((_test != nullptr) ? _test : "");

        // the program run again keeps to the test it was run for
        if (again != nullptr)
        {
            return (path == again);
        }

        return ( (d_test_selects_tagged(_filter.c_str(),
                                        path.c_str(),
                                        _tags)) &&
                 ( (_rerun == nullptr) ||
                   (d_test_state_failed_at(_rerun,
                                           path.c_str())) ) );
    }

    /**
     * @brief A test's tags, its block's and module's with them.
     *
     * @warning Allocates.
     *
     * @param[in] _module  the module's tags, or `nullptr`.
     * @param[in] _block   the block's, or `nullptr`.
     * @param[in] _test    the test's, or `nullptr`.
     * @return the tags, a space after each spec's; empty for none.
     */
    inline
    std::string
    test_tags(
        const char* _module,
        const char* _block,
        const char* _test
    )
    {
        std::string tags;

        // each spec's, a space after it
        for (const char* part : { _module, _block, _test })
        {
            if (part != nullptr)
            {
                tags += part;
                tags += ' ';
            }
        }

        return tags;
    }

    /**
     * @brief Says whether a block of a run holds a test the filter selected:
     *        a heading with none beneath it is left out of every view.
     *
     * @param[in] _run    the run.
     * @param[in] _block  the block's place.
     * @return `true` when it holds one.
     */
    inline
    bool
    block_selected(
        const DModuleRun& _run,
        std::size_t       _block
    )
    {
        std::size_t ti = 0;

        // the first selected test settles it
        for (ti = 0; ti < _run.blocks[_block].size(); ++ti)
        {
            if (_run.blocks[_block][ti].selected)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Says whether a run holds a test the filter selected.
     *
     * @param[in] _run  the run.
     * @return `true` when it holds one.
     */
    inline
    bool
    run_selected(
        const DModuleRun& _run
    )
    {
        std::size_t bi = 0;

        // the first block with one settles it
        for (bi = 0; bi < _run.blocks.size(); ++bi)
        {
            if (block_selected(_run,
                               bi))
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Gives a node as a listener is told of it.
     *
     * @param[in] _kind        its kind (D_TEST_SUITE_NODE_*).
     * @param[in] _id          its id.
     * @param[in] _name        its name, or `nullptr` for "".
     * @param[in] _descriptor  its descriptor, or `nullptr`.
     * @param[in] _module      its module's name, or `nullptr`.
     * @param[in] _block       its block's name, or `nullptr`.
     * @return the node, with no check counted, not skipped and untimed.
     */
    inline
    dj_test_suite_event_node
    test_node_view(
        int         _kind,
        std::size_t _id,
        const char* _name,
        const char* _descriptor,
        const char* _module,
        const char* _block
    )
    {
        dj_test_suite_event_node view{};

        view.kind          = _kind;
        view.id            = _id;
        view.name          = (_name != nullptr) ? _name : "";
        view.descriptor    = _descriptor;
        view.module        = _module;
        view.block         = _block;
        view.checks        = 0;
        view.checks_failed = 0;
        view.skipped       = false;
        view.skip_reason   = nullptr;
        view.elapsed_ns    = 0.0;
        view.not_run       = false;

        return view;
    }

    /**
     * @brief Tells the run's listeners of an event, when it has any; a test's
     *        end makes its mark, when the run keeps a line of them.
     *
     * @param[in] _control  the run's control.
     * @param[in] _kind     the event's kind.
     * @param[in] _context  its context, borrowed for the call.
     */
    inline
    void
    test_tell(
        const DTestRunControl& _control,
        int                    _kind,
        const void*            _context
    )
    {
        // a run with listeners
        if (_control.listeners != nullptr)
        {
            _control.listeners->fire(_kind,
                                     _context,
                                     _control.quiet);
        }

        // a test's end, marked (c/test_suite.h, 3.17)
        if ( (_kind == D_TEST_EVENT_TEST_END) &&
             (_control.progress != nullptr) )
        {
            d_test_progress_mark(
                _control.progress,
                d_test_progress_mark_of(
                    static_cast<const dj_test_suite_event_node*>(_context)),
                true);
        }

        return;
    }

    // a test's path, module/block/test, defined with the shards below: the
    // run's own test begins its children's count by it (c/test_child.h)
    inline
    std::string
    test_path_of(
        const DModuleSpec& _module,
        const DBlockSpec&  _block,
        const DTestSpec&   _test
    );

    // DTestScope
    //   struct: where a test runs: its module and block, whose hooks are
    // around it, and the guard a failed setup left (empty for none).
    struct DTestScope
    {
        const DModuleSpec* module;  // its module
        const DBlockSpec*  block;   // its block
        std::string        guard;   // a failed setup's line, or empty
    };

    /**
     * @brief Calls a test here, under its tally's sink, with the watchdog
     *        armed for it when the run's mode is the watchdog's.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in,out] _control  the run's control, which owns the watchdog.
     * @param[in,out] _tally    the test's tally.
     * @return what the test returned.
     */
    inline
    bool
    test_run_called(
        const DTestSpec&   _test,
        const DTestScope&  _scope,
        DTestTimeoutMode   _mode,
        unsigned long      _limit,
        DTestRunControl&   _control,
        DTestRunTally&     _tally
    )
    {
        bool returned = true;

#if D_TEST_SUITE_HAS_WATCHDOG
        const bool watched = ( (_mode == DTestTimeoutMode::watchdog) &&
                               (_limit != 0) );

        // the watchdog starts with the first test it watches
        if ( (watched) &&
             (!_control.watchdog) )
        {
            _control.watchdog.reset(d_test_watchdog_new(),
                                    &d_test_watchdog_free);
        }

        // armed for this test, by its path
        if ( (watched) &&
             (_control.watchdog) )
        {
            const std::string path =
                std::string(_scope.module->name) + "/" +
                _scope.block->name + "/" + _test.name;

            d_test_watchdog_arm(_control.watchdog.get(),
                                path.c_str(),
                                _limit);
        }
#else
        (void)_scope;
        (void)_mode;
        (void)_limit;
        (void)_control;
#endif  // D_TEST_SUITE_HAS_WATCHDOG

#if D_INTERNAL_TEST_JOBS_ANY
        // a worker's test tells its parent, which holds it to its limit
        test_job_said(_control,
                      true,
                      _limit);
#endif  // D_INTERNAL_TEST_JOBS_ANY

        {
            const dj_test_check_sink sink = test_run_sink(_tally);
            DTestRunSinkGuard        guard(&sink);
            // the test's own frame of mocks (c/test_mock.h), checked into
            // its tally as it returns
            const std::size_t        frame =
                d_test_mocks_open(_control.mock_calls);

            returned = test_call(_test,
                                 _tally);
            (void)d_test_mocks_close(frame);
        }

#if D_INTERNAL_TEST_JOBS_ANY
        test_job_said(_control,
                      false,
                      0);
#endif  // D_INTERNAL_TEST_JOBS_ANY

#if D_TEST_SUITE_HAS_WATCHDOG
        // disarmed as it returns
        if (_control.watchdog)
        {
            d_test_watchdog_disarm(_control.watchdog.get());
        }
#endif  // D_TEST_SUITE_HAS_WATCHDOG

        return returned;
    }

    /**
     * @brief Runs one attempt of a test past its before_each: the test under
     *        its time limit (after, the watchdog's, or in a child process),
     *        its clock, and its checks settled.
     *
     * @warning Allocates.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in,out] _control  the run's control.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in,out] _tally    the test's tally.
     * @param[in,out] _run      the test's run.
     * @param[out]    _elapsed  its time in nanoseconds, when it was clocked.
     */
    inline
    void
    test_run_attempt(
        const DTestSpec&      _test,
        const DTestScope&     _scope,
        DTestRunControl&      _control,
        unsigned long         _limit,
        DTestTimeoutMode      _mode,
        DTestRunTally&        _tally,
        DTestRun&             _run,
        uint64_t&             _elapsed
    )
    {
        const std::size_t updated  = d_test_suite_updated_count();
        const bool        clocked  = ( (_run.timed) ||
                                       (_limit != 0) );
        const uint64_t    started  = (clocked) ? internal::test_ns() : 0u;
        bool              alone    = false;
        bool              returned = true;
        // the run's own test begins its children's count (c/test_child.h)
        const bool        top      =
            ( (_scope.module != nullptr) &&
              (_scope.block != nullptr) )
                ? d_test_child_top_begin(test_path_of(*_scope.module,
                                                      *_scope.block,
                                                      _test).c_str())
                : d_test_child_top_begin(nullptr);

#if D_TEST_SUITE_HAS_ISOLATE
        // a child process of its own, held to its limit (c/test_child.h
        // says which)
        if (_mode == DTestTimeoutMode::isolate)
        {
            alone = test_isolated(_test,
                                  _limit,
                                  _tally,
                                  _run,
                                  _control,
                                  returned);

            // a child's unresolved test, marked here, stops the run with stop
            if ( (_tally.unresolved) &&
                 (_control.hook_failure == DTestHookFailure::stop) )
            {
                _control.stopped = true;
            }
        }
#endif  // D_TEST_SUITE_HAS_ISOLATE

        // here, unless a child ran it
        if (!alone)
        {
            returned = test_run_called(_test,
                                       _scope,
                                       _mode,
                                       _limit,
                                       _control,
                                       _tally);
            _run.checks_updated = d_test_suite_updated_count() - updated;
        }

        // its clock stops first, so the hooks after it are not its
        if (clocked)
        {
            const uint64_t ended = internal::test_ns();

            _elapsed = (ended >= started) ? (ended - started) : 0u;
        }

        // a timed run keeps it
        if (_run.timed)
        {
            _run.elapsed_ns = static_cast<double>(_elapsed);
        }

        test_run_finish(_tally,
                        returned);

        // a stop the test asked for
        if (d_test_suite_take_stop())
        {
            _control.stopped = true;
        }

        // its children's count ends with it
        if (top)
        {
            d_test_child_top_end();
        }

        return;
    }

    /**
     * @brief Runs a test that is to run: its block's before_each, then the
     *        test under its time limit (after, the watchdog's, or in a child
     *        process), its clock, and its checks settled.
     *
     * @warning Allocates.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in,out] _tally    the test's tally.
     * @param[in,out] _run      the test's run.
     * @param[out]    _elapsed  its time in nanoseconds, when it was clocked.
     * @return `true` when it ran; `false` when a failed before_each guarded
     *         it.
     */
    inline
    bool
    test_run_guarded(
        const DTestSpec&      _test,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        unsigned long         _limit,
        DTestTimeoutMode      _mode,
        DTestRunTally&        _tally,
        DTestRun&             _run,
        uint64_t&             _elapsed
    )
    {
        // the block's before_each: a failure guards the test
        if (!test_hook_held(_scope.block->before_each,
                            _tally))
        {
            const std::string text = test_hook_text("before_each",
                                                    "block",
                                                    _scope.block->name);

            // skipped, naming it; or failed, and the run perhaps stopped
            if (run_hook_failure(_opts) == DTestHookFailure::skip)
            {
                _tally.say("skipped: " + text,
                           true,
                           text);
            }
            else
            {
                test_run_fail(_tally,
                              text.c_str(),
                              nullptr,
                              nullptr,
                              0);

                // a stop on a hook's failure ends the run
                if (run_hook_failure(_opts) == DTestHookFailure::stop)
                {
                    _control.stopped = true;
                }
            }

            return false;
        }

        test_run_attempt(_test,
                         _scope,
                         _control,
                         _limit,
                         _mode,
                         _tally,
                         _run,
                         _elapsed);

        return true;
    }

    /**
     * @brief Settles a test's run once its checks are taken, and tells the
     *        listeners how it ended.
     *
     * @param[in,out] _run      the test's run.
     * @param[in,out] _view     its node, as the listeners are told of it.
     * @param[in]     _elapsed  its time in nanoseconds.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     *
     * A test not run is neither passed nor failed; a failure counts toward
     * the run's stop.
     */
    inline
    void
    test_run_told(
        DTestRun&                 _run,
        dj_test_suite_event_node& _view,
        uint64_t                  _elapsed,
        const DTestOptionSet&     _opts,
        DTestRunControl&          _control
    )
    {
        // not run: neither passed nor failed
        if (_run.not_run)
        {
            _run.status = DTestStatus::pending;
        }

        // a failure counts toward the run's stop
        if (_run.status == DTestStatus::failed)
        {
            ++_control.failures;

            // a stop on the first failure, or at the cap
            if ( (stop_on_failure(_opts)) ||
                 ( (max_failures(_opts) != 0) &&
                   (_control.failures >= max_failures(_opts)) ) )
            {
                _control.stopped = true;
            }
        }

        // how it ended, told
        _view.checks        = _run.checks;
        _view.checks_failed = _run.checks_failed;
        _view.skipped       = ( (test_status_skips(_run.status)) ||
                                (_run.not_run) );
        _view.skip_reason   = (_run.not_run)            ? "not run"
                            : (_run.skip_reason.empty()) ? nullptr
                            : _run.skip_reason.c_str();
        _view.elapsed_ns    = static_cast<double>(_elapsed);
        _view.not_run       = _run.not_run;
        _view.outcome       = _run.outcome;
        _view.attempts      = _run.attempts;

        const int verdict = (_view.skipped)
                                ? D_TEST_EVENT_TEST_SKIPPED
                          : (_run.status == DTestStatus::failed)
                                ? D_TEST_EVENT_TEST_FAILED
                                : D_TEST_EVENT_TEST_PASSED;

        test_tell(_control,
                  verdict,
                  &_view);
        test_tell(_control,
                  D_TEST_EVENT_TEST_END,
                  &_view);

        return;
    }

    /**
     * @brief Sets how the calling thread's tests make their clocks
     *        (c/test_clock.h), as the options say.
     *
     * @param[in] _opts  the options.
     * @return the thread's settings before.
     */
    inline
    dj_test_clock_settings
    test_clock_configured(
        const DTestOptionSet& _opts
    )
    {
        const dj_test_clock_settings now = { run_clock_step(_opts),
                                             run_clock_rate(_opts),
                                             run_clock_scope(_opts) };
        dj_test_clock_settings       was = { 0u, 0u, D_TEST_CLOCK_THREAD };

        d_test_clock_configure(&now,
                               &was);

        return was;
    }

    /**
     * @brief Starts a test with its clock on where its tags ask
     *        (c/test_clock.h): clock:process the process's, clock the run's
     *        scope.
     *
     * @param[in] _tags  the test's tags, its block's and its module's.
     * @param[in] _opts  the options.
     * @return `false` where the process's clock was asked for beside other
     *         tests in threads, which the caller fails the test for.
     */
    inline
    bool
    test_clock_open(
        const std::string&    _tags,
        const DTestOptionSet& _opts
    )
    {
        int scope = -1;

        // the process's, asked by name; or the run's scope
        if (d_test_has_tag(_tags.c_str(),
                           D_TEST_CLOCK_PROCESS_TAG,
                           sizeof(D_TEST_CLOCK_PROCESS_TAG) - 1u))
        {
            scope = D_TEST_CLOCK_PROCESS;
        }
        else if (d_test_has_tag(_tags.c_str(),
                                D_TEST_CLOCK_TAG,
                                sizeof(D_TEST_CLOCK_TAG) - 1u))
        {
            scope = run_clock_scope(_opts);
        }

        // none asked for, or the process's beside others
        if (scope < 0)
        {
            return true;
        }

        if ( (scope == D_TEST_CLOCK_PROCESS) &&
             (d_test_jobs_thread() == D_TEST_JOBS_BESIDE) )
        {
            return false;
        }

        (void)d_test_clock_begin_in(scope);

        return true;
    }

    /**
     * @brief Gives a test's faults to the whole process where its tags ask
     *        (c/test_fault.h): faults:process.
     *
     * @param[in] _tags  the test's tags, its block's and its module's.
     * @return `false` where they were asked for beside other tests in
     *         threads, which the caller fails the test for.
     */
    inline
    bool
    test_faults_open(
        const std::string& _tags
    )
    {
        // not asked for
        if (!d_test_has_tag(_tags.c_str(),
                            D_TEST_FAULT_PROCESS_TAG,
                            sizeof(D_TEST_FAULT_PROCESS_TAG) - 1u))
        {
            return true;
        }

        // beside other tests in threads
        if (d_test_jobs_thread() == D_TEST_JOBS_BESIDE)
        {
            return false;
        }

        (void)d_test_faults_scope(D_TEST_FAULT_PROCESS);

        return true;
    }

    /**
     * @brief Ends a test's faults as its body ends, before its after_each:
     *        a note for each, and every one disarmed (c/test_fault.h).
     *
     * @param[in,out] _tally  the test's tally, which takes the notes.
     */
    inline
    void
    test_faults_close(
        DTestRunTally& _tally
    )
    {
        (void)d_test_faults_close(&test_run_note,
                                  &_tally);

        return;
    }

    /**
     * @brief Whether a test's tags, its block's and module's with them, ask
     *        only for probes that hold (c/test_probe.h).
     *
     * @warning Allocates.
     *
     * @param[in]  _test   the test's row.
     * @param[in]  _scope  where it runs.
     * @param[out] _why    receives, when one does not, its reason.
     * @param[in]  _size   the room at `_why`.
     * @param[out] _fails  receives whether the test is to fail rather than
     *                     be unsupported: a name no probe has, where the run
     *                     says so.
     * @return `true` when every one holds, or the tags ask for none.
     */
    inline
    bool
    test_probes_met(
        const DTestSpec&  _test,
        const DTestScope& _scope,
        char*             _why,
        std::size_t       _size,
        bool&             _fails
    )
    {
        const std::string tags = test_tags(_scope.module->tags,
                                           _scope.block->tags,
                                           _test.tags);

        return d_test_probes_met(tags.c_str(),
                                 _why,
                                 _size,
                                 &_fails);
    }

    /**
     * @brief Starts one test as a run starts it, as the C face's suite does:
     *        paused, not run after a stop, guarded by a failed setup, failed
     *        for want of a function, or run (test_run_guarded); each told to
     *        the listeners as it starts.
     *
     * @warning Allocates.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in,out] _tally    the test's tally.
     * @param[in,out] _run      the test's run; not selected when a paused
     *                          run leaves it out.
     * @param[in,out] _view     its node, as the listeners are told of it.
     * @param[out]    _elapsed  its time in nanoseconds, when it ran clocked.
     * @return `true` when it ran.
     */
    inline
    bool
    test_run_started(
        const DTestSpec&          _test,
        const DTestScope&         _scope,
        const DTestOptionSet&     _opts,
        DTestRunControl&          _control,
        unsigned long             _limit,
        DTestTimeoutMode          _mode,
        DTestRunTally&            _tally,
        DTestRun&                 _run,
        dj_test_suite_event_node& _view,
        uint64_t&                 _elapsed
    )
    {
        char why[D_TEST_PROBE_WHY_SIZE + 96] = {0};
        bool fails                           = false;

        // a paused run: left out, or skipped "paused"; no clock runs
        if (d_test_suite_paused(nullptr))
        {
            // left out
            if (run_paused_tests(_opts) == DTestPausedTests::omit)
            {
                _run.selected = false;

                return false;
            }

            _tally.skipped = true;
            _tally.reason  = "paused";
            _tally.said.push_back("skipped: paused");
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);
        }
        // a test after a stop is not run
        else if (_control.stopped)
        {
            _run.not_run = true;
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);
        }
        // a test a failed setup guards: skipped, naming it, or failed
        else if (!_scope.guard.empty())
        {
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);

            // skipped, or failed
            if (run_hook_failure(_opts) == DTestHookFailure::skip)
            {
                _tally.skipped = true;
                _tally.reason  = _scope.guard;
                _tally.said.push_back("skipped: " + _scope.guard);
            }
            else
            {
                test_run_fail(_tally,
                              _scope.guard.c_str(),
                              nullptr,
                              nullptr,
                              0);
            }
        }
        // a test a probe its tags ask for does not hold for: unsupported,
        // or failed, before its hooks run (c/test_probe.h)
        else if (!test_probes_met(_test,
                                  _scope,
                                  why,
                                  sizeof(why),
                                  fails))
        {
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);

            // failed, a name no probe has where the run says so; else
            // unsupported, its reason the probe's
            if (fails)
            {
                test_run_fail(_tally,
                              why,
                              nullptr,
                              nullptr,
                              0);
            }
            else
            {
                test_run_mark(&_tally,
                              D_TEST_MARK_UNSUPPORTED,
                              why);
            }
        }
        // a row with no function fails its test
        else if (_test.fn == nullptr)
        {
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);
            test_run_fail(_tally,
                          "no test function",
                          nullptr,
                          nullptr,
                          0);
        }
        // a test to run
        else
        {
            test_tell(_control,
                      D_TEST_EVENT_TEST_START,
                      &_view);

            return test_run_guarded(_test,
                                    _scope,
                                    _opts,
                                    _control,
                                    _limit,
                                    _mode,
                                    _tally,
                                    _run,
                                    _elapsed);
        }

        return false;
    }

    // DTestAttempt
    //   struct: where a test stood before its first attempt, so that each
    // retry starts from there (c/test_marks.h): the lines it had said, which
    // an attempt's follow; and its first failure, which a flaky test's note
    // names.
    struct DTestAttempt
    {
        std::size_t said = 0;  // its lines: an attempt's come after them
        std::string first;     // its first failure, "TEXT at FILE:LINE"
    };

    /**
     * @brief Whether a test's attempt failed: a failed check, or a return
     *        past its time limit; a skip is no failure.
     *
     * @param[in] _tally    the test's tally.
     * @param[in] _limit    its time limit in milliseconds; 0 for none.
     * @param[in] _mode     the run's time limit mode.
     * @param[in] _elapsed  the attempt's time in nanoseconds.
     * @return `true` when the attempt failed.
     */
    inline
    bool
    test_attempt_failed(
        const DTestRunTally& _tally,
        unsigned long        _limit,
        DTestTimeoutMode     _mode,
        uint64_t             _elapsed
    )
    {
        return ( (!_tally.skipped) &&
                 ( (_tally.failed.load(std::memory_order_relaxed) != 0) ||
                   ( (_limit != 0)                         &&
                     (_mode != DTestTimeoutMode::isolate)  &&
                     (_elapsed > static_cast<uint64_t>(_limit) *
                                 1000000u) ) ) );
    }

    /**
     * @brief Notes a hook that failed between a test's attempts: the retries
     *        end there, and its last attempt's failure stands.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally    the test's tally.
     * @param[in]     _scope    where it runs.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _what     "after_each" or "before_each".
     */
    inline
    void
    test_retry_hook_failed(
        DTestRunTally&        _tally,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        const char*           _what
    )
    {
        const std::string text = test_hook_text(_what,
                                                "block",
                                                _scope.block->name);

        // its after_each has run, and is not run again as the test ends
        _tally.after_each_done = true;

        // a failed after_each is a failed check of the test's; a failed
        // before_each, a note, as no attempt followed it
        if (std::strcmp(_what,
                        "after_each") == 0)
        {
            test_run_fail(_tally,
                          text.c_str(),
                          nullptr,
                          nullptr,
                          0);

            return;
        }

        _tally.say(text + " before attempt " +
                       std::to_string(_tally.attempts + 2u) +
                       ": the test's failure stands",
                   false);

        // with stop, the run ends
        if (run_hook_failure(_opts) == DTestHookFailure::stop)
        {
            _control.stopped = true;
        }

        return;
    }

    /**
     * @brief After a test's attempt, whether it runs again, as the C face's
     *        suite does (c/test_marks.h): a failure with retries left, not a
     *        skip, an expected failure, or a stopped run; then runs it.
     *
     * @warning Allocates.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in,out] _tally    the test's tally.
     * @param[in,out] _run      the test's run.
     * @param[in,out] _at       where it stood; its first failure is kept.
     * @param[in,out] _depth    its scope, ended and opened again.
     * @param[in,out] _leaks    its leak mark, taken again.
     * @param[in,out] _elapsed  the attempt's time in nanoseconds.
     * @return `true` when it ran again.
     *
     * Between a failed attempt and the next: the failed one's after_each,
     * its scope ended, its directory kept as a failure's, and the next one's
     * opened with a new leak mark, the next one's before_each; only then is
     * the test put back as it stood, the hook's own checks kept, so a hook
     * that fails leaves the last attempt's failure standing.
     */
    inline
    bool
    test_run_retry(
        const DTestSpec&      _test,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        unsigned long         _limit,
        DTestTimeoutMode      _mode,
        DTestRunTally&        _tally,
        DTestRun&             _run,
        DTestAttempt&         _at,
        std::size_t&          _depth,
        std::size_t&          _leaks,
        uint64_t&             _elapsed
    )
    {
        // a pass, a skip, an expected failure, no retry left, or a run that
        // has stopped
        if ( (!test_attempt_failed(_tally,
                                   _limit,
                                   _mode,
                                   _elapsed))         ||
             (_tally.xfail)                           ||
             (_tally.attempts >= run_retries(_opts))  ||
             (_control.stopped) )
        {
            return false;
        }

        // the first failure, for a flaky test's note
        if (_at.first.empty())
        {
            _at.first = (_tally.first.empty()) ? "its time limit"
                                               : _tally.first;
        }

        // the failed attempt's faults, then its after_each
        test_faults_close(_tally);

        if (!test_hook_held(_scope.block->after_each,
                            _tally))
        {
            test_retry_hook_failed(_tally,
                                   _scope,
                                   _opts,
                                   _control,
                                   "after_each");

            return false;
        }

        // its fixtures, its clock and its scope end, and the next one's
        // open, with every fake as new and a new leak mark
        d_test_fixtures_end(D_TEST_FIXTURE_TEST);
        d_test_clock_end();

        const char* const dir  = d_test_scope_close(
                                     _depth,
                                     true,
                                     static_cast<int>(run_keep_temp(_opts)));
        const std::string kept = (dir != nullptr) ? dir : "";

        d_test_fakes_reset_for_test();
        _leaks             = (run_leak_check(_opts)) ? d_test_leak_mark() : 0u;
        _control.leak_mark = _leaks;
        _depth             = d_test_scope_open();

        const std::string again_tags = test_tags(_scope.module->tags,
                                                 _scope.block->tags,
                                                 _test.tags);

        if (!test_clock_open(again_tags,
                             _opts))
        {
            test_run_fail(_tally,
                          D_INTERNAL_TEST_CLOCK_REFUSED,
                          nullptr,
                          nullptr,
                          0);
        }

        if (!test_faults_open(again_tags))
        {
            test_run_fail(_tally,
                          D_INTERNAL_TEST_FAULT_REFUSED,
                          nullptr,
                          nullptr,
                          0);
        }

        const std::size_t said   = _tally.said.size();
        const std::size_t checks = _tally.checks.load();
        const std::size_t failed = _tally.failed.load();

        // the next attempt's before_each
        if (!test_hook_held(_scope.block->before_each,
                            _tally))
        {
            test_retry_hook_failed(_tally,
                                   _scope,
                                   _opts,
                                   _control,
                                   "before_each");

            // the directory kept, named
            if (!kept.empty())
            {
                _tally.say("kept its temporary directory: " + kept,
                           false);
            }

            return false;
        }

        // the test as it stood before its first attempt, with what the hook
        // has said and checked
        _tally.said.erase(_tally.said.begin() +
                              static_cast<std::ptrdiff_t>(_at.said),
                          _tally.said.begin() +
                              static_cast<std::ptrdiff_t>(said));
        _tally.checks.store(_tally.checks.load() - checks);
        _tally.failed.store(_tally.failed.load() - failed);
        _tally.snapshots = 0;
        _tally.planned   = false;
        _tally.plan      = 0;
        _tally.first.clear();
        ++_tally.attempts;

        // the failed attempt's directory, named in a line the next retries
        // keep
        if (!kept.empty())
        {
            _tally.said.insert(_tally.said.begin() +
                                   static_cast<std::ptrdiff_t>(_at.said),
                               "attempt " +
                                   std::to_string(_tally.attempts) +
                                   " kept its temporary directory: " + kept);
            ++_at.said;
        }

        test_run_attempt(_test,
                         _scope,
                         _control,
                         _limit,
                         _mode,
                         _tally,
                         _run,
                         _elapsed);

        return true;
    }

    /**
     * @brief Settles a test that ran more than once, as the C face's suite
     *        does: one that passes at last is flaky, failed with a check of
     *        its own as the options' flaky_fails says, or passed with a note
     *        naming its first failure; one that failed each time says so in
     *        a note.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally    the test's tally.
     * @param[in]     _at       where it stood, and its first failure.
     * @param[in]     _opts     the options.
     * @param[in]     _limit    its time limit in milliseconds; 0 for none.
     * @param[in]     _mode     the run's time limit mode.
     * @param[in]     _elapsed  its last attempt's time in nanoseconds.
     */
    inline
    void
    test_run_settle_flaky(
        DTestRunTally&        _tally,
        const DTestAttempt&   _at,
        const DTestOptionSet& _opts,
        unsigned long         _limit,
        DTestTimeoutMode      _mode,
        uint64_t              _elapsed
    )
    {
        const std::string first = (_at.first.empty())
                                      ? std::string("its first attempt")
                                      : _at.first;

        // run once, or skipped
        if ( (_tally.attempts == 0) ||
             (_tally.skipped) )
        {
            return;
        }

        // failing still: each attempt failed
        if (test_attempt_failed(_tally,
                                _limit,
                                _mode,
                                _elapsed))
        {
            _tally.say("failed on each of its " +
                           std::to_string(_tally.attempts + 1u) +
                           " attempts; its first failure: " + first,
                       false);

            return;
        }

        const std::string text = "the test failed, then passed on attempt " +
                                 std::to_string(_tally.attempts + 1u) +
                                 " of " +
                                 std::to_string(run_retries(_opts) + 1u);

        _tally.outcome = D_TEST_OUTCOME_FLAKY;

        // a flaky test fails the run, when the options say
        if (run_flaky_fails(_opts))
        {
            test_run_fail(_tally,
                          text.c_str(),
                          (_at.first.empty()) ? nullptr : _at.first.c_str(),
                          nullptr,
                          0);

            return;
        }

        _tally.say("flaky: " + text + "; its first failure: " + first,
                   false);

        return;
    }

    /**
     * @brief Settles a failure in quarantine, as the C face's suite does
     *        (c/test_marks.h): told as skipped, "quarantined:" and its first
     *        failed check, its lines kept.
     *
     * @warning Allocates.
     *
     * @param[in,out] _tally  the test's tally.
     * @param[in]     _test   the test's row.
     * @param[in]     _scope  where it runs.
     * @param[in]     _opts   the options.
     * @param[in]     _tags   its tags, its block's and module's with them.
     */
    inline
    void
    test_run_quarantine(
        DTestRunTally&        _tally,
        const DTestSpec&      _test,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        const std::string&    _tags
    )
    {
        // no quarantine, a skip, a pass, or a test not in it
        if ( (run_quarantine(_opts).empty())                           ||
             (_tally.skipped)                                          ||
             ( (_tally.failed.load(std::memory_order_relaxed) == 0) &&
               (_tally.checks.load(std::memory_order_relaxed) != 0) )  ||
             (!test_selected(run_quarantine(_opts),
                             _scope.module->name,
                             _scope.block->name,
                             _test.name,
                             nullptr,
                             (_tags.empty()) ? nullptr : _tags.c_str())) )
        {
            return;
        }

        const std::string reason =
            "quarantined: " +
            ( (_tally.checks.load(std::memory_order_relaxed) == 0)
                  ? std::string("the test made no check")
              : (_tally.first.empty())
                  ? std::string("its time limit")
                  : _tally.first );

        _tally.outcome = D_TEST_OUTCOME_QUARANTINED;
        _tally.say("skipped: " + reason,
                   true,
                   reason);

        return;
    }

    /**
     * @brief Runs one test as a run runs it, as the C face's suite does.
     *
     * @warning Allocates.
     *
     * @param[in]     _test     the test's row.
     * @param[in]     _scope    where it runs.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _id       its node's id.
     * @return its run.
     *
     * Started (test_run_started), then for a test that ran its after_each,
     * and held to its limit once it returned; then settled and told how it
     * ended.
     */
    inline
    DTestRun
    test_run_one(
        const DTestSpec&      _test,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        std::size_t           _id
    )
    {
        DTestRun                 run{};
        DTestRunTally            tally{};
        dj_test_suite_event_node view = test_node_view(D_TEST_SUITE_NODE_TEST,
                                                       _id,
                                                       _test.name,
                                                       _test.descriptor,
                                                       _scope.module->name,
                                                       _scope.block->name);
        const std::string        tags = test_tags(_scope.module->tags,
                                                  _scope.block->tags,
                                                  _test.tags);
        uint64_t                 elapsed = 0;
        const unsigned long      limit   = (_test.timeout_ms != 0)
                                               ? _test.timeout_ms
                                               : run_timeout_ms(_opts);
        const DTestTimeoutMode   mode    = run_timeout_mode(_opts);

        run.timed     = show_timing(_opts);
        tally.control = &_control;
        tally.view    = &view;
        view.tags     = (tags.empty()) ? nullptr : tags.c_str();

        // every fake as new (c/test_fake.h); then the leak mark, then the
        // test's scope, before its hook, so what the hook sets, changes and
        // leaks is the test's (test_scope.h)
        d_test_fakes_reset_for_test();

        std::size_t leaks = (run_leak_check(_opts)) ? d_test_leak_mark() : 0u;
        std::size_t scope = d_test_scope_open();

        // its clock, where its tags ask, before its hook reads it
        // (c/test_clock.h), and its faults' scope (c/test_fault.h); the
        // process's, beside others in threads, fails it
        if (!test_clock_open(tags,
                             _opts))
        {
            test_run_fail(tally,
                          D_INTERNAL_TEST_CLOCK_REFUSED,
                          nullptr,
                          nullptr,
                          0);
        }

        if (!test_faults_open(tags))
        {
            test_run_fail(tally,
                          D_INTERNAL_TEST_FAULT_REFUSED,
                          nullptr,
                          nullptr,
                          0);
        }

        _control.leaking      = run_leak_check(_opts);
        _control.leak_mark    = leaks;
        _control.hook_failure = run_hook_failure(_opts);
        _control.mock_calls   = run_mock_calls(_opts);

        const bool        ran   = test_run_started(_test,
                                                   _scope,
                                                   _opts,
                                                   _control,
                                                   limit,
                                                   mode,
                                                   tally,
                                                   run,
                                                   view,
                                                   elapsed);

        // a paused run left it out
        if (!run.selected)
        {
            (void)d_test_faults_close(nullptr,
                                      nullptr);
            d_test_clock_end();
            (void)d_test_scope_close(scope,
                                     false,
                                     D_TEST_SUITE_KEEP_TEMP_NEVER);

            return run;
        }

        DTestAttempt at;
        bool         again = ran;

        // a failing test, run again while retries are left (c/test_marks.h)
        while (again)
        {
            again = test_run_retry(_test,
                                   _scope,
                                   _opts,
                                   _control,
                                   limit,
                                   mode,
                                   tally,
                                   run,
                                   at,
                                   scope,
                                   leaks,
                                   elapsed);
        }

        // a pass after a failure is flaky
        if (ran)
        {
            test_run_settle_flaky(tally,
                                  at,
                                  _opts,
                                  limit,
                                  mode,
                                  elapsed);
        }

        // its faults end with its body, so its after_each meets none, each
        // reported in a note (c/test_fault.h)
        test_faults_close(tally);

        // the block's after_each, for a test that ran, unless it ran between
        // the test's attempts and failed there; then its fixtures, before
        // its scope and leaks are judged (c/test_fixture.h)
        if ( (ran)                     &&
             (!tally.after_each_done)  &&
             (!test_hook_held(_scope.block->after_each,
                              tally)) )
        {
            const std::string text = test_hook_text("after_each",
                                                    "block",
                                                    _scope.block->name);

            test_run_fail(tally,
                          text.c_str(),
                          nullptr,
                          nullptr,
                          0);
        }

        d_test_fixtures_end(D_TEST_FIXTURE_TEST);
        d_test_clock_end();

        // a test that returned past its limit fails; isolation holds its own
        if ( (ran)                                &&
             (!tally.skipped)                     &&
             (limit != 0)                         &&
             (mode != DTestTimeoutMode::isolate)  &&
             (elapsed > static_cast<uint64_t>(limit) * 1000000u) )
        {
            char text[96] = {0};

            (void)std::snprintf(text,
                                sizeof(text),
                                "ran %lu ms, over its %lu ms limit",
                                static_cast<unsigned long>(elapsed /
                                                           1000000u),
                                limit);
            test_run_fail(tally,
                          text,
                          nullptr,
                          nullptr,
                          0);
        }

        // a test that ran as its marks say (c/test_marks.h), and one a
        // probe kept from running, unsupported (c/test_probe.h)
        if ( (ran) ||
             (tally.unsupported) )
        {
            test_run_settle(tally);
        }

        // its scope ends, the last change first; a directory kept is named
        const bool        failed = ( (!tally.skipped) &&
                                     (tally.failed.load() != 0) );
        const char* const kept   = d_test_scope_close(
                                       scope,
                                       failed,
                                       static_cast<int>(run_keep_temp(_opts)));

        // a kept directory, named in a note on the test
        if (kept != nullptr)
        {
            test_run_note(&tally,
                          (std::string("kept its temporary directory: ") +
                           kept).c_str());
        }

        // memory it leaked, judged once its cleanups have run
        if ( (ran) &&
             (run_leak_check(_opts)) )
        {
            test_run_leaks(tally,
                           leaks,
                           _control);
        }

        // a failure in quarantine is told as skipped, and fails nothing
        if (ran)
        {
            test_run_quarantine(tally,
                                _test,
                                _scope,
                                _opts,
                                tags);
        }

        test_run_take(run,
                      tally);
        test_run_told(run,
                      view,
                      elapsed,
                      _opts,
                      _control);

        return run;
    }

    /**
     * @brief Puts a failed teardown's line on the last test that ran before
     *        it, told as a failed check; a test that had passed fails now,
     *        and counts toward the run's stop.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the last test's run.
     * @param[in]     _view     its node, as it was told.
     * @param[in]     _text     the failed teardown's line.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     */
    inline
    void
    test_fail_after(
        DTestRun&                       _run,
        const dj_test_suite_event_node& _view,
        const std::string&              _text,
        const DTestOptionSet&           _opts,
        DTestRunControl&                _control
    )
    {
        const bool               passed = _run.passed();
        dj_test_suite_event_node view   = _view;

        ++_run.checks;
        ++_run.checks_failed;
        _run.said.push_back("FAIL " + _text);

        // a test that had passed fails now, with an 'F' of its own
        if (passed)
        {
            _run.status = DTestStatus::failed;
            ++_control.failures;

            if (_control.progress != nullptr)
            {
                d_test_progress_mark(_control.progress,
                                     'F',
                                     false);
            }

            // a stop on the first failure, or at the cap
            if ( (stop_on_failure(_opts)) ||
                 ( (max_failures(_opts) != 0) &&
                   (_control.failures >= max_failures(_opts)) ) )
            {
                _control.stopped = true;
            }
        }

        view.checks        = _run.checks;
        view.checks_failed = _run.checks_failed;

        dj_test_suite_event_check check{};

        check.node    = &view;
        check.text    = _text.c_str();
        check.message = nullptr;
        check.file    = nullptr;
        check.line    = 0;
        test_tell(_control,
                  D_TEST_EVENT_CHECK_FAILED,
                  &check);

        return;
    }

    // DTestLastRan
    //   struct: where the last test a teardown answers to is: its block and
    // place, and its node, as it was told.
    struct DTestLastRan
    {
        bool                     any;    // whether a test was reached
        std::size_t              block;  // its block's place
        std::size_t              test;   // its place in the block
        dj_test_suite_event_node view;   // its node, as told
    };

    /**
     * @brief Runs a module's or block's setup as it opens: not in a stopped
     *        run; a failure guards its tests, or with stop ends the run.
     *
     * @warning Allocates, when it fails.
     *
     * @param[in]     _setup    the setup, or an empty one.
     * @param[in]     _kind     "module" or "block".
     * @param[in]     _name     its module's or block's name.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[out]    _guard    the failure's line; left alone when it held.
     * @return `true` when its teardown is owed.
     */
    inline
    bool
    test_setup(
        const DTestHook&      _setup,
        const char*           _kind,
        const char*           _name,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        std::string&          _guard
    )
    {
        // a stopped run sets up nothing
        if (_control.stopped)
        {
            return false;
        }

        // it held: its teardown is owed
        if (test_hook_held(_setup))
        {
            return true;
        }

        // it failed: the run stops, or its tests are guarded
        if (run_hook_failure(_opts) == DTestHookFailure::stop)
        {
            _control.stopped = true;
        }
        else
        {
            _guard = test_hook_text("setup",
                                    _kind,
                                    _name);
        }

        return false;
    }

    /**
     * @brief Marks which of a module's tests the options' filter, and a
     *        rerun, select.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run     the module's run, sized here.
     * @param[in]     _module  the module.
     * @param[in]     _opts    the options.
     * @param[in]     _rerun   a rerun's state, or `nullptr`.
     * @return `true` when any test is selected.
     */
    inline
    bool
    test_select(
        DModuleRun&           _run,
        const DModuleSpec&    _module,
        const DTestOptionSet& _opts,
        const dj_test_state*  _rerun
    )
    {
        bool        any = false;
        std::size_t bi  = 0;

        // each block's tests
        for (bi = 0; bi < _module.blocks.size(); ++bi)
        {
            const DBlockSpec& b  = _module.blocks[bi];
            std::size_t       ti = 0;

            _run.blocks[bi].resize(b.tests.size());

            // each test, by its path
            for (ti = 0; ti < b.tests.size(); ++ti)
            {
                const std::string tags = test_tags(_module.tags,
                                                   b.tags,
                                                   b.tests[ti].tags);

                _run.blocks[bi][ti].selected = test_selected(run_filter(_opts),
                                                             _module.name,
                                                             b.name,
                                                             b.tests[ti].name,
                                                             _rerun,
                                                             tags.c_str());
                any = ( (any) ||
                        (_run.blocks[bi][ti].selected) );
            }
        }

        return any;
    }

    /**
     * @brief Whether a test's tags, its block's and module's with them, hold
     *        the focus tag (c/test_suite.h, 3.17).
     *
     * @param[in] _tags  the tags.
     * @return `true` when they do.
     */
    inline
    bool
    test_focused(
        const std::string& _tags
    )
    {
        return d_test_has_tag(_tags.c_str(),
                              D_TEST_SUITE_FOCUS_TAG,
                              sizeof(D_TEST_SUITE_FOCUS_TAG) - 1u);
    }

    /**
     * @brief How many of the tests a run picks are tagged focus, by its
     *        filter and a rerun, as the C face counts them.
     *
     * @warning Allocates.
     *
     * @param[in] _modules  the run's modules.
     * @param[in] _opts     the options.
     * @param[in] _rerun    a rerun's state, or `nullptr`.
     * @return how many.
     */
    inline
    std::size_t
    test_focus_count(
        const std::vector<const DModuleSpec*>& _modules,
        const DTestOptionSet&                  _opts,
        const dj_test_state*                   _rerun
    )
    {
        std::size_t found = 0;

        // each module's blocks' tests
        for (const DModuleSpec* const module : _modules)
        {
            for (const DBlockSpec& block : module->blocks)
            {
                for (const DTestSpec& test : block.tests)
                {
                    const std::string tags = test_tags(module->tags,
                                                       block.tags,
                                                       test.tags);

                    found += ( (test_focused(tags)) &&
                               (test_selected(run_filter(_opts),
                                              module->name,
                                              block.name,
                                              test.name,
                                              _rerun,
                                              tags.c_str())) ) ? 1u : 0u;
                }
            }
        }

        return found;
    }

    /**
     * @brief Leaves out of a focused run's module the selected tests focus
     *        does not tag, and counts them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the module's run, its tests selected.
     * @param[in]     _module   the module.
     * @param[in,out] _control  the run's control.
     * @return `true` when any test is still selected.
     */
    inline
    bool
    test_focus(
        DModuleRun&        _run,
        const DModuleSpec& _module,
        DTestRunControl&   _control
    )
    {
        bool        any = false;
        std::size_t bi  = 0;

        // each block's tests
        for (bi = 0; bi < _module.blocks.size(); ++bi)
        {
            const DBlockSpec& b  = _module.blocks[bi];
            std::size_t       ti = 0;

            for (ti = 0; ti < b.tests.size(); ++ti)
            {
                DTestRun& run = _run.blocks[bi][ti];

                // a test focus does not tag, in a focused run
                if ( (run.selected)    &&
                     (_control.focus)  &&
                     (!test_focused(test_tags(_module.tags,
                                              b.tags,
                                              b.tests[ti].tags))) )
                {
                    run.selected = false;
                    ++_control.unfocused;
                }

                any = ( (any) ||
                        (run.selected) );
            }
        }

        return any;
    }

    /**
     * @brief A test's path, module/block/test.
     *
     * @warning Allocates.
     *
     * @param[in] _module  the module.
     * @param[in] _block   the block.
     * @param[in] _test    the test.
     * @return the path.
     */
    inline
    std::string
    test_path_of(
        const DModuleSpec& _module,
        const DBlockSpec&  _block,
        const DTestSpec&   _test
    )
    {
        return std::string((_module.name != nullptr) ? _module.name : "") +
               "/" + ((_block.name != nullptr) ? _block.name : "") + "/" +
               ((_test.name != nullptr) ? _test.name : "");
    }

    /**
     * @brief Readies a run's shard, as the C face readies one (c/test_suite.h,
     *        3.18): its options' shard, or Bazel's; by order or by time,
     *        planned over the tests the run picks, by its filter, a rerun and
     *        focus, in the order they are written.
     *
     * @warning Allocates: the caller frees the shard (d_test_shard_free).
     *
     * @param[out] _shard    receives the shard, or `nullptr` for the whole
     *                       run.
     * @param[in]  _modules  the specs, as written.
     * @param[in]  _opts     the options.
     * @param[in]  _rerun    a rerun's state, or `nullptr`.
     * @param[in]  _focus    whether the run is focused.
     * @param[in]  _state    the state's times, for a shard by time, or
     *                       `nullptr`.
     * @return `false` when the shard was refused, which is said, or memory
     *         ran out: the run ends with an error.
     */
    inline
    bool
    test_shard_plan(
        dj_test_shard*&                        _shard,
        const std::vector<const DModuleSpec*>& _modules,
        const DTestOptionSet&                  _opts,
        const dj_test_state*                   _rerun,
        bool                                   _focus,
        const dj_test_state*                   _state
    )
    {
        dj_test_suite_options c{};
        bool                  kept = true;

        d_test_suite_options_init(&c);
        c.shard     = (run_shard(_opts).empty()) ? nullptr
                                                 : run_shard(_opts).c_str();
        c.shard_by  = run_shard_by(_opts);
        c.shard_env = run_shard_env(_opts);

        // refused, or the whole run
        if (d_test_shard_begin(&_shard,
                               &c) != 0)
        {
            return false;
        }

        if (_shard == nullptr)
        {
            return true;
        }

        // each test the run picks, as written
        for (const DModuleSpec* const module : _modules)
        {
            for (const DBlockSpec& block : module->blocks)
            {
                for (const DTestSpec& test : block.tests)
                {
                    const std::string tags = test_tags(module->tags,
                                                       block.tags,
                                                       test.tags);

                    if ( (test_selected(run_filter(_opts),
                                        module->name,
                                        block.name,
                                        test.name,
                                        _rerun,
                                        tags.c_str())) &&
                         ( (!_focus) ||
                           (test_focused(tags)) ) )
                    {
                        kept = ( (kept) &&
                                 (d_test_shard_add(_shard,
                                                   test_path_of(*module,
                                                                block,
                                                                test)
                                                       .c_str())) );
                    }
                }
            }
        }

        return ( (kept) &&
                 (d_test_shard_plan(_shard,
                                    _state)) );
    }

    /**
     * @brief Leaves out of a shard's module the selected tests the other
     *        shards take, and counts them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the module's run, its tests picked.
     * @param[in]     _module   the module.
     * @param[in,out] _control  the run's control: its shard, and the tests
     *                          left to the other shards.
     * @return `true` when any test is still selected.
     */
    inline
    bool
    test_shard(
        DModuleRun&        _run,
        const DModuleSpec& _module,
        DTestRunControl&   _control
    )
    {
        bool        any = false;
        std::size_t bi  = 0;

        // each block's tests
        for (bi = 0; bi < _module.blocks.size(); ++bi)
        {
            const DBlockSpec& b  = _module.blocks[bi];
            std::size_t       ti = 0;

            for (ti = 0; ti < b.tests.size(); ++ti)
            {
                DTestRun& run = _run.blocks[bi][ti];

                // a test another shard takes
                if ( (run.selected)               &&
                     (_control.shard != nullptr)  &&
                     (!d_test_shard_takes(_control.shard,
                                          test_path_of(_module,
                                                       b,
                                                       b.tests[ti])
                                              .c_str())) )
                {
                    run.selected = false;
                    ++_control.other_shards;
                }

                any = ( (any) ||
                        (run.selected) );
            }
        }

        return any;
    }

    /**
     * @brief Marks which of a module's tests a run picks: those its filter
     *        and a rerun select (test_select), and of them, in a focused run,
     *        those focus tags (test_focus).
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the module's run, sized here.
     * @param[in]     _module   the module.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control: its rerun, focus and the
     *                          tests focus left out.
     * @return `true` when any test is picked.
     */
    inline
    bool
    test_picked(
        DModuleRun&           _run,
        const DModuleSpec&    _module,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control
    )
    {
        return ( (test_select(_run,
                              _module,
                              _opts,
                              _control.rerun))  &&
                 (test_focus(_run,
                             _module,
                             _control))         &&
                 (test_shard(_run,
                             _module,
                             _control)) );
    }

    /**
     * @brief Runs a block's selected tests in order, keeping the last that
     *        was reached, for the teardowns.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run          the module's run.
     * @param[in]     _bi           the block's place.
     * @param[in]     _module       the module.
     * @param[in]     _scope        where the block's tests run.
     * @param[in]     _opts         the options.
     * @param[in,out] _control      the run's control.
     * @param[in,out] _block_last   the block's last test reached.
     * @param[in,out] _module_last  the module's last test reached.
     */
    inline
    void
    test_run_block_tests(
        DModuleRun&           _run,
        std::size_t           _bi,
        const DModuleSpec&    _module,
        const DTestScope&     _scope,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        DTestLastRan&         _block_last,
        DTestLastRan&         _module_last
    )
    {
        const DBlockSpec& b  = _module.blocks[_bi];
        std::size_t       ti = 0;

        // each test the filter selected
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            // a test the filter left out
            if (!_run.blocks[_bi][ti].selected)
            {
                continue;
            }

            const std::size_t id = _control.next_id++;

            _run.blocks[_bi][ti] = test_run_one(b.tests[ti],
                                                _scope,
                                                _opts,
                                                _control,
                                                id);

            // the last test a teardown answers to: one that was reached
            const DTestRun& one = _run.blocks[_bi][ti];

            if ( (one.selected) &&
                 (!one.not_run) )
            {
                DTestLastRan last = {};

                last.any     = true;
                last.block   = _bi;
                last.test    = ti;
                last.view    = test_node_view(D_TEST_SUITE_NODE_TEST,
                                              id,
                                              b.tests[ti].name,
                                              b.tests[ti].descriptor,
                                              _module.name,
                                              b.name);
                _block_last  = last;
                _module_last = last;
            }
        }

        return;
    }

    /**
     * @brief Opens a block, runs its selected tests and closes it: its setup
     *        and teardown around them, its start and end told.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run           the module's run.
     * @param[in]     _bi            the block's place.
     * @param[in]     _module        the module.
     * @param[in]     _module_guard  the module's failed setup's line, or
     *                               empty.
     * @param[in]     _opts          the options.
     * @param[in,out] _control       the run's control.
     * @param[in,out] _module_last   the module's last test reached.
     */
    inline
    void
    test_run_block(
        DModuleRun&           _run,
        std::size_t           _bi,
        const DModuleSpec&    _module,
        const std::string&    _module_guard,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        DTestLastRan&         _module_last
    )
    {
        const DBlockSpec&        b          = _module.blocks[_bi];
        const std::size_t        block_id   = _control.next_id++;
        dj_test_suite_event_node block_view =
            test_node_view(D_TEST_SUITE_NODE_BLOCK,
                           block_id,
                           b.name,
                           b.descriptor,
                           _module.name,
                           b.name);
        DTestLastRan             block_last = {};
        DTestScope               scope{};
        bool                     block_owed = false;

        scope.module = &_module;
        scope.block  = &b;

        test_tell(_control,
                  D_TEST_EVENT_MODULE_START,
                  &block_view);

        // a block in a module whose setup failed runs nothing of its own
        if (!_module_guard.empty())
        {
            scope.guard = _module_guard;
        }
        else
        {
            block_owed = test_setup(b.setup,
                                    "block",
                                    b.name,
                                    _opts,
                                    _control,
                                    scope.guard);
        }

        test_run_block_tests(_run,
                             _bi,
                             _module,
                             scope,
                             _opts,
                             _control,
                             block_last,
                             _module_last);

        // its fixtures, then its teardown, when its setup ran and held and a
        // test of it ended
        d_test_fixtures_end(D_TEST_FIXTURE_BLOCK);

        if ( (block_owed)      &&
             (block_last.any)  &&
             (!test_hook_held(b.teardown)) )
        {
            test_fail_after(_run.blocks[block_last.block][block_last.test],
                            block_last.view,
                            test_hook_text("teardown",
                                           "block",
                                           b.name),
                            _opts,
                            _control);
        }

        test_tell(_control,
                  D_TEST_EVENT_MODULE_END,
                  &block_view);

        return;
    }

    // DTestTypeNames
    //   class: how a typed test's cases are named (c/test_each.h), set for a
    // run's length, its lists and shard plans included, and given back as it
    // ends.
    class DTestTypeNames
    {
    public:
        /**
         * @brief Sets the calling thread's, keeping the one it replaced.
         *
         * @param[in] _named  `true` for their types' names.
         */
        explicit
        DTestTypeNames(
            bool _named
        )
            : m_was(d_test_each_set_type_names(_named))
        {
        }

        DTestTypeNames(
            const DTestTypeNames& _other
        ) = delete;

        DTestTypeNames& operator=(
            const DTestTypeNames& _other
        ) = delete;

        /**
         * @brief Gives back the one it replaced.
         */
        ~DTestTypeNames()
        {
            (void)d_test_each_set_type_names(m_was);
        }

    private:
        bool m_was;  // the setting it replaced
    };

    // DTestRunSettings
    //   class: what a run sets for its length and gives back as it ends: the
    // update mode, the arrays-equal check's count and the debugger stop of the
    // checks made with no suite, as its tests make them, how a typed test's
    // cases are named (c/test_each.h), how its tests make their clocks
    // (c/test_clock.h), and the run's scope (test_scope.h), which a setup's
    // changes last for.
    class DTestRunSettings
    {
    public:
        /**
         * @brief Sets the run's, keeping what each replaced, and opens the
         *        run's scope.
         *
         * @param[in] _opts  the options.
         */
        explicit
        DTestRunSettings(
            const DTestOptionSet& _opts
        )
            : m_update(d_test_suite_set_update_default(run_update(_opts))),
              m_diffs(
                  d_test_suite_set_array_diffs_default(run_array_diffs(_opts))),
              m_width(
                  d_test_suite_set_value_width_default(run_value_width(_opts))),
              m_break(d_test_suite_set_break_default(
                  static_cast<int>(run_break(_opts)))),
              m_keep(static_cast<int>(run_keep_temp(_opts))),
              m_scope(d_test_scope_open()),
              m_snapshot(d_test_suite_snapshot_default()),
              m_snapshot_path(d_test_suite_snapshot_path_default()),
              m_snapshot_redact(d_test_suite_snapshot_redact_default()),
              m_type_names(d_test_each_set_type_names(run_type_names(_opts))),
              m_clock(test_clock_configured(_opts)),
              m_transcript_shell(d_test_suite_set_transcript_shell_default(
                  run_transcript_shell(_opts).c_str()))
        {
            d_test_suite_set_snapshot_default(
                run_snapshot(_opts),
                (run_snapshot_path(_opts).empty())
                    ? nullptr
                    : run_snapshot_path(_opts).c_str(),
                run_snapshot_redact(_opts).c_str());
        }

        DTestRunSettings(
            const DTestRunSettings& _other
        ) = delete;

        DTestRunSettings& operator=(
            const DTestRunSettings& _other
        ) = delete;

        /**
         * @brief Closes the run's scope and gives back what each replaced.
         */
        ~DTestRunSettings()
        {
            (void)d_test_scope_close(m_scope,
                                     false,
                                     m_keep);
            (void)d_test_suite_set_break_default(m_break);
            (void)d_test_suite_set_value_width_default(m_width);
            (void)d_test_suite_set_array_diffs_default(m_diffs);
            (void)d_test_suite_set_update_default(m_update);
            d_test_suite_set_snapshot_default(m_snapshot,
                                              m_snapshot_path,
                                              m_snapshot_redact);
            (void)d_test_each_set_type_names(m_type_names);
            d_test_clock_configure(&m_clock,
                                   nullptr);
            (void)d_test_suite_set_transcript_shell_default(
                m_transcript_shell);
        }

    private:
        bool        m_update;  // the update mode it replaced
        std::size_t m_diffs;   // the count it replaced
        std::size_t m_width;   // the value width it replaced
        int         m_break;   // the debugger stop it replaced
        int         m_keep;    // the run's keep_temp
        std::size_t m_scope;   // the run's scope's depth
        int         m_snapshot;         // the snapshot mode it replaced
        const char* m_snapshot_path;    // the template it replaced
        const char* m_snapshot_redact;  // the rules it replaced
        bool        m_type_names;       // the type names it replaced
        dj_test_clock_settings m_clock;  // the clock's settings it replaced
        const char* m_transcript_shell;  // a transcript's shell it replaced
    };

#if D_INTERNAL_TEST_JOBS_ANY
    // worker processes are fork's, or the program run again (always so on
    // Windows); POSIX's calls sit in branches of their own, which say so
    // again where check_crt_calls reads it; worker threads are
    // std::thread's, on every system

    // 4.6.4  A jobs run's messages
    //--------------------------------------------------------------------------
    /**
     * @brief Appends a text that may be absent: whether it is there, then
     *        the text.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out   the message.
     * @param[in]     _text  the text, or `nullptr`.
     */
    inline
    void
    test_job_put_maybe(
        std::string& _out,
        const char*  _text
    )
    {
        test_child_put(_out,
                       (_text != nullptr) ? 1u : 0u);
        test_child_put_text(_out,
                            (_text != nullptr) ? std::string(_text)
                                               : std::string());

        return;
    }

    /**
     * @brief Appends a double's bits.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out    the message.
     * @param[in]     _value  the number.
     */
    inline
    void
    test_job_put_double(
        std::string& _out,
        double       _value
    )
    {
        uint64_t bits = 0;

        D_STATIC_ASSERT(sizeof(bits) == sizeof(_value),
                        "a double is eight bytes");
        std::memcpy(&bits,
                    &_value,
                    sizeof(bits));
        test_child_put(_out,
                       bits);

        return;
    }

    /**
     * @brief Appends a node, as an event tells it.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out   the message.
     * @param[in]     _node  the node.
     */
    inline
    void
    test_job_put_node(
        std::string&                    _out,
        const dj_test_suite_event_node& _node
    )
    {
        test_child_put(_out,
                       static_cast<uint64_t>(
                           static_cast<int64_t>(_node.kind)));
        test_child_put(_out,
                       static_cast<uint64_t>(_node.id));
        test_job_put_maybe(_out,
                           _node.name);
        test_job_put_maybe(_out,
                           _node.descriptor);
        test_job_put_maybe(_out,
                           _node.module);
        test_job_put_maybe(_out,
                           _node.block);
        test_child_put(_out,
                       static_cast<uint64_t>(_node.checks));
        test_child_put(_out,
                       static_cast<uint64_t>(_node.checks_failed));
        test_child_put(_out,
                       (_node.skipped) ? 1u : 0u);
        test_job_put_maybe(_out,
                           _node.skip_reason);
        test_job_put_double(_out,
                            _node.elapsed_ns);
        test_child_put(_out,
                       (_node.not_run) ? 1u : 0u);
        test_child_put(_out,
                       static_cast<uint64_t>(
                           static_cast<int64_t>(_node.outcome)));
        test_job_put_maybe(_out,
                           _node.tags);
        test_child_put(_out,
                       static_cast<uint64_t>(_node.attempts));

        return;
    }

    /**
     * @brief Records an event a worker's test told, to be told again in the
     *        parent: a node's, or a failed check's with its node and values.
     *
     * @param[in] _context  the record, a std::string.
     * @param[in] _payload  the event.
     * @return D_TEST_VERDICT_PASS.
     */
    inline
    int
    test_job_record(
        void*                        _context,
        const dj_test_event_payload* _payload
    )
    {
        std::string& out = *static_cast<std::string*>(_context);

        // a failed check: its node, its texts, its line and its values
        if (_payload->kind == D_TEST_EVENT_CHECK_FAILED)
        {
            const dj_test_suite_event_check* const check =
                static_cast<const dj_test_suite_event_check*>(
                    _payload->context);

            if ( (check == nullptr) ||
                 (check->node == nullptr) )
            {
                return D_TEST_VERDICT_PASS;
            }

            test_child_put(out,
                           static_cast<uint64_t>(_payload->kind));
            test_job_put_node(out,
                              *check->node);
            test_job_put_maybe(out,
                               check->text);
            test_job_put_maybe(out,
                               check->message);
            test_job_put_maybe(out,
                               check->file);
            test_child_put(out,
                           static_cast<uint64_t>(
                               static_cast<int64_t>(check->line)));
            test_child_put(out,
                           (check->values != nullptr) ? 1u : 0u);

            if (check->values != nullptr)
            {
                test_child_put(out,
                               static_cast<uint64_t>(
                                   static_cast<int64_t>(check->values->op)));
                test_child_put(out,
                               static_cast<uint64_t>(
                                   static_cast<int64_t>(
                                       check->values->kind)));
                test_job_put_maybe(out,
                                   check->values->left_text);
                test_job_put_maybe(out,
                                   check->values->right_text);
                test_job_put_maybe(out,
                                   check->values->left);
                test_job_put_maybe(out,
                                   check->values->right);
            }

            return D_TEST_VERDICT_PASS;
        }

        // a node's event
        if (_payload->context != nullptr)
        {
            test_child_put(out,
                           static_cast<uint64_t>(_payload->kind));
            test_job_put_node(out,
                              *static_cast<const dj_test_suite_event_node*>(
                                  _payload->context));
        }

        return D_TEST_VERDICT_PASS;
    }

    // DTestJobText
    //   struct: a text a message held, and whether it was there.
    struct DTestJobText
    {
        bool        there = false;
        std::string text;

        const char* get() const
        {
            return (there) ? text.c_str() : nullptr;
        }
    };

    // DTestJobNode
    //   struct: a node read back from a message, owning its texts.
    struct DTestJobNode
    {
        dj_test_suite_event_node node{};
        DTestJobText             name;
        DTestJobText             descriptor;
        DTestJobText             module;
        DTestJobText             block;
        DTestJobText             skip_reason;
        DTestJobText             tags;

        /**
         * @brief Points the node at the texts it owns.
         */
        void bind()
        {
            node.name        = (name.there) ? name.text.c_str() : "";
            node.descriptor  = descriptor.get();
            node.module      = module.get();
            node.block       = block.get();
            node.skip_reason = skip_reason.get();
            node.tags        = tags.get();

            return;
        }
    };

    // DTestJobReader
    //   struct: a message read in order; once a read comes short, every
    // read after it does too, so a message is judged whole once, at its end.
    struct DTestJobReader
    {
        const std::string& in;          // the message
        std::size_t        at;          // where the next read starts
        bool               ok;          // whether every read so far held

        /**
         * @brief Reads a number.
         *
         * @return the number; 0 once a read came short.
         */
        uint64_t number()
        {
            uint64_t value = 0;

            ok = ( (ok) &&
                   (test_child_get(in,
                                   at,
                                   value)) );

            return value;
        }

        /**
         * @brief Reads a signed number.
         *
         * @return the number.
         */
        int whole()
        {
            return static_cast<int>(static_cast<int64_t>(number()));
        }

        /**
         * @brief Reads a double's bits.
         *
         * @return the number.
         */
        double real()
        {
            const uint64_t bits  = number();
            double         value = 0.0;

            std::memcpy(&value,
                        &bits,
                        sizeof(value));

            return value;
        }

        /**
         * @brief Reads a text.
         *
         * @warning Allocates.
         *
         * @param[out] _text  the text.
         */
        void text(
            std::string& _text
        )
        {
            ok = ( (ok) &&
                   (test_child_get_text(in,
                                        at,
                                        _text)) );

            return;
        }

        /**
         * @brief Reads a text that may be absent.
         *
         * @warning Allocates.
         *
         * @param[out] _text  the text.
         */
        void maybe(
            DTestJobText& _text
        )
        {
            _text.there = (number() != 0u);
            text(_text.text);

            return;
        }

        /**
         * @brief Reads a node test_job_put_node wrote, its texts bound.
         *
         * @warning Allocates.
         *
         * @param[out] _node  the node.
         */
        void node(
            DTestJobNode& _node
        )
        {
            _node.node.kind = whole();
            _node.node.id   = static_cast<std::size_t>(number());
            maybe(_node.name);
            maybe(_node.descriptor);
            maybe(_node.module);
            maybe(_node.block);
            _node.node.checks        = static_cast<std::size_t>(number());
            _node.node.checks_failed = static_cast<std::size_t>(number());
            _node.node.skipped       = (number() != 0u);
            maybe(_node.skip_reason);
            _node.node.elapsed_ns = real();
            _node.node.not_run    = (number() != 0u);
            _node.node.outcome    = whole();
            maybe(_node.tags);
            _node.node.attempts = static_cast<std::size_t>(number());
            _node.bind();

            return;
        }
    };

    /**
     * @brief Tells the parent's listeners again what a worker's test told,
     *        in the order it told it.
     *
     * @warning Allocates.
     *
     * @param[in]     _events   the events, encoded.
     * @param[in,out] _control  the parent's control.
     * @return `false` when the record came cut short.
     */
    inline
    bool
    test_job_tell_events(
        const std::string&     _events,
        const DTestRunControl& _control
    )
    {
        DTestJobReader read{_events, 0, true};

        // each event, read whole before it is told
        while ( (read.ok) &&
                (read.at < _events.size()) )
        {
            const uint64_t kind = read.number();
            DTestJobNode   node;

            read.node(node);

            // a node's event
            if ( (read.ok) &&
                 (kind != static_cast<uint64_t>(D_TEST_EVENT_CHECK_FAILED)) )
            {
                test_tell(_control,
                          static_cast<int>(kind),
                          &node.node);

                continue;
            }

            // a failed check, with its values when it kept them
            DTestJobText              text;
            DTestJobText              message;
            DTestJobText              file;
            DTestJobText              sides[4];
            dj_test_suite_event_check check{};
            dj_test_check_values      values{};

            read.maybe(text);
            read.maybe(message);
            read.maybe(file);
            check.line = read.whole();

            const bool kept = (read.number() != 0u);

            if (kept)
            {
                values.op   = read.whole();
                values.kind = read.whole();
                read.maybe(sides[0]);
                read.maybe(sides[1]);
                read.maybe(sides[2]);
                read.maybe(sides[3]);
                values.left_text  = sides[0].get();
                values.right_text = sides[1].get();
                values.left       = sides[2].get();
                values.right      = sides[3].get();
            }

            if (!read.ok)
            {
                break;
            }

            check.node    = &node.node;
            check.text    = (text.there) ? text.text.c_str() : "";
            check.message = message.get();
            check.file    = file.get();
            check.values  = (kept) ? &values : nullptr;
            test_tell(_control,
                      D_TEST_EVENT_CHECK_FAILED,
                      &check);
        }

        return read.ok;
    }

    /**
     * @brief Appends a test's run.
     *
     * @warning Allocates.
     *
     * @param[in,out] _out  the message.
     * @param[in]     _run  the run.
     */
    inline
    void
    test_job_put_run(
        std::string&    _out,
        const DTestRun& _run
    )
    {
        std::size_t i = 0;

        test_child_put(_out,
                       static_cast<uint64_t>(_run.status));
        test_child_put(_out,
                       static_cast<uint64_t>(_run.checks));
        test_child_put(_out,
                       static_cast<uint64_t>(_run.checks_failed));
        test_child_put(_out,
                       static_cast<uint64_t>(_run.said.size()));

        for (i = 0; i < _run.said.size(); ++i)
        {
            test_child_put_text(_out,
                                _run.said[i]);
        }

        test_child_put(_out,
                       (_run.timed) ? 1u : 0u);
        test_job_put_double(_out,
                            _run.elapsed_ns);
        test_child_put(_out,
                       (_run.not_run) ? 1u : 0u);
        test_child_put(_out,
                       (_run.selected) ? 1u : 0u);
        test_child_put(_out,
                       static_cast<uint64_t>(_run.checks_updated));
        test_child_put_text(_out,
                            _run.skip_reason);
        test_child_put(_out,
                       static_cast<uint64_t>(
                           static_cast<int64_t>(_run.outcome)));
        test_child_put(_out,
                       static_cast<uint64_t>(_run.attempts));

        return;
    }

    /**
     * @brief Reads a run test_job_put_run wrote.
     *
     * @warning Allocates.
     *
     * @param[in,out] _read  the message.
     * @param[out]    _run   the run.
     */
    inline
    void
    test_job_get_run(
        DTestJobReader& _read,
        DTestRun&       _run
    )
    {
        _run.status        = static_cast<DTestStatus>(_read.number());
        _run.checks        = static_cast<std::size_t>(_read.number());
        _run.checks_failed = static_cast<std::size_t>(_read.number());
        _run.said.clear();

        const uint64_t said = _read.number();
        uint64_t       i    = 0;

        // what it said, a line at a time
        for (i = 0; ( (_read.ok) && (i < said) ); ++i)
        {
            std::string line{};

            _read.text(line);
            _run.said.push_back(static_cast<std::string&&>(line));
        }

        _run.timed          = (_read.number() != 0u);
        _run.elapsed_ns     = _read.real();
        _run.not_run        = (_read.number() != 0u);
        _run.selected       = (_read.number() != 0u);
        _run.checks_updated = static_cast<std::size_t>(_read.number());
        _read.text(_run.skip_reason);
        _run.outcome  = _read.whole();
        _run.attempts = static_cast<std::size_t>(_read.number());

        return;
    }

    // 4.6.5  A worker
    //--------------------------------------------------------------------------
    // DTestJobWorker
    //   struct: a worker's place in its module: the block it is in, its
    // hooks' state, and the last test it ran there and in the module.
    struct DTestJobWorker
    {
        const DModuleSpec*         module      = nullptr;
        std::vector<DTestJobTask>* tasks       = nullptr;
        const DTestOptionSet*      opts        = nullptr;
        DTestRunControl*           control     = nullptr;
        std::string*               events      = nullptr;  // the record
        DTestJobLine               out{};                   // to the parent
        bool                       module_open = false;
        bool                       module_owed = false;
        std::string                module_guard;
        std::size_t                block       = D_INTERNAL_TEST_JOB_NONE;
        DTestScope                 scope{};
        bool                       block_owed  = false;
        DTestLastRan               block_last  = {};
        DTestLastRan               module_last = {};
        std::size_t                last        = D_INTERNAL_TEST_JOB_NONE;
    };

    /**
     * @brief A worker leaves its block, and at its end its module too: their
     *        fixtures end and their teardowns run, a failure put on the last
     *        test it ran there, which goes to the parent again with what was
     *        told of it.
     *
     * @warning Allocates.
     *
     * @param[in,out] _w      the worker.
     * @param[in]     _whole  whether it leaves the module too.
     */
    inline
    void
    test_job_leave(
        DTestJobWorker& _w,
        bool            _whole
    )
    {
        const DBlockSpec& b    = _w.module->blocks[_w.block];
        DTestRun&         last = (*_w.tasks)[_w.last].run;

        _w.events->clear();
        d_test_fixtures_end(D_TEST_FIXTURE_BLOCK);

        if ( (_w.block_owed)      &&
             (_w.block_last.any)  &&
             (!test_hook_held(b.teardown)) )
        {
            test_fail_after(last,
                            _w.block_last.view,
                            test_hook_text("teardown",
                                           "block",
                                           b.name),
                            *_w.opts,
                            *_w.control);
        }

        if (_whole)
        {
            d_test_fixtures_end(D_TEST_FIXTURE_MODULE);

            if ( (_w.module_owed)      &&
                 (_w.module_last.any)  &&
                 (!test_hook_held(_w.module->teardown)) )
            {
                test_fail_after(last,
                                _w.module_last.view,
                                test_hook_text("teardown",
                                               "module",
                                               _w.module->name),
                                *_w.opts,
                                *_w.control);
            }
        }

        std::string out{};

        test_job_put_run(out,
                         last);
        test_child_put_text(out,
                            *_w.events);
        (void)test_job_send(_w.out,
                            DTestJobKind::late,
                            _w.last,
                            out);
        _w.block = D_INTERNAL_TEST_JOB_NONE;

        return;
    }

    /**
     * @brief A worker runs one task: its module's setup the first time, its
     *        block's as it enters it, then the test as a run one at a time
     *        runs it, and sends the parent its run and what it told.
     *
     * @warning Allocates.
     *
     * @param[in,out] _w     the worker.
     * @param[in]     _task  the task.
     */
    inline
    void
    test_job_run(
        DTestJobWorker& _w,
        std::size_t     _task
    )
    {
        DTestJobTask&     task = (*_w.tasks)[_task];
        const DBlockSpec& b    = _w.module->blocks[task.block];

        _w.events->clear();

        // the module's setup, before its first test here
        if (!_w.module_open)
        {
            _w.module_open = true;
            _w.module_owed = test_setup(_w.module->setup,
                                        "module",
                                        _w.module->name,
                                        *_w.opts,
                                        *_w.control,
                                        _w.module_guard);
        }

        // the block's, as the worker enters it
        if (_w.block != task.block)
        {
            _w.block        = task.block;
            _w.block_last   = DTestLastRan{};
            _w.scope.module = _w.module;
            _w.scope.block  = &b;
            _w.scope.guard  = _w.module_guard;
            _w.block_owed   = (_w.module_guard.empty())
                                  ? test_setup(b.setup,
                                               "block",
                                               b.name,
                                               *_w.opts,
                                               *_w.control,
                                               _w.scope.guard)
                                  : false;
        }

        _w.control->jobs_task = _task;
        task.run              = test_run_one(b.tests[task.test],
                                             _w.scope,
                                             *_w.opts,
                                             *_w.control,
                                             task.id);

        // the last test a teardown answers to: one that was reached
        if ( (task.run.selected) &&
             (!task.run.not_run) )
        {
            DTestLastRan last = {};

            last.any       = true;
            last.block     = task.block;
            last.test      = task.test;
            last.view      = test_node_view(D_TEST_SUITE_NODE_TEST,
                                            task.id,
                                            b.tests[task.test].name,
                                            b.tests[task.test].descriptor,
                                            _w.module->name,
                                            b.name);
            _w.block_last  = last;
            _w.module_last = last;
        }

        _w.last = _task;

        std::string out{};

        test_job_put_run(out,
                         task.run);
        test_child_put_text(out,
                            *_w.events);
        test_child_put(out,
                       (_w.control->stopped) ? 1u : 0u);
        (void)test_job_send(_w.out,
                            DTestJobKind::result,
                            _task,
                            out);

        return;
    }

    /**
     * @brief A worker's work: a control whose listeners record what its
     *        tests tell, each task as the parent hands it, and its block's and
     *        module's teardowns as it leaves them; at its end the run's
     *        fixtures it set up end with it (c/test_fixture.h). A worker
     *        thread knows, for each task, whether its test runs alone.
     *
     * @warning Allocates.
     *
     * @param[in]     _module     the module.
     * @param[in,out] _tasks      the run's tasks, the worker's own copy.
     * @param[in]     _opts       the options.
     * @param[in]     _parent     the parent's control.
     * @param[in]     _in         the line it takes its tasks from.
     * @param[in]     _out        the line it sends its results down.
     * @param[in]     _described  whether a task's message describes it, for a
     *                            worker run again, which has no copy of the
     *                            run's tasks.
     */
    inline
    void
    test_job_work(
        const DModuleSpec&         _module,
        std::vector<DTestJobTask>& _tasks,
        const DTestOptionSet&      _opts,
        const DTestRunControl&     _parent,
        const DTestJobLine&        _in,
        const DTestJobLine&        _out,
        bool                       _described = false
    )
    {
        DTestOptionSet  opts = _opts;
        std::string     events{};
        DTestListeners  recorder{};
        DTestRunControl control{};
        DTestJobWorker  w{};
        int             kind = D_TEST_EVENT_MODULE_START;

        // the parent stops the run, and holds a process's tests to their
        // limits; a thread's, which no one can kill, fail past it as they
        // return, or end the run there where the run keeps a watchdog
        opts.stop_on_failure = false;
        opts.max_failures    = 0;
        opts.timeout_mode    = ( (_out.mail) &&
                                 (run_timeout_mode(_opts) ==
                                  DTestTimeoutMode::watchdog) )
                                   ? DTestTimeoutMode::watchdog
                                   : DTestTimeoutMode::after;

        // every node's event and failed check's, recorded, a quiet run's
        // too: the kinds a run tells, each with its node as the context, or
        // a failed check (c/test_event.h, 2)
        for (kind = D_TEST_EVENT_MODULE_START;
             kind < D_TEST_EVENT_KIND_COUNT;
             ++kind)
        {
            if ( (kind <= D_TEST_EVENT_TEST_SKIPPED) ||
                 (kind == D_TEST_EVENT_CHECK_FAILED) )
            {
                (void)recorder.own(kind,
                                   &test_job_record,
                                   &events);
            }
        }

        control.listeners    = &recorder;
        control.quiet        = _parent.quiet;
        control.xpass_fails  = _parent.xpass_fails;
        control.hook_failure = _parent.hook_failure;
        control.mock_calls   = _parent.mock_calls;
        control.rerun        = _parent.rerun;
        control.jobs_fd      = _out.fd;
        control.jobs_mail    = _out.mail;
        w.module             = &_module;
        w.tasks              = &_tasks;
        w.opts               = &opts;
        w.control            = &control;
        w.events             = &events;
        w.out                = _out;

        // each task, until the parent says there are no more
        for (;;)
        {
            DTestJobKind got  = DTestJobKind::end;
            std::size_t  task = D_INTERNAL_TEST_JOB_NONE;
            const bool   done = ( (!test_job_take(_in,
                                                  got,
                                                  task,
                                                  (_described)
                                                      ? &_tasks
                                                      : nullptr))  ||
                                  (got != DTestJobKind::task)      ||
                                  (task >= _tasks.size()) );

            // a block left, before a test of another, or at the end
            if ( (w.block != D_INTERNAL_TEST_JOB_NONE) &&
                 ( (done) ||
                   (_tasks[task].block != w.block) ) )
            {
                test_job_leave(w,
                               done);
            }

            if (done)
            {
                break;
            }

            // a worker thread's test alone, or beside others
            // (c/test_jobs.h)
            if (d_test_jobs_thread() != D_TEST_JOBS_NO_THREAD)
            {
                (void)d_test_jobs_thread_set((_tasks[task].serial)
                                                 ? D_TEST_JOBS_ALONE
                                                 : D_TEST_JOBS_BESIDE);
            }

            test_job_run(w,
                         task);
        }

        // the run's fixtures it set up end with it (c/test_fixture.h)
        d_test_fixtures_end(D_TEST_FIXTURE_RUN);

        return;
    }

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
    /**
     * @brief A forked worker process's life: its own directory in the run's,
     *        the worker's work, then its directory gone, unless it kept one in
     *        it (c/test_scope.h).
     *
     * @warning Allocates.
     *
     * @param[in] _module  the module.
     * @param[in] _tasks   the run's tasks, as the fork copied them.
     * @param[in] _opts    the options.
     * @param[in] _parent  the parent's control.
     * @param[in] _in      the pipe it takes its tasks from.
     * @param[in] _out     the pipe it sends its results down.
     *
     * It never returns: it leaves by _exit, without the parent's destructors.
     */
    [[noreturn]] inline
    void
    test_job_worker(
        const DModuleSpec&         _module,
        std::vector<DTestJobTask>& _tasks,
        const DTestOptionSet&      _opts,
        const DTestRunControl&     _parent,
        int                        _in,
        int                        _out
    )
    {
        DTestJobLine in{};
        DTestJobLine out{};

        in.fd  = _in;
        out.fd = _out;
        out.up = true;
        (void)d_test_scope_worker_begin(static_cast<long>(::getpid()));
        test_job_work(_module,
                      _tasks,
                      _opts,
                      _parent,
                      in,
                      out);
        d_test_scope_worker_end();
        std::fflush(nullptr);
        ::_exit(0);
    }
#endif  // !defined(_WIN32)

#if defined(_WIN32)
    /**
     * @brief A worker run again's abort message, made before its first test:
     *        an abort is told on its pipe, since abort's exit code an exit's
     *        could be.
     *
     * @return the message's bytes and the pipe, the worker's own.
     */
    inline
    std::pair<std::string, int>&
    test_job_abort_told()
    {
        static std::pair<std::string, int> told{std::string(), -1};

        return told;
    }

    /**
     * @brief An abort in a worker run again on Windows: told to the parent;
     *        abort then ends the process.
     *
     * @param[in] _signal  SIGABRT.
     */
    inline
    void
    test_job_aborted(
        int _signal
    )
    {
        const std::pair<std::string, int>& told = test_job_abort_told();

        (void)_signal;

        if (told.second >= 0)
        {
            (void)::_write(told.second,
                           told.first.data(),
                           static_cast<unsigned int>(told.first.size()));
        }

        return;
    }
#endif  // _WIN32

    /**
     * @brief The program run again as a jobs run's worker: its lines and its
     *        own directory in the run's (c/test_child.h), the module it works
     *        on among the program's written specs, the worker's work with no
     *        copy of the run's tasks, each task's description its own; then
     *        its directory gone, unless it kept one in it.
     *
     * @warning Allocates.
     *
     * @param[in] _modules  the program's written specs, made as its parent's
     *                      were.
     * @param[in] _part     the module's place among them.
     * @param[in] _opts     the options, from the same arguments.
     *
     * It never returns: it leaves by _Exit, without the parent's destructors.
     */
    [[noreturn]] inline
    void
    test_job_worker_exec(
        const std::vector<const DModuleSpec*>& _modules,
        unsigned                               _part,
        const DTestOptionSet&                  _opts
    )
    {
        std::vector<DTestJobTask> tasks{};
        DTestRunControl           parent{};
        DTestJobLine              in{};
        DTestJobLine              out{};
        unsigned                  run  = 0u;
        unsigned                  part = 0u;

        // its lines, and its own directory; a module the parent's run had
        if ( (!d_test_child_worker(&run,
                                   &part,
                                   &in.fd,
                                   &out.fd))  ||
             (_part >= _modules.size())       ||
             (_modules[_part] == nullptr) )
        {
            std::fflush(nullptr);
            std::_Exit(3);
        }

        out.up              = true;
        parent.quiet        = !run_listeners(_opts);
        parent.xpass_fails  = run_xpass_fails(_opts);
        parent.hook_failure = run_hook_failure(_opts);
        parent.mock_calls   = run_mock_calls(_opts);

#if defined(_WIN32)
        // an abort told on its pipe first
        test_child_put(test_job_abort_told().first,
                       static_cast<uint64_t>(DTestJobKind::aborted));
        test_child_put(test_job_abort_told().first,
                       static_cast<uint64_t>(D_INTERNAL_TEST_JOB_NONE));
        test_child_put(test_job_abort_told().first,
                       static_cast<uint64_t>(0u));
        test_job_abort_told().second = out.fd;
        (void)std::signal(SIGABRT,
                          &test_job_aborted);
#endif  // _WIN32
        test_job_work(*_modules[_part],
                      tasks,
                      _opts,
                      parent,
                      in,
                      out,
                      true);
        d_test_scope_worker_end();
        std::fflush(nullptr);
        std::_Exit(0);
    }
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
    /**
     * @brief A worker thread's life: a worker thread, its own directory in
     *        the run's and a scope for its hooks (c/test_scope.h), the
     *        worker's work over its own copy of the tasks, then its
     *        directory gone, unless it kept one in it; its end told to the
     *        parent, which joins it.
     *
     * @warning Allocates.
     *
     * @param[in] _mail    its mailbox.
     * @param[in] _module  the module.
     * @param[in] _opts    the options.
     * @param[in] _parent  the parent's control, copied as the thread starts.
     */
    inline
    void
    test_job_thread(
        DTestJobMail*         _mail,
        const DModuleSpec*    _module,
        const DTestOptionSet* _opts,
        DTestRunControl       _parent
    )
    {
        DTestJobLine in{};
        DTestJobLine out{};

        in.mail  = _mail;
        out.mail = _mail;
        out.up   = true;
        (void)d_test_jobs_thread_set(D_TEST_JOBS_BESIDE);
        (void)d_test_each_set_type_names(run_type_names(*_opts));
        (void)test_clock_configured(*_opts);
        (void)d_test_scope_thread_begin((_mail->run_dir.empty())
                                            ? nullptr
                                            : _mail->run_dir.c_str(),
                                        _mail->number);

        const std::size_t scope = d_test_scope_open();

        test_job_work(*_module,
                      _mail->tasks,
                      *_opts,
                      _parent,
                      in,
                      out);
        (void)d_test_scope_close(scope,
                                 false,
                                 static_cast<int>(run_keep_temp(*_opts)));
        d_test_scope_thread_end();
        (void)d_test_jobs_thread_set(D_TEST_JOBS_NO_THREAD);

        // its end, for the parent to join
        const std::lock_guard<std::mutex> hold(*_mail->lock);

        _mail->left = true;
        _mail->parent_wake->notify_one();

        return;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    // 4.6.6  The parent
    //--------------------------------------------------------------------------
    // DTestJobRun
    //   struct: a module's jobs run in the parent: its tasks, its workers, and
    // how far the hand-out and the telling have come.
    struct DTestJobRun
    {
        DModuleRun*                 run      = nullptr;
        const DModuleSpec*          module   = nullptr;
        const DTestOptionSet*       opts     = nullptr;
        DTestRunControl*            control  = nullptr;
        DTestJobsMode               mode     = DTestJobsMode::pool;
        std::vector<DTestJobTask>   tasks;
        std::vector<std::size_t>    order;     // the hand-out order
        std::vector<std::size_t>    block_ids; // each block's node id
        std::vector<DTestJobSlot>   workers;
        std::size_t                 next     = 0;  // in order
        std::size_t                 told     = 0;  // in the run's order
        std::size_t                 serial   = D_INTERNAL_TEST_JOB_NONE;
        bool                        stopping = false;
        std::size_t                 block    = D_INTERNAL_TEST_JOB_NONE;
                                               // the block told open
        std::size_t                 part     = 0;  // its module's written
                                                   // place
        const DTestArranged*        arranged = nullptr;  // where its copy
                                                         // came from
#if D_TEST_SUITE_HAS_JOB_THREADS
        std::mutex                  lock;      // worker threads' mailboxes'
        std::condition_variable     wake;      // the parent waits on it
        std::size_t                 started  = 0;  // threads started
#endif  // D_TEST_SUITE_HAS_JOB_THREADS
    };

    /**
     * @brief Says whether a test's run failed, for the run's stop.
     *
     * @param[in] _run  the run.
     * @return `true` when it failed.
     */
    inline
    bool
    test_job_failed(
        const DTestRun& _run
    )
    {
        return ( (_run.selected)                    &&
                 (!_run.not_run)                    &&
                 (!test_status_skips(_run.status))  &&
                 (!_run.passed()) );
    }

    /**
     * @brief Counts a failure toward the run's stop, as a run one at a time
     *        counts it.
     *
     * @param[in,out] _jr  the run.
     */
    inline
    void
    test_job_count_failure(
        DTestJobRun& _jr
    )
    {
        const DTestOptionSet& opts = *_jr.opts;

        ++_jr.control->failures;
        _jr.stopping = ( (_jr.stopping)           ||
                         (stop_on_failure(opts))  ||
                         ( (max_failures(opts) != 0u) &&
                           (_jr.control->failures >=
                            max_failures(opts)) ) );

        return;
    }

#if D_TEST_SUITE_HAS_JOBS
    /**
     * @brief Starts a worker process in a slot: the program run again where
     *        the run asks it, and always on Windows (c/test_child.h); else two
     *        pipes and a fork.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _slot  the slot, with no worker.
     * @return `true` when the worker started.
     */
    inline
    bool
    test_job_start(
        DTestJobRun& _jr,
        std::size_t  _slot
    )
    {
        // the run's directory first, so each worker's own is in it
        // (c/test_scope.h)
        (void)d_test_scope_before_fork();
        std::fflush(nullptr);

        intptr_t process = -1;
        intptr_t job     = -1;
        long     id      = 0;
        int      to      = -1;
        int      from    = -1;

        // the program run again, where the run asks it, and on Windows, for
        // a run whose specs it can find again; a run inside a test, which
        // the program run again would not find, forks where it can
        if ( (d_test_child_how() == D_TEST_CHILD_EXEC)  &&
             (_jr.control->ordered != nullptr)          &&
             (d_test_child_worker_start(static_cast<unsigned>(_jr.part),
                                        &process,
                                        &job,
                                        &id,
                                        &to,
                                        &from)) )
        {
            _jr.workers[_slot]         = DTestJobSlot{};
            _jr.workers[_slot].alive   = true;
            _jr.workers[_slot].pid     = id;
            _jr.workers[_slot].process = process;
            _jr.workers[_slot].job     = job;
            _jr.workers[_slot].to.fd   = to;
            _jr.workers[_slot].results = from;

            return true;
        }

#if defined(_WIN32)
        return false;
#else
        int tasks[2]   = { -1, -1 };
        int results[2] = { -1, -1 };

        if (::pipe(tasks) != 0)
        {
            return false;
        }

        if (::pipe(results) != 0)
        {
            ::close(tasks[0]);
            ::close(tasks[1]);

            return false;
        }

        const pid_t pid = ::fork();

        if (pid < 0)
        {
            ::close(tasks[0]);
            ::close(tasks[1]);
            ::close(results[0]);
            ::close(results[1]);

            return false;
        }

        // the worker: none of the other workers' pipes, then its life
        if (pid == 0)
        {
            std::size_t i = 0;

            for (i = 0; i < _jr.workers.size(); ++i)
            {
                if (_jr.workers[i].pid != 0)
                {
                    ::close(_jr.workers[i].to.fd);
                    ::close(_jr.workers[i].results);
                }
            }

            ::close(tasks[1]);
            ::close(results[0]);
            test_job_worker(*_jr.module,
                            _jr.tasks,
                            *_jr.opts,
                            *_jr.control,
                            tasks[0],
                            results[1]);
        }

        ::close(tasks[0]);
        ::close(results[1]);
        _jr.workers[_slot]         = DTestJobSlot{};
        _jr.workers[_slot].alive   = true;
        _jr.workers[_slot].pid     = static_cast<long>(pid);
        _jr.workers[_slot].process = static_cast<intptr_t>(pid);
        _jr.workers[_slot].to.fd   = tasks[1];
        _jr.workers[_slot].results = results[0];

        return true;
#endif  // _WIN32
    }
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
    /**
     * @brief Starts a worker thread in a slot: a mailbox holding its own copy
     *        of the run's tasks, and a thread, which takes its own directory
     *        in the run's (c/test_scope.h).
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _slot  the slot, with no worker.
     * @return `true` when the thread started.
     */
    inline
    bool
    test_job_thread_start(
        DTestJobRun& _jr,
        std::size_t  _slot
    )
    {
        DTestJobMail* const mail = new (std::nothrow) DTestJobMail{};

        // no mailbox
        if (!mail)
        {
            return false;
        }

        // the run's directory first, so each thread's own is in it
        mail->lock        = &_jr.lock;
        mail->parent_wake = &_jr.wake;
        mail->tasks       = _jr.tasks;
        mail->number      = static_cast<long>(++_jr.started);

        if ( (d_test_scope_before_fork()) &&
             (d_test_scope_run_dir() != nullptr) )
        {
            mail->run_dir = d_test_scope_run_dir();
        }

        // the thread, or none: the slot stays empty
        try
        {
            mail->thread = std::thread(&test_job_thread,
                                       mail,
                                       _jr.module,
                                       _jr.opts,
                                       *_jr.control);
        }
        catch (...)
        {
            delete mail;

            return false;
        }

        _jr.workers[_slot]         = DTestJobSlot{};
        _jr.workers[_slot].alive   = true;
        _jr.workers[_slot].to.mail = mail;
        _jr.workers[_slot].mail    = mail;

        return true;
    }

    /**
     * @brief Ends a worker thread's slot: the thread joined, once it has told
     *        its end, and its mailbox freed.
     *
     * @param[in,out] _slot  the slot.
     */
    inline
    void
    test_job_thread_end(
        DTestJobSlot& _slot
    )
    {
        if (_slot.mail)
        {
            if (_slot.mail->thread.joinable())
            {
                _slot.mail->thread.join();
            }

            delete _slot.mail;
        }

        _slot = DTestJobSlot{};

        return;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    /**
     * @brief Starts a worker in a slot, as the run's mode makes them: a
     *        thread, or a process.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _slot  the slot, with no worker.
     * @return `true` when the worker started.
     */
    inline
    bool
    test_job_slot_start(
        DTestJobRun& _jr,
        std::size_t  _slot
    )
    {
#if D_TEST_SUITE_HAS_JOB_THREADS
        if (_jr.mode == DTestJobsMode::thread)
        {
            return test_job_thread_start(_jr,
                                         _slot);
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
        return test_job_start(_jr,
                              _slot);
#else
        (void)_jr;
        (void)_slot;

        return false;
#endif  // D_TEST_SUITE_HAS_JOBS
    }

    /**
     * @brief A worker's tests when it is gone: the one it ran fails as lost,
     *        saying how, with the directory it kept; the one whose late bytes
     *        it owed is final as it is.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _task  the task it ran, or NONE.
     * @param[in]     _last  the task whose late bytes it owed, or NONE.
     * @param[in]     _how   how it was lost.
     * @param[in]     _kept  its kept directory; may be `nullptr`.
     */
    inline
    void
    test_job_lose(
        DTestJobRun&       _jr,
        std::size_t        _task,
        std::size_t        _last,
        const std::string& _how,
        const char*        _kept
    )
    {
        // the test it ran fails: past its limit, a crash, or no result
        if (_task != D_INTERNAL_TEST_JOB_NONE)
        {
            DTestJobTask& one = _jr.tasks[_task];

            one.lost  = _how;
            one.state = DTestJobState::final;

            // its worker's directory, kept with it (c/test_scope.h)
            if (_kept != nullptr)
            {
                one.kept = _kept;
            }

            test_job_count_failure(_jr);

            if (_jr.serial == _task)
            {
                _jr.serial = D_INTERNAL_TEST_JOB_NONE;
            }
        }

        // a test whose teardowns did not get to say more is final as it is
        if ( (_last != D_INTERNAL_TEST_JOB_NONE) &&
             (_jr.tasks[_last].state != DTestJobState::told) )
        {
            _jr.tasks[_last].state = DTestJobState::final;
        }

        return;
    }

    /**
     * @brief A worker gone: a process by a crash, a kill or its end, its
     *        directory kept or removed as the run keeps them; or a thread by
     *        its end. What it ran is lost, said as it was.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr       the run.
     * @param[in]     _slot     the worker's slot.
     * @param[in]     _timeout  whether it is killed at its test's limit.
     */
    inline
    void
    test_job_gone(
        DTestJobRun& _jr,
        std::size_t  _slot,
        bool         _timeout
    )
    {
        DTestJobSlot&     slot = _jr.workers[_slot];
        const std::size_t task = slot.task;
        const std::size_t last = slot.last;

#if D_TEST_SUITE_HAS_JOB_THREADS
        // a thread: joined; it ends only once it has told what it ran
        if (slot.mail)
        {
            test_job_thread_end(slot);
            test_job_lose(_jr,
                          task,
                          last,
                          "its worker ended without its result",
                          nullptr);

            return;
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
        const unsigned long limit    = slot.limit_ms;
        const long          pid      = slot.pid;
        const bool          abort    = slot.aborted;
        char                how[96]  = {0};

#if defined(_WIN32)
        (void)::_close(slot.to.fd);
        (void)::_close(slot.results);
#else
        ::close(slot.to.fd);
        ::close(slot.results);
#endif  // _WIN32

        // killed first at its limit; reaped (c/test_child.h)
        const int status = d_test_child_worker_end(slot.process,
                                                   slot.job,
                                                   _timeout);

        slot = DTestJobSlot{};

        const bool  keep = (run_keep_temp(*_jr.opts) != DTestKeepTemp::never);
        char* const kept = d_test_scope_worker_lost(pid,
                                                    keep);

        if (_timeout)
        {
            (void)std::snprintf(how,
                                sizeof(how),
                                "timed out: killed at its %lu ms limit",
                                limit);
        }
        else if (abort)
        {
            (void)std::snprintf(how,
                                sizeof(how),
                                "crashed: signal %d (abort)",
                                SIGABRT);
        }
        else
        {
            d_test_child_worker_ended(status,
                                      how,
                                      sizeof(how));
        }

        test_job_lose(_jr,
                      task,
                      last,
                      how,
                      kept);
        std::free(kept);
#else
        (void)_timeout;
        slot = DTestJobSlot{};
        test_job_lose(_jr,
                      task,
                      last,
                      "its worker ended without its result",
                      nullptr);
#endif  // D_TEST_SUITE_HAS_JOBS

        return;
    }

    /**
     * @brief Takes a worker's result for a task: its run and what it told;
     *        the task it ran before in that block is final now.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr     the run.
     * @param[in]     _slot   the worker's slot.
     * @param[in]     _task   the task.
     * @param[in]     _bytes  the result.
     */
    inline
    void
    test_job_result(
        DTestJobRun&       _jr,
        std::size_t        _slot,
        std::size_t        _task,
        const std::string& _bytes
    )
    {
        DTestJobSlot&  slot = _jr.workers[_slot];
        DTestJobTask&  one  = _jr.tasks[_task];
        DTestJobReader read{_bytes, 0, true};

        test_job_get_run(read,
                         one.run);
        read.text(one.events);
        one.stopped = (read.number() != 0u);

        // a result cut short is a lost test
        if (!read.ok)
        {
            one.lost   = "its worker's result came cut short";
            one.events.clear();
        }

        // the one before it in this block is final; this one owes a
        // teardown's word when the worker leaves the block
        if ( (slot.last != D_INTERNAL_TEST_JOB_NONE)                &&
             (_jr.tasks[slot.last].state == DTestJobState::ended) )
        {
            _jr.tasks[slot.last].state = DTestJobState::final;
        }

        one.state  = DTestJobState::ended;
        slot.last  = _task;
        slot.task  = D_INTERNAL_TEST_JOB_NONE;
        slot.begun = false;

        if ( (test_job_failed(one.run)) ||
             (!one.lost.empty()) )
        {
            test_job_count_failure(_jr);
        }

        _jr.stopping = ( (_jr.stopping) ||
                         (one.stopped) );

        if (_jr.serial == _task)
        {
            _jr.serial = D_INTERNAL_TEST_JOB_NONE;
        }

        return;
    }

    /**
     * @brief Takes what a teardown added to the last test a worker ran: its
     *        run again, and what was told of it then; it is final now.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr     the run.
     * @param[in]     _slot   the worker's slot.
     * @param[in]     _task   the task.
     * @param[in]     _bytes  the message.
     */
    inline
    void
    test_job_late(
        DTestJobRun&       _jr,
        std::size_t        _slot,
        std::size_t        _task,
        const std::string& _bytes
    )
    {
        DTestJobTask&  one    = _jr.tasks[_task];
        DTestJobReader read{_bytes, 0, true};
        DTestRun       run{};
        std::string    events{};
        const bool     passed = !test_job_failed(one.run);

        test_job_get_run(read,
                         run);
        read.text(events);

        // a teardown's failure, whole: the test's run as it now is
        if ( (read.ok) &&
             (one.lost.empty()) )
        {
            one.run     = run;
            one.events += events;

            if ( (passed) &&
                 (test_job_failed(one.run)) )
            {
                test_job_count_failure(_jr);
            }
        }

        one.state = DTestJobState::final;

        if (_jr.workers[_slot].last == _task)
        {
            _jr.workers[_slot].last = D_INTERNAL_TEST_JOB_NONE;
        }

        return;
    }

    /**
     * @brief Takes every message a worker sent whose bytes are all in.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _slot  the worker's slot.
     */
    inline
    void
    test_job_take_all(
        DTestJobRun& _jr,
        std::size_t  _slot
    )
    {
        std::size_t taken = 0;

        // each message whose bytes are all in
        for (;;)
        {
            const std::string& in = _jr.workers[_slot].in;
            DTestJobReader     read{in, taken, true};
            const uint64_t     kind   = read.number();
            const uint64_t     task   = read.number();
            const uint64_t     length = read.number();

            if ( (!read.ok) ||
                 (in.size() - read.at < length) )
            {
                break;
            }

            const std::string bytes = in.substr(read.at,
                                                static_cast<std::size_t>(
                                                    length));
            const bool        ours  = (task < _jr.tasks.size());

            taken = read.at + static_cast<std::size_t>(length);

            // the test's function began, with its limit, or returned
            if (kind == static_cast<uint64_t>(DTestJobKind::begun))
            {
                DTestJobReader limit{bytes, 0, true};

                _jr.workers[_slot].begun    = true;
                _jr.workers[_slot].begun_ns = internal::test_ns();
                _jr.workers[_slot].limit_ms =
                    static_cast<unsigned long>(limit.number());
            }
            else if (kind == static_cast<uint64_t>(DTestJobKind::ended))
            {
                _jr.workers[_slot].begun = false;
            }
            else if (kind == static_cast<uint64_t>(DTestJobKind::aborted))
            {
                _jr.workers[_slot].aborted = true;
            }
            else if ( (kind == static_cast<uint64_t>(DTestJobKind::result)) &&
                      (ours) )
            {
                test_job_result(_jr,
                                _slot,
                                static_cast<std::size_t>(task),
                                bytes);
            }
            else if ( (kind == static_cast<uint64_t>(DTestJobKind::late)) &&
                      (ours) )
            {
                test_job_late(_jr,
                              _slot,
                              static_cast<std::size_t>(task),
                              bytes);
            }
        }

        // what was taken leaves the buffer
        _jr.workers[_slot].in.erase(0,
                                    taken);

        return;
    }

    /**
     * @brief Says whether any worker runs a test.
     *
     * @param[in] _jr  the run.
     * @return `true` when one does.
     */
    inline
    bool
    test_job_busy(
        const DTestJobRun& _jr
    )
    {
        std::size_t i = 0;

        for (i = 0; i < _jr.workers.size(); ++i)
        {
            if ( (_jr.workers[i].alive) &&
                 (_jr.workers[i].task != D_INTERNAL_TEST_JOB_NONE) )
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief A task's description, which a worker run again takes as its
     *        own: where its test was written (its block's place in the
     *        module, its place in the block, as the run's arrangement
     *        remembers them), its node's id, and whether it runs alone.
     *
     * @warning Allocates.
     *
     * @param[in] _jr    the run.
     * @param[in] _task  the task.
     * @return its description.
     */
    inline
    std::string
    test_job_about(
        const DTestJobRun& _jr,
        std::size_t        _task
    )
    {
        const DTestJobTask& task  = _jr.tasks[_task];
        std::string         about{};
        std::size_t         block = task.block;
        std::size_t         test  = task.test;

        if ( (_jr.arranged != nullptr)                   &&
             (task.block < _jr.arranged->blocks.size())  &&
             (task.test < _jr.arranged->tests[task.block].size()) )
        {
            block = _jr.arranged->blocks[task.block];
            test  = _jr.arranged->tests[task.block][task.test];
        }

        test_child_put(about,
                       static_cast<uint64_t>(block));
        test_child_put(about,
                       static_cast<uint64_t>(test));
        test_child_put(about,
                       static_cast<uint64_t>(task.id));
        test_child_put(about,
                       static_cast<uint64_t>((task.serial) ? 1u : 0u));

        return about;
    }

    /**
     * @brief Hands out what can go now: to each idle worker the next task,
     *        a serial one only to a run with nothing else out, and nothing
     *        beside a serial one; starts a worker where a slot has none; and
     *        tells the workers when there is no more.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     */
    inline
    void
    test_job_hand(
        DTestJobRun& _jr
    )
    {
        std::size_t i = 0;

        for (i = 0; i < _jr.workers.size(); ++i)
        {
            const bool more = ( (!_jr.stopping) &&
                                (_jr.next < _jr.order.size()) );

            // a slot with no worker gets one while tasks are left
            if ( (!_jr.workers[i].alive)  &&
                 (more)                   &&
                 (!test_job_slot_start(_jr,
                                       i)) )
            {
                continue;
            }

            DTestJobSlot& slot = _jr.workers[i];

            if ( (!slot.alive)  ||
                 (slot.ending)  ||
                 (slot.task != D_INTERNAL_TEST_JOB_NONE) )
            {
                continue;
            }

            // no more for this worker: told so, to leave
            if ( (!more) ||
                 ( (_jr.mode == DTestJobsMode::child) &&
                   (slot.last != D_INTERNAL_TEST_JOB_NONE) ) )
            {
                slot.ending = true;
                (void)test_job_send(slot.to,
                                    DTestJobKind::end,
                                    D_INTERNAL_TEST_JOB_NONE,
                                    std::string());

                continue;
            }

            const std::size_t task = _jr.order[_jr.next];

            // a serial task waits for every other to end; nothing goes
            // beside it
            if ( (_jr.serial != D_INTERNAL_TEST_JOB_NONE) ||
                 ( (_jr.tasks[task].serial) &&
                   (test_job_busy(_jr)) ) )
            {
                return;
            }

            ++_jr.next;
            _jr.tasks[task].state = DTestJobState::out;
            slot.task             = task;
            slot.begun            = false;

            if (_jr.tasks[task].serial)
            {
                _jr.serial = task;
            }

            // a task the line would not take is lost with its worker
            if (!test_job_send(slot.to,
                               DTestJobKind::task,
                               task,
                               test_job_about(_jr,
                                              task)))
            {
                test_job_gone(_jr,
                              i,
                              false);
            }
        }

        return;
    }

#if D_TEST_SUITE_HAS_JOBS
#if defined(_WIN32)
    /**
     * @brief Waits for the worker processes on Windows, which waits on no
     *        anonymous pipe: each pipe is looked at every few milliseconds
     *        for what it holds, a broken one being its worker's end; a test
     *        at its limit is killed with its worker, its job and all.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     * @return `false` when no worker is left to wait for.
     */
    inline
    bool
    test_job_wait_pipes(
        DTestJobRun& _jr
    )
    {
        const uint64_t now   = internal::test_ns();
        std::size_t    live  = 0;
        bool           moved = false;
        std::size_t    i     = 0;

        for (i = 0; i < _jr.workers.size(); ++i)
        {
            DTestJobSlot& slot = _jr.workers[i];

            if (!slot.alive)
            {
                continue;
            }

            // a test at its limit: killed with its worker
            if ( (slot.begun)          &&
                 (slot.limit_ms != 0)  &&
                 ( ((now - slot.begun_ns) / 1000000u) >=
                   static_cast<uint64_t>(slot.limit_ms) ) )
            {
                test_job_gone(_jr,
                              i,
                              true);
                moved = true;

                continue;
            }

            ++live;

            // what it holds; a pipe that fails has lost its worker
            const long held = d_test_child_held(slot.results);

            if (held == 0)
            {
                continue;
            }

            char      buffer[65536];  // filled before it is read
            const int got = (held < 0)
                                ? 0
                                : ::_read(slot.results,
                                          buffer,
                                          static_cast<unsigned int>(
                                              (static_cast<unsigned long>(
                                                   held) < sizeof(buffer))
                                                  ? static_cast<unsigned long>(
                                                        held)
                                                  : sizeof(buffer)));

            moved = true;

            // its end: gone, or left
            if (got <= 0)
            {
                test_job_gone(_jr,
                              i,
                              false);

                continue;
            }

            slot.in.append(buffer,
                           static_cast<std::size_t>(got));
            test_job_take_all(_jr,
                              i);
        }

        // nothing came: a short sleep before the next look
        if ( (live != 0u) &&
             (!moved) )
        {
            d_test_child_nap();
        }

        return (live != 0u);
    }
#else
    /**
     * @brief Waits for the worker processes: what they send, a worker gone,
     *        or a test at its limit, then takes what came.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     * @return `false` when no worker is left to wait for.
     */
    inline
    bool
    test_job_wait_processes(
        DTestJobRun& _jr
    )
    {
        std::vector<pollfd>      waits{};
        std::vector<std::size_t> slots{};
        int                      wait_ms = -1;
        const uint64_t           now     = internal::test_ns();
        std::size_t              i       = 0;

        // each live worker; the nearest limit bounds the wait
        for (i = 0; i < _jr.workers.size(); ++i)
        {
            DTestJobSlot& slot = _jr.workers[i];

            if (!slot.alive)
            {
                continue;
            }

            // a test at its limit: killed with its worker
            if ( (slot.begun) &&
                 (slot.limit_ms != 0) )
            {
                const uint64_t spent = (now - slot.begun_ns) / 1000000u;

                if (spent >= static_cast<uint64_t>(slot.limit_ms))
                {
                    test_job_gone(_jr,
                                  i,
                                  true);

                    continue;
                }

                const int left = static_cast<int>(
                                     static_cast<uint64_t>(slot.limit_ms) -
                                     spent);

                wait_ms = ( (wait_ms < 0) ||
                            (left < wait_ms) ) ? left : wait_ms;
            }

            struct pollfd one = {};

            one.fd     = slot.results;
            one.events = POLLIN;
            waits.push_back(one);
            slots.push_back(i);
        }

        // no worker left
        if (waits.empty())
        {
            return false;
        }

        const int ready = ::poll(waits.data(),
                                 static_cast<nfds_t>(waits.size()),
                                 wait_ms);

        // interrupted, or a limit reached: the next wait sees to it
        if (ready <= 0)
        {
            return true;
        }

        // what each worker sent, or its end
        for (i = 0; i < waits.size(); ++i)
        {
            if (waits[i].revents == 0)
            {
                continue;
            }

            char          buffer[65536];  // filled before it is read
            const ssize_t got = ::read(waits[i].fd,
                                       buffer,
                                       sizeof(buffer));

            // interrupted: read again next time
            if ( (got < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            // its end: gone, or left
            if (got <= 0)
            {
                test_job_gone(_jr,
                              slots[i],
                              false);

                continue;
            }

            _jr.workers[slots[i]].in.append(buffer,
                                            static_cast<std::size_t>(got));
            test_job_take_all(_jr,
                              slots[i]);
        }

        return true;
    }
#endif  // _WIN32
#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS
    /**
     * @brief Waits for the worker threads: what they put in their mailboxes,
     *        or their ends, then takes what came. No one can kill a thread,
     *        so no limit bounds the wait.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     * @return `false` when no worker is left to wait for.
     */
    inline
    bool
    test_job_wait_threads(
        DTestJobRun& _jr
    )
    {
        std::vector<bool> left(_jr.workers.size(),
                               false);
        bool              live = false;

        {
            std::unique_lock<std::mutex> hold(_jr.lock);

            // until a live worker has said something, or ended
            for (;;)
            {
                bool        came = false;
                std::size_t i    = 0;

                live = false;

                for (i = 0; i < _jr.workers.size(); ++i)
                {
                    DTestJobSlot& slot = _jr.workers[i];

                    if (!slot.alive)
                    {
                        continue;
                    }

                    live = true;

                    // what it said, moved to the slot to be taken outside
                    // the lock
                    if (!slot.mail->up.empty())
                    {
                        slot.in += slot.mail->up;
                        slot.mail->up.clear();
                        came = true;
                    }

                    if (slot.mail->left)
                    {
                        left[i] = true;
                        came    = true;
                    }
                }

                if ( (!live) ||
                     (came) )
                {
                    break;
                }

                _jr.wake.wait(hold);
            }
        }

        // no worker left
        if (!live)
        {
            return false;
        }

        std::size_t i = 0;

        // what each said, then each end
        for (i = 0; i < _jr.workers.size(); ++i)
        {
            if ( (_jr.workers[i].alive) &&
                 (!_jr.workers[i].in.empty()) )
            {
                test_job_take_all(_jr,
                                  i);
            }

            if (left[i])
            {
                test_job_gone(_jr,
                              i,
                              false);
            }
        }

        return true;
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    /**
     * @brief Waits for the workers, as the run's mode makes them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     * @return `false` when no worker is left to wait for.
     */
    inline
    bool
    test_job_wait(
        DTestJobRun& _jr
    )
    {
#if D_TEST_SUITE_HAS_JOB_THREADS
        if (_jr.mode == DTestJobsMode::thread)
        {
            return test_job_wait_threads(_jr);
        }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

#if D_TEST_SUITE_HAS_JOBS
#if defined(_WIN32)
        return test_job_wait_pipes(_jr);
#else
        return test_job_wait_processes(_jr);
#endif  // _WIN32
#else
        (void)_jr;

        return false;
#endif  // D_TEST_SUITE_HAS_JOBS
    }

    /**
     * @brief Tells a block's start or end in the parent, as a run one at a
     *        time tells it.
     *
     * @param[in,out] _jr     the run.
     * @param[in]     _block  the block.
     * @param[in]     _kind   D_TEST_EVENT_MODULE_START or _END.
     */
    inline
    void
    test_job_tell_block(
        DTestJobRun& _jr,
        std::size_t  _block,
        int          _kind
    )
    {
        const DBlockSpec&        b    = _jr.module->blocks[_block];
        dj_test_suite_event_node view =
            test_node_view(D_TEST_SUITE_NODE_BLOCK,
                           _jr.block_ids[_block],
                           b.name,
                           b.descriptor,
                           _jr.module->name,
                           b.name);

        test_tell(*_jr.control,
                  _kind,
                  &view);

        return;
    }

    /**
     * @brief Tells one task in the parent: its block's start as it changes,
     *        then what its worker's test told; a lost test as a failed
     *        check; a test the run did not reach as not run.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr    the run.
     * @param[in]     _task  the task.
     */
    inline
    void
    test_job_tell(
        DTestJobRun& _jr,
        std::size_t  _task
    )
    {
        DTestJobTask&     task = _jr.tasks[_task];
        const DBlockSpec& b    = _jr.module->blocks[task.block];

        // a block opens here as the tests told change to it
        if (_jr.block != task.block)
        {
            if (_jr.block != D_INTERNAL_TEST_JOB_NONE)
            {
                test_job_tell_block(_jr,
                                    _jr.block,
                                    D_TEST_EVENT_MODULE_END);
            }

            _jr.block = task.block;
            test_job_tell_block(_jr,
                                _jr.block,
                                D_TEST_EVENT_MODULE_START);
        }

        // a test the run did not reach: not run, as a stopped run tells it
        if (task.state == DTestJobState::waiting)
        {
            DTestScope  scope{};
            const bool  stopped = _jr.control->stopped;

            scope.module          = _jr.module;
            scope.block           = &b;
            _jr.control->stopped  = true;
            task.run              = test_run_one(b.tests[task.test],
                                                 scope,
                                                 *_jr.opts,
                                                 *_jr.control,
                                                 task.id);
            _jr.control->stopped  = stopped;
        }
        else if (!task.lost.empty())
        {
            // lost: one failed check, saying how
            const std::string        tags = test_tags(_jr.module->tags,
                                                      b.tags,
                                                      b.tests[task.test].tags);
            dj_test_suite_event_node view =
                test_node_view(D_TEST_SUITE_NODE_TEST,
                               task.id,
                               b.tests[task.test].name,
                               b.tests[task.test].descriptor,
                               _jr.module->name,
                               b.name);
            dj_test_suite_event_check check{};

            view.tags = (tags.empty()) ? nullptr : tags.c_str();
            test_tell(*_jr.control,
                      D_TEST_EVENT_TEST_START,
                      &view);
            view.checks        = 1;
            view.checks_failed = 1;
            check.node         = &view;
            check.text         = task.lost.c_str();
            test_tell(*_jr.control,
                      D_TEST_EVENT_CHECK_FAILED,
                      &check);
            test_tell(*_jr.control,
                      D_TEST_EVENT_TEST_FAILED,
                      &view);
            test_tell(*_jr.control,
                      D_TEST_EVENT_TEST_END,
                      &view);
            task.run               = DTestRun{};
            task.run.status        = DTestStatus::failed;
            task.run.checks        = 1;
            task.run.checks_failed = 1;
            task.run.said.push_back("FAIL " + task.lost);

            if (!task.kept.empty())
            {
                task.run.said.push_back("kept its temporary directory: " +
                                        task.kept);
            }
        }
        else if (!test_job_tell_events(task.events,
                                       *_jr.control))
        {
            task.run.said.push_back("what its worker told came cut short");
        }

        _jr.run->blocks[task.block][task.test] = task.run;
        task.state                              = DTestJobState::told;

        return;
    }

    /**
     * @brief Tells what is ready: in the run's order, each task once those
     *        before it are told; or each as it becomes final. A task never
     *        handed out is told once the run will hand out no more.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr   the run.
     * @param[in]     _all  whether every task is told now, the run being
     *                      over.
     */
    inline
    void
    test_job_report(
        DTestJobRun& _jr,
        bool         _all
    )
    {
        const bool ended = (run_jobs_report(*_jr.opts) ==
                            DTestJobsReport::ended);

        // as each ends, apart from the run's order
        if ( (ended) &&
             (!_all) )
        {
            std::size_t i = 0;

            for (i = 0; i < _jr.tasks.size(); ++i)
            {
                if (_jr.tasks[i].state == DTestJobState::final)
                {
                    test_job_tell(_jr,
                                  i);
                }
            }

            return;
        }

        // in the run's order
        while (_jr.told < _jr.tasks.size())
        {
            DTestJobTask& task  = _jr.tasks[_jr.told];
            const bool    ready = ( (task.state == DTestJobState::final)  ||
                                    (task.state == DTestJobState::told)   ||
                                    ( (task.state ==
                                       DTestJobState::waiting) &&
                                      (_jr.stopping) )                    ||
                                    (_all) );

            if (!ready)
            {
                return;
            }

            if (task.state != DTestJobState::told)
            {
                test_job_tell(_jr,
                              _jr.told);
            }

            ++_jr.told;
        }

        return;
    }

    /**
     * @brief The hand-out order: a block at a time, in the run's order; in
     *        a block the longest first by the state file's last times, where
     *        the options ask and the run keeps them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run.
     */
    inline
    void
    test_job_order(
        DTestJobRun& _jr
    )
    {
        const bool  longest = (run_jobs_order(*_jr.opts) ==
                               DTestJobsOrder::longest);
        std::size_t i       = 0;

        _jr.order.resize(_jr.tasks.size());

        for (i = 0; i < _jr.tasks.size(); ++i)
        {
            _jr.order[i] = i;
        }

        if (!longest)
        {
            return;
        }

        // within each block, longest first; one with no time keeps its place
        // after those with one, a stable insertion sort
        for (i = 1; i < _jr.order.size(); ++i)
        {
            const std::size_t one = _jr.order[i];
            std::size_t       j   = i;

            while ( (j > 0)                 &&
                    (_jr.tasks[_jr.order[j - 1]].block ==
                     _jr.tasks[one].block)  &&
                    (_jr.tasks[_jr.order[j - 1]].last_ns <
                     _jr.tasks[one].last_ns) )
            {
                _jr.order[j] = _jr.order[j - 1];
                --j;
            }

            _jr.order[j] = one;
        }

        return;
    }

    /**
     * @brief Plans a module's jobs run: each selected test a task, with the
     *        id a run one at a time gives it, its block's id before its
     *        block's tests', and whether it is tagged to run alone.
     *
     * @warning Allocates.
     *
     * @param[in,out] _jr  the run, its module's id taken.
     */
    inline
    void
    test_job_plan(
        DTestJobRun& _jr
    )
    {
        const DModuleSpec& module = *_jr.module;
        std::size_t        bi     = 0;

        _jr.block_ids.assign(module.blocks.size(),
                             D_INTERNAL_TEST_JOB_NONE);

        for (bi = 0; bi < module.blocks.size(); ++bi)
        {
            const DBlockSpec& b  = module.blocks[bi];
            std::size_t       ti = 0;

            if (!block_selected(*_jr.run,
                                bi))
            {
                continue;
            }

            _jr.block_ids[bi] = _jr.control->next_id++;

            for (ti = 0; ti < b.tests.size(); ++ti)
            {
                if (!_jr.run->blocks[bi][ti].selected)
                {
                    continue;
                }

                DTestJobTask      task{};
                const std::string tags = test_tags(module.tags,
                                                   b.tags,
                                                   b.tests[ti].tags);

                task.block  = bi;
                task.test   = ti;
                task.id     = _jr.control->next_id++;
                task.serial = (d_test_has_tag(tags.c_str(),
                                              D_TEST_JOBS_SERIAL,
                                              sizeof(D_TEST_JOBS_SERIAL) -
                                                  1u) != 0);
                _jr.tasks.push_back(task);
            }
        }

        return;
    }

    /**
     * @brief A module's tests run side by side (c/test_jobs.h): planned with
     *        the ids a run one at a time gives, handed to worker processes a
     *        block at a time, and told in the run's order or as they end;
     *        the module's start and end told here, its hooks run in the
     *        workers.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the module's run, its selection made.
     * @param[in]     _module   the module.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @param[in]     _jobs     how many at a time.
     * @param[in]     _mode     pool or child.
     */
    inline
    void
    test_jobs_module(
        DModuleRun&           _run,
        const DModuleSpec&    _module,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control,
        std::size_t           _jobs,
        DTestJobsMode         _mode
    )
    {
        DTestJobRun       jr{};
        const std::size_t module_id = _control.next_id++;

        jr.run     = &_run;
        jr.module  = &_module;
        jr.opts    = &_opts;
        jr.control = &_control;
        jr.mode    = _mode;
        test_job_plan(jr);

        // where its module was written, and its copy's arrangement, for a
        // worker run again
        if (_control.ordered != nullptr)
        {
            for (std::size_t m = 0; m < _control.ordered->size(); ++m)
            {
                if ((*_control.ordered)[m] != &_module)
                {
                    continue;
                }

                jr.arranged = ( (_control.arranged != nullptr) &&
                                (m < _control.arranged->size()) )
                                  ? &(*_control.arranged)[m]
                                  : nullptr;
                jr.part     = (jr.arranged != nullptr) ? jr.arranged->module
                                                       : m;

                break;
            }
        }

        dj_test_suite_event_node module_view =
            test_node_view(D_TEST_SUITE_NODE_MODULE,
                           module_id,
                           _module.name,
                           _module.descriptor,
                           _module.name,
                           nullptr);

        test_tell(_control,
                  D_TEST_EVENT_MODULE_START,
                  &module_view);
        test_job_order(jr);
        jr.workers.resize((_jobs < jr.tasks.size()) ? _jobs
                                                    : jr.tasks.size());

#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
        struct sigaction quiet = {};
        struct sigaction before = {};

        // a worker process's end is read, not a signal that ends the run
        quiet.sa_handler = SIG_IGN;
        sigemptyset(&quiet.sa_mask);
        (void)::sigaction(SIGPIPE,
                          &quiet,
                          &before);
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

        // hand out, wait, tell, until no worker is left
        do
        {
            test_job_hand(jr);
            test_job_report(jr,
                            false);
        }
        while (test_job_wait(jr));

        // a test no worker could be started for fails as lost
        for (DTestJobTask& task : jr.tasks)
        {
            if ( (task.state == DTestJobState::waiting) &&
                 (!jr.stopping) )
            {
                task.lost  = "no worker could be started for it";
                task.state = DTestJobState::final;
                test_job_count_failure(jr);
            }
        }

        test_job_report(jr,
                        true);
#if D_TEST_SUITE_HAS_JOBS
#if !defined(_WIN32)
        (void)::sigaction(SIGPIPE,
                          &before,
                          nullptr);
#endif  // !defined(_WIN32)
#endif  // D_TEST_SUITE_HAS_JOBS

        // the last block told ends, then the module
        if (jr.block != D_INTERNAL_TEST_JOB_NONE)
        {
            test_job_tell_block(jr,
                                jr.block,
                                D_TEST_EVENT_MODULE_END);
        }

        test_tell(_control,
                  D_TEST_EVENT_MODULE_END,
                  &module_view);
        _control.stopped = ( (_control.stopped) ||
                             (jr.stopping) );

        // what the workers kept stays after the run (c/test_scope.h)
        d_test_scope_workers_ended();

        return;
    }

    /**
     * @brief Runs a module's tests side by side, when the options ask for
     *        more than one job and the run has not stopped.
     *
     * @warning Allocates.
     *
     * @param[in,out] _run      the module's run, its selection made.
     * @param[in]     _module   the module.
     * @param[in]     _opts     the options.
     * @param[in,out] _control  the run's control.
     * @return `true` when it ran them; `false` for a run one at a time.
     */
    inline
    bool
    test_jobs_took(
        DModuleRun&           _run,
        const DModuleSpec&    _module,
        const DTestOptionSet& _opts,
        DTestRunControl&      _control
    )
    {
        DTestJobsMode     mode = DTestJobsMode::pool;
        std::string       why{};
        const std::size_t jobs = test_jobs_count(_opts,
                                                 mode,
                                                 why);

        if ( (jobs <= 1u) ||
             (_control.stopped) )
        {
            return false;
        }

#if ( D_TEST_SUITE_HAS_JOBS &&                                                \
      defined(_WIN32) )
        // Windows' workers are the program run again, which finds a module
        // only in a run the face's runners made
        if ( (mode != DTestJobsMode::thread) &&
             (_control.ordered == nullptr) )
        {
            return false;
        }
#endif  // D_TEST_SUITE_HAS_JOBS and _WIN32

        test_jobs_module(_run,
                         _module,
                         _opts,
                         _control,
                         jobs,
                         mode);

        return true;
    }

#endif  // D_INTERNAL_TEST_JOBS_ANY

NS_END  // internal

/**
 * @brief Runs every test of a DModuleSpec once, in order, as the options say
 *        and as a C suite runs it.
 *
 * @warning Allocates.
 *
 * @param[in]     _module   the module.
 * @param[in]     _opts     the options.
 * @param[in,out] _control  carries the failures, the stop and the listeners
 *                          from module to module.
 * @return the runs, from which the tree, the report and the results table
 *         are all built.
 *
 * Those the filter selects, timed when they ask, each under its time limit,
 * until the run stops or while it is paused, with the module's and each
 * block's hooks around them, and the update mode, the arrays-equal check's
 * count and the debugger stop set for the run's length; _control's listeners
 * are told of every module, block and test. A module or block with no test
 * the filter selects is not opened: its hooks do not run, and no listener
 * hears of it.
 */
inline
DModuleRun
run_module_tests(
    const DModuleSpec&    _module,
    const DTestOptionSet& _opts,
    DTestRunControl&      _control
)
{
    DModuleRun run{};

    run.module = &_module;
    run.blocks.resize(_module.blocks.size());

    const internal::DTestRunSettings settings(_opts);
    std::size_t                      bi = 0;

    // a stop left from before is not this run's
    (void)d_test_suite_take_stop();

    // the probes' forced answers, as the options give them; the same lists
    // keep the answers (c/test_probe.h)
    (void)d_test_probes_configure(run_assume(_opts).c_str(),
                                  run_deny(_opts).c_str(),
                                  run_unknown_probe_fails(_opts));

    // which tests the filter selects and focus leaves; none, nothing to open
    if (!internal::test_picked(run,
                               _module,
                               _opts,
                               _control))
    {
        return run;
    }

#if D_INTERNAL_TEST_JOBS_ANY
    // a jobs run: its tests side by side in workers (c/test_jobs.h)
    if (internal::test_jobs_took(run,
                                 _module,
                                 _opts,
                                 _control))
    {
        return run;
    }
#endif  // D_INTERNAL_TEST_JOBS_ANY

    const std::size_t        module_id = _control.next_id++;
    dj_test_suite_event_node module_view =
        internal::test_node_view(D_TEST_SUITE_NODE_MODULE,
                                 module_id,
                                 _module.name,
                                 _module.descriptor,
                                 _module.name,
                                 nullptr);
    internal::DTestLastRan   module_last = {};
    std::string              module_guard{};

    internal::test_tell(_control,
                        D_TEST_EVENT_MODULE_START,
                        &module_view);

    const bool module_owed = internal::test_setup(_module.setup,
                                                  "module",
                                                  _module.name,
                                                  _opts,
                                                  _control,
                                                  module_guard);

    // each block with a selected test
    for (bi = 0; bi < _module.blocks.size(); ++bi)
    {
        // a block the filter emptied is not opened
        if (!internal::block_selected(run,
                                      bi))
        {
            continue;
        }

        internal::test_run_block(run,
                                 bi,
                                 _module,
                                 module_guard,
                                 _opts,
                                 _control,
                                 module_last);
    }

    // its fixtures, then the module's teardown, likewise
    d_test_fixtures_end(D_TEST_FIXTURE_MODULE);

    if ( (module_owed)      &&
         (module_last.any)  &&
         (!internal::test_hook_held(_module.teardown)) )
    {
        internal::test_fail_after(
            run.blocks[module_last.block][module_last.test],
            module_last.view,
            internal::test_hook_text("teardown",
                                     "module",
                                     _module.name),
            _opts,
            _control);
    }

    internal::test_tell(_control,
                        D_TEST_EVENT_MODULE_END,
                        &module_view);

    return run;
}

/**
 * @brief Runs every test of one module once, as the framework's defaults
 *        (the build's knobs) say.
 *
 * @warning Allocates.
 *
 * @param[in] _module  the module.
 * @return the runs.
 */
inline
DModuleRun
run_module_tests(
    const DModuleSpec& _module
)
{
    DTestRunControl control{};

    return run_module_tests(_module,
                            default_test_options(),
                            control);
}

// 4.7    Lowering to the tree
//------------------------------------------------------------------------------
/**
 * @brief Lowers a module's run into `_tree` beneath `_parent`: test_module >
 *        test_block > unit_test > test_fn nodes, each with its name and
 *        descriptor, each test_fn leaf carrying its test's verdict from the
 *        run, which runs nothing again.
 *
 * @warning Allocates.
 *
 * @param[in,out] _tree    the tree.
 * @param[in]     _parent  the node to lower it under, usually the suite's
 *                         root.
 * @param[in]     _run     the module's run.
 * @return the new test_module node, or `nullptr` when `_parent` refused it.
 *
 * Every insertion goes through the tree's rank-checked append_child, so the
 * nesting is checked, not assumed. A block or test the filter left out is
 * left out of the tree.
 */
inline
DEnrichedTree::node_type*
build_module_subtree(
    DEnrichedTree&            _tree,
    DEnrichedTree::node_type* _parent,
    const DModuleRun&         _run
)
{
    const DModuleSpec& spec = *_run.module;

    DEnrichedTree::node_type* mod =
        _tree.append_child(_parent,
                           make_test_module(spec.name,
                                            spec.descriptor));

    // the parent refused it
    if (mod == nullptr)
    {
        return nullptr;
    }

    std::size_t bi = 0;

    // each block
    for (bi = 0; bi < spec.blocks.size(); ++bi)
    {
        const DBlockSpec& b = spec.blocks[bi];

        // a block the filter emptied is left out
        if (!internal::block_selected(_run,
                                      bi))
        {
            continue;
        }

        DEnrichedTree::node_type* blk =
            _tree.append_child(mod,
                               make_test_block(b.name,
                                               b.descriptor));

        // refused
        if (blk == nullptr)
        {
            continue;
        }

        std::size_t ti = 0;

        // each test
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            const DTestSpec& t = b.tests[ti];

            // a test the filter left out
            if (!_run.blocks[bi][ti].selected)
            {
                continue;
            }

            DEnrichedTree::node_type* ut =
                _tree.append_child(blk,
                                   make_unit_test(t.name,
                                                  t.descriptor));

            // refused
            if (ut == nullptr)
            {
                continue;
            }

            // the run's verdict; a skip is not a failure, a test not run no
            // pass
            const bool verdict =
                ( (_run.blocks[bi][ti].status != DTestStatus::failed) &&
                  (!_run.blocks[bi][ti].not_run) );

            _tree.append_child(ut,
                               make_test_fn(verdict,
                                            t.name,
                                            t.descriptor));
        }
    }

    return mod;
}

/**
 * @brief Runs a module's tests once (run_module_tests), then lowers that run
 *        into `_tree` beneath `_parent`.
 *
 * @warning Allocates.
 *
 * @param[in,out] _tree    the tree.
 * @param[in]     _parent  the node to lower it under.
 * @param[in]     _module  the module.
 * @return the new test_module node, or `nullptr` when `_parent` refused it.
 */
inline
DEnrichedTree::node_type*
build_module_subtree(
    DEnrichedTree&            _tree,
    DEnrichedTree::node_type* _parent,
    const DModuleSpec&        _module
)
{
    return build_module_subtree(_tree,
                                _parent,
                                run_module_tests(_module));
}

/**
 * @brief Builds the whole run's tree: a fresh six-kind tree rooted at a
 *        test_suite with its own name and descriptor, every module run and
 *        lowered beneath it.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @return the tree, already evaluated: count_passed() and all_passed() mean
 *         something at once.
 */
inline
DEnrichedTree
build_enriched_tree(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules
)
{
    DEnrichedTree tree = make_enriched_tree();

    DEnrichedTree::node_type* suite =
        tree.add_root(make_test_suite(_suite_name,
                                      _suite_descriptor));

    std::size_t i = 0;

    // each module, run and lowered
    for (i = 0; i < _modules.size(); ++i)
    {
        build_module_subtree(tree,
                             suite,
                             _modules[i]);
    }

    return tree;
}

/**
 * @brief Builds the whole run's tree from modules already run
 *        (run_module_tests), so nothing runs again.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _runs              the modules' runs.
 * @return the tree.
 */
inline
DEnrichedTree
build_enriched_tree(
    const char*                    _suite_name,
    const char*                    _suite_descriptor,
    const std::vector<DModuleRun>& _runs
)
{
    DEnrichedTree tree = make_enriched_tree();

    DEnrichedTree::node_type* suite =
        tree.add_root(make_test_suite(_suite_name,
                                      _suite_descriptor));

    std::size_t i = 0;

    // each run, lowered
    for (i = 0; i < _runs.size(); ++i)
    {
        build_module_subtree(tree,
                             suite,
                             _runs[i]);
    }

    return tree;
}

/**
 * @brief Builds the tree of a suite of exactly one module.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _module            the module.
 * @return the tree.
 */
inline
DEnrichedTree
build_enriched_tree(
    const char*        _suite_name,
    const char*        _suite_descriptor,
    const DModuleSpec& _module
)
{
    return build_enriched_tree(_suite_name,
                               _suite_descriptor,
                               std::vector<DModuleSpec>(1,
                                                        _module));
}


//==============================================================================
// 5.  RECORDING
//==============================================================================
//   bridges that run a leaf assertion through the handler, so the session's
// counters stay the one account, with no shadow count at the call site. They
// replace macros of each translation unit's own, and give every test file one
// entry point to read and to debug.

// 5.1    The assertions
//------------------------------------------------------------------------------
/**
 * @brief Gives the status a boolean result makes.
 *
 * @param[in] _ok  the result.
 * @return DTestStatus::passed for `true`, DTestStatus::failed for `false`.
 *
 * The other statuses are recorded with record_status.
 */
D_CONSTEXPR_INLINE
DTestStatus
status_for(
    bool _ok
) D_NOEXCEPT
{
    return _ok ? DTestStatus::passed
               : DTestStatus::failed;
}

/**
 * @brief Appends an assertion leaf to the handler's sink and advances its
 *        counters (DTestHandler::record) from the one result.
 *
 * @warning Allocates.
 *
 * @tparam Handler  a DTestHandler, or a type with its push_assertion and
 *                  record.
 * @param[in,out] _handler   the handler.
 * @param[in]     _ok        whether the assertion passed.
 * @param[in]     _name      its name.
 * @param[in]     _msg_pass  its message when it passed, or `nullptr`.
 * @param[in]     _msg_fail  its message when it failed, or `nullptr`.
 *
 * The printed leaf and the count come from the same expression, so they
 * cannot disagree.
 */
template<typename Handler>
inline
void
record_assertion(
    Handler&    _handler,
    bool        _ok,
    const char* _name,
    const char* _msg_pass = nullptr,
    const char* _msg_fail = nullptr
)
{
    _handler.push_assertion(make_assert(_ok,
                                        _name,
                                        _msg_pass,
                                        _msg_fail));
    _handler.record(status_for(_ok));

    return;
}

/**
 * @brief Appends a leaf with `_status` (a skip, an error, pending) to the
 *        handler's sink and counts it.
 *
 * @warning Allocates.
 *
 * @tparam Handler  a DTestHandler, or a type with its push_assertion and
 *                  record.
 * @param[in,out] _handler  the handler.
 * @param[in]     _status   the status.
 * @param[in]     _name     the leaf's name.
 */
template<typename Handler>
inline
void
record_status(
    Handler&    _handler,
    DTestStatus _status,
    const char* _name
)
{
    DBasicTest t = make_assert(false,
                               _name);

    t.set_status(static_cast<DBasicTest::status_type>(_status));
    _handler.push_assertion(t);
    _handler.record(_status);

    return;
}

// 5.2    The unit tests
//------------------------------------------------------------------------------
// DUnitTestTally
//   struct: a suite's count of unit tests: each unit test is one group of
// assertions, often the body of one test_* function. It is apart from the
// handler's DSessionResult, which counts assertions.
struct DUnitTestTally
{
    /**
     * @brief Makes a tally of none.
     */
    DUnitTestTally() D_NOEXCEPT
        : total(0),
          passed(0),
          failed(0)
    {}

    /**
     * @brief Gives the share that passed.
     *
     * @return the percentage, in [0.0, 100.0]; 0.0 for none.
     */
    double pass_rate() const D_NOEXCEPT
    {
        return (total == 0)
                   ? 0.0
                   : (100.0 *
                        static_cast<double>(passed) /
                        static_cast<double>(total));
    }

    std::size_t total;   // unit tests run
    std::size_t passed;  // of them, passed
    std::size_t failed;  // of them, failed
};

/**
 * @brief Runs a unit test's body, and decides from the handler's failed and
 *        error counts across the call whether it passed (no new ones) or
 *        failed.
 *
 * @warning Allocates.
 *
 * @tparam Handler  a DTestHandler, or a type with its failed, errors and
 *                  push_assertion.
 * @tparam Fn       the body's type, callable with no arguments.
 * @param[in,out] _handler  the handler its assertions are recorded through.
 * @param[in,out] _tally    the suite's tally of unit tests.
 * @param[in]     _name     the unit test's name.
 * @param[in]     _body     the body; it records its assertions through
 *                          `_handler`.
 *
 * The unit test is a test_fn leaf in the handler's sink, for the printer,
 * after its assertions' leaves: as the C face splits "Total Unit Tests" from
 * "Total Assertions", each assertion is a row and the unit test adds one
 * roll-up row.
 */
template<typename Handler,
         typename Fn>
inline
void
run_unit_test(
    Handler&        _handler,
    DUnitTestTally& _tally,
    const char*     _name,
    Fn&&            _body
)
{
    const std::size_t fails_before  = _handler.failed();
    const std::size_t errors_before = _handler.errors();

    _body();

    const bool ok = ( (_handler.failed() == fails_before) &&
                      (_handler.errors() == errors_before) );

    // a test_fn leaf, so the printer shows the unit test's row with its
    // assertions
    _handler.push_assertion(make_test_fn(ok,
                                         _name));

    ++_tally.total;

    // counted as it ended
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


//==============================================================================
// 6.  THE TEMPLATES
//==============================================================================

// 6.1    Numbered leaves
//------------------------------------------------------------------------------
//   for suite printers that number every leaf from the left, as the C face's
// "[1/97] name ... [PASS]" does. %number% comes from the printer's
// DPrintContext (leaf_number, counted as each leaf is written).

// TEST_TPL_NODE_NUMBERED
//   constant: a leaf's line: its number and the total on the left, its name,
// and its status.
D_STATIC const char* const TEST_TPL_NODE_NUMBERED =
    "  [%number%/%total%] %name% %status%\n";

// TEST_TPL_SECTION_HEADER_NUMBERED
//   constant: a numbered section's heading, grouping rows in the inner walk;
// the printer fills %section_number% and %name%.
D_STATIC const char* const TEST_TPL_SECTION_HEADER_NUMBERED =
    "\n"
    "  [%section_number%] %name%\n"
    "  ----------------------------------------------"
    "----------------------------\n";

// TEST_TPL_SECTION_FOOTER
//   constant: a section's closing lines: its assertions passed of the total,
// and its verdict.
D_STATIC const char* const TEST_TPL_SECTION_FOOTER =
    "  --- %name% Summary ---\n"
    "    Assertions: %asserts_passed%/%asserts_total% "
    "(%asserts_percent%)\n"
    "    Status:     %has_passed%\n";

// 6.2    The runner's
//------------------------------------------------------------------------------
//   DTestRunner's templates of a module and a section, and its live progress
// lines (test_runner.hpp, which includes this header). The TEST_TPL_* are
// rendered through DTextTemplate with the placeholders the runner binds; a
// placeholder it does not bind renders empty. The TEST_FMT_PROGRESS_* are
// printf formats, written to stdout as the run goes.

// TEST_TPL_MODULE_BANNER
//   constant: written as a module begins. Binds name, display_name and
// description_short.
D_STATIC const char* const TEST_TPL_MODULE_BANNER =
    "--------------------------------------------"
    "------------------------------------\n"
    "  MODULE: %display_name%\n"
    "  %description_short%\n"
    "--------------------------------------------"
    "------------------------------------\n";

// TEST_TPL_MODULE_FOOTER
//   constant: written as a module ends. Binds time_total and has_passed, with
// any of the counts the runner gives.
D_STATIC const char* const TEST_TPL_MODULE_FOOTER =
    "  --- Module Summary ---\n"
    "    Time:   %time_total%\n"
    "    Status: %has_passed%\n";

// TEST_TPL_SECTION_BANNER
//   constant: written as a section begins. Binds name.
D_STATIC const char* const TEST_TPL_SECTION_BANNER =
    "\n  --- %name% ---\n";

// TEST_TPL_SECTION_RESULT
//   constant: written as a section ends. Binds time_total and has_passed, with
// any of the section's counts the runner gives.
D_STATIC const char* const TEST_TPL_SECTION_RESULT =
    "  --- %name% Result ---\n"
    "    Time:   %time_total%\n"
    "    Status: %has_passed%\n";

// TEST_FMT_PROGRESS_MODULE_BEGIN
//   constant: the printf format of a module's start. Its argument: the
// module's short name (const char*).
D_STATIC const char* const TEST_FMT_PROGRESS_MODULE_BEGIN =
    "  >> module: %s\n";

// TEST_FMT_PROGRESS_MODULE_END
//   constant: the printf format of a module's end. Its arguments: the short
// name (const char*), the verdict (int), the seconds (double), and the
// sections passed and in all (size_t).
D_STATIC const char* const TEST_FMT_PROGRESS_MODULE_END =
    "  << module: %s [verdict %d] %.3fs (%zu/%zu sections)\n";

// TEST_FMT_PROGRESS_SECTION_BEGIN
//   constant: the printf format of a section's start. Its argument: the
// section's name (const char*).
D_STATIC const char* const TEST_FMT_PROGRESS_SECTION_BEGIN =
    "    -- section: %s\n";

// TEST_FMT_PROGRESS_SECTION_END
//   constant: the printf format of a section's end. Its arguments: the name
// (const char*), the verdict (int), the seconds (double), and the checks
// passed and in all (size_t).
D_STATIC const char* const TEST_FMT_PROGRESS_SECTION_END =
    "    -- section: %s [verdict %d] %.3fs (%zu/%zu checks)\n";


//==============================================================================
// 7.  VALUE EVENTS
//==============================================================================
//   an event that carries a value (a severity, a magnitude) beside a name and
// a message, so a listener can render by the value (DDefaultTestHandler's
// threshold, 8). Each tag spells its payload through D_EVENT (event.hpp): the
// integer, then two C strings (the name and the message). A tag for each
// integer width lets a caller bind listeners for each width apart. Each is
// named test.test_event_N, N its width, and lives in the namespace of
// test_event.hpp's lifecycle alphabet.

// DOnTestEvent8
//   event: a value of 8 bits. Payload: the value, a name and a message.
D_EVENT(DOnTestEvent8,
        "test.test_event_8",
        re_std::int8_t,
        const char*,
        const char*);

// DOnTestEvent16
//   event: a value of 16 bits. Payload: the value, a name and a message.
D_EVENT(DOnTestEvent16,
        "test.test_event_16",
        re_std::int16_t,
        const char*,
        const char*);

// DOnTestEvent32
//   event: a value of 32 bits. Payload: the value, a name and a message.
D_EVENT(DOnTestEvent32,
        "test.test_event_32",
        re_std::int32_t,
        const char*,
        const char*);

// DOnTestEvent64
//   event: a value of 64 bits. Payload: the value, a name and a message.
D_EVENT(DOnTestEvent64,
        "test.test_event_64",
        re_std::int64_t,
        const char*,
        const char*);


//==============================================================================
// 8.  THE DEFAULT HANDLER
//==============================================================================

// 8.1    DDefaultTestHandler
//------------------------------------------------------------------------------
// DDefaultTestHandler
//   class: a DTestHandler with the framework's default printer listeners.
// When a printer is attached (set_printer) it binds two kinds:
//
//     1. lifecycle listeners, one for each built-in lifecycle event
//        (DOnTestPassed, DOnTestFailed and the rest), which always render
//        through the printer;
//     2. value listeners, one for each value event (7), which render
//        through the printer only when `value >= threshold()`; below it the
//        event still reaches every other listener.
//
// The threshold is one int64_t, against which a payload of any narrower
// width is compared: each value listener widens its int8_t, int16_t, int32_t
// or int64_t to int64_t first, which loses nothing, as each signed narrow
// type's range lies within int64_t's. The threshold starts at INT64_MIN, so
// every value event is printed; set_threshold silences those below it.
class DDefaultTestHandler : public DTestHandler
{
public:
    // threshold_type
    //   type: the integer the threshold is compared in, wide enough to take
    // any value event's value without loss.
    using threshold_type = re_std::int64_t;

    // 8.1.1
    // Construction

    /**
     * @brief Makes a handler whose threshold is the lowest there is, so every
     *        value event reaches the printer.
     */
    DDefaultTestHandler() D_NOEXCEPT
        : DTestHandler(),
          m_threshold(threshold_min())
    {}

    /**
     * @brief Makes a handler with the threshold `_t`: a value event with
     *        `value < _t` does not reach the printer.
     *
     * @param[in] _t  the threshold.
     */
    explicit
    DDefaultTestHandler(
        threshold_type _t
    ) D_NOEXCEPT
        : DTestHandler(),
          m_threshold(_t)
    {}

    // 8.1.2
    // The threshold

    /**
     * @brief Sets the threshold.
     *
     * @param[in] _t  the threshold.
     *
     * It holds for the dispatches after it at once, with no rebinding; a
     * listener's body already past its comparison finishes with the old one.
     */
    void set_threshold(
        threshold_type _t
    ) D_NOEXCEPT
    {
        m_threshold = _t;

        return;
    }

    /**
     * @brief Gives the threshold.
     *
     * @return the threshold.
     */
    D_CONSTEXPR
    threshold_type threshold() const D_NOEXCEPT
    {
        return m_threshold;
    }

    /**
     * @brief Gives the lowest threshold there is, which admits every value.
     *
     * @return INT64_MIN, as a threshold_type.
     *
     * So a caller writes
     * `handler.set_threshold(DDefaultTestHandler::threshold_min())` without
     * <limits>; this header does without it too, as <cstdint> gives INT64_MIN
     * already.
     */
    static D_CONSTEXPR
    threshold_type threshold_min() D_NOEXCEPT
    {
        return static_cast<threshold_type>(INT64_MIN);
    }

protected:
    // 8.1.3
    // The listeners

    /**
     * @brief Binds the framework's default printer listeners, over the base
     *        class's empty default.
     *
     * @warning Allocates.
     *
     * @pre  set_printer has stored the printer.
     * @post Every binding's id is in m_printer_listener_ids, for the
     *       inherited uninstall_printer_listeners to unbind on clear_printer
     *       or destruction.
     */
    virtual
    void install_printer_listeners()
    {
        // a copy of the pointer keeps the listeners apart from any later
        // change to m_printer; the handler unbinds them before the pointer
        // goes, so they never outlive the printer attached
        DTestPrinter* const printer = m_printer;

        // no printer, nothing to bind
        if (printer == nullptr)
        {
            return;
        }

        m_bind_lifecycle_listeners(printer);
        m_bind_value_tagged_listeners(printer);

        return;
    }

private:
    // 8.1.4
    // Binding, inside

    /**
     * @brief Binds a listener for each built-in lifecycle event, rendering the
     *        node through the printer, with no gate.
     *
     * @warning Allocates.
     *
     * @param[in] _printer  the printer.
     */
    void m_bind_lifecycle_listeners(
        DTestPrinter* _printer
    )
    {
        // DOnTestPassed: the leaf, passed
        m_printer_listener_ids.push_back(
            events().bind<DOnTestPassed>(
                [_printer](const DBasicTest* _obj) D_NOEXCEPT
                {
                    // no printer or no node: nothing to render
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        DTestStatus::passed,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_pass"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestFailed: the leaf, failed
        m_printer_listener_ids.push_back(
            events().bind<DOnTestFailed>(
                [_printer](const DBasicTest* _obj) D_NOEXCEPT
                {
                    // no printer or no node: nothing to render
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        DTestStatus::failed,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_fail"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestSkipped: the leaf, skipped
        m_printer_listener_ids.push_back(
            events().bind<DOnTestSkipped>(
                [_printer](const DBasicTest* _obj) D_NOEXCEPT
                {
                    // no printer or no node: nothing to render
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        DTestStatus::skipped,
                        _obj->metadata().get("name"),
                        _obj->metadata().get("message_pass"),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        // DOnTestError: the leaf, in error, with the event's message
        m_printer_listener_ids.push_back(
            events().bind<DOnTestError>(
                [_printer](const DBasicTest* _obj,
                           const char*       _msg) D_NOEXCEPT
                {
                    // no printer or no node: nothing to render
                    if ( (_printer == nullptr) ||
                         (_obj     == nullptr) )
                    {
                        return;
                    }

                    _printer->print_node(
                        DTestStatus::error,
                        _obj->metadata().get("name"),
                        std::string(_msg ? _msg : ""),
                        static_cast<std::size_t>(0),
                        static_cast<std::size_t>(0));

                    return;
                }));

        return;
    }

    /**
     * @brief Binds a listener for each value event (one for each width),
     *        which widens the value to threshold_type and renders through the
     *        printer only at or above the threshold.
     *
     * @warning Allocates.
     *
     * @param[in] _printer  the printer.
     *
     * The listeners hold `this`, so the threshold is read as each event is
     * dispatched, not as it is bound: set_threshold holds at once.
     */
    void m_bind_value_tagged_listeners(
        DTestPrinter* _printer
    )
    {
        // 8 bits
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent8>(
                [_printer, this](re_std::int8_t _value,
                                 const char*    _name,
                                 const char*    _message) D_NOEXCEPT
                {
                    m_print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 16 bits
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent16>(
                [_printer, this](re_std::int16_t _value,
                                 const char*     _name,
                                 const char*     _message) D_NOEXCEPT
                {
                    m_print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 32 bits
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent32>(
                [_printer, this](re_std::int32_t _value,
                                 const char*     _name,
                                 const char*     _message) D_NOEXCEPT
                {
                    m_print_value_event_if_above_threshold(
                        _printer,
                        static_cast<threshold_type>(_value),
                        _name,
                        _message);

                    return;
                }));

        // 64 bits
        m_printer_listener_ids.push_back(
            events().bind<DOnTestEvent64>(
                [_printer, this](re_std::int64_t _value,
                                 const char*     _name,
                                 const char*     _message) D_NOEXCEPT
                {
                    m_print_value_event_if_above_threshold(
                        _printer,
                        _value,
                        _name,
                        _message);

                    return;
                }));

        return;
    }

    /**
     * @brief Renders a value event through the printer when its value is at
     *        or above the threshold: every value listener's body.
     *
     * @param[in] _printer  the printer, or `nullptr`.
     * @param[in] _value    the value, widened.
     * @param[in] _name     the event's name, or `nullptr`.
     * @param[in] _message  its message, or `nullptr`.
     *
     * The printed number is the value, as a size_t, for the printer to show
     * as a decimal.
     */
    void m_print_value_event_if_above_threshold(
        DTestPrinter*  _printer,
        threshold_type _value,
        const char*    _name,
        const char*    _message
    ) D_NOEXCEPT
    {
        // no printer
        if (_printer == nullptr)
        {
            return;
        }

        // below the threshold
        if (_value < m_threshold)
        {
            return;
        }

        _printer->print_node(
            DTestStatus::passed,
            std::string(_name    ? _name    : ""),
            std::string(_message ? _message : ""),
            static_cast<std::size_t>(0),
            static_cast<std::size_t>(_value));

        return;
    }

    threshold_type m_threshold;  // the lowest value printed
};


//==============================================================================
// 9.  THE TREE VIEW
//==============================================================================

// 9.1    status_word
//------------------------------------------------------------------------------
/**
 * @brief Gives a node's status as a short word, for the tree's dump.
 *
 * @param[in] _s  the status.
 * @return "passed", "failed", "skipped", "pending" or "error".
 */
D_INLINE
const char*
status_word(
    DBasicTest::status_type _s
)
{
    switch (_s)
    {
        case DBasicTest::status_passed:
        {
            return "passed";
        }

        case DBasicTest::status_failed:
        {
            return "failed";
        }

        case DBasicTest::status_skipped:
        {
            return "skipped";
        }

        case DBasicTest::status_pending:
        {
            return "pending";
        }

        default:
        {
            return "error";
        }
    }
}

// 9.2    describe_tree and tree_summary
//------------------------------------------------------------------------------
/**
 * @brief Writes every named node of the forest, indented by its kind's rank
 *        (the suite outermost, the leaves deepest), with its kind's name and
 *        its status.
 *
 * @param[in] _tree  the tree.
 * @param[in] _opts  the options: it writes where they send the console
 *                   report, their ostream when one is set, else stdout.
 *
 * Interior nodes stay pending: only the test_fn leaves carry a verdict, as
 * rolling children's results up into their parents is the report model's
 * work, not the tree's. The unnamed conjunctive root is left out.
 */
inline
void
describe_tree(
    const DEnrichedTree&  _tree,
    const DTestOptionSet& _opts
)
{
    internal::write_reportf(_opts,
                            stdout,
                            "  six-kind tree (%zu nodes):\n",
                            _tree.size());

    // each node, in the tree's order
    for (auto it = _tree.begin(); it != _tree.end(); ++it)
    {
        const DBasicTest& node = *it;
        const std::string name = node.metadata().get("name");

        // the implied conjunctive root has no name
        if (name.empty())
        {
            continue;
        }

        const DTestTypeId      id   = node.type_id();
        const char*            kind = name_of(_tree.kinds(),
                                              id);
        const re_std::uint16_t rank = rank_of(_tree.kinds(),
                                              id);

        // indented by rank: suite (5) at 0, ..., test_fn (1) at 8, assert (0)
        // at 10
        const int indent = (5 - static_cast<int>(rank)) * 2;

        internal::write_reportf(_opts,
                                stdout,
                                "  %*s[%-11s] %-30s (%s)\n",
                                indent,
                                "",
                                kind ? kind : "?",
                                name.c_str(),
                                status_word(node.status()));
    }

    return;
}

/**
 * @brief describe_tree, to stdout.
 *
 * @param[in] _tree  the tree.
 */
inline
void
describe_tree(
    const DEnrichedTree& _tree
)
{
    describe_tree(_tree,
                  default_test_options());

    return;
}

/**
 * @brief Writes a built tree's roll-up: how many nodes, and its leaves
 *        passed and failed.
 *
 * @param[in] _tree  the tree.
 * @param[in] _opts  the options: it writes where they send the console
 *                   report.
 *
 * Interior nodes are pending by construction, so the leaves' failures, not
 * all_passed(), say how it went.
 */
inline
void
tree_summary(
    const DEnrichedTree&  _tree,
    const DTestOptionSet& _opts
)
{
    internal::write_reportf(_opts,
                            stdout,
                            "  six-kind tree: %zu nodes, leaves passed %zu, "
                            "failed %zu\n",
                            _tree.size(),
                            _tree.count_passed(),
                            _tree.count_failed());

    return;
}

/**
 * @brief tree_summary, to stdout.
 *
 * @param[in] _tree  the tree.
 */
inline
void
tree_summary(
    const DEnrichedTree& _tree
)
{
    tree_summary(_tree,
                 default_test_options());

    return;
}


//==============================================================================
// 10.  THE REPORT VIEW
//==============================================================================

// 10.1   drive_report
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Gives a C string as a std::string, a null one as empty.
     *
     * @warning Allocates.
     *
     * @param[in] _p  the string, or `nullptr`.
     * @return the string.
     */
    inline
    std::string
    report_text(
        const char* _p
    )
    {
        return _p ? std::string(_p) : std::string();
    }

NS_END  // internal

/**
 * @brief Projects a module's run onto a DReportBuilder, keeping the block
 *        level, so the whole nested tree reaches the document.
 *
 * @warning Allocates.
 *
 * @param[in,out] _rb   the builder.
 * @param[in]     _run  the module's run (run_module_tests).
 *
 * One module band, then one unit for each block (its "name" the card's
 * header, its "descriptor" the card's description line), each with one row
 * for each test (its "name" the TEST cell, its "descriptor" the DESCRIPTION
 * cell): module > block > test lands as the report's module > unit > check,
 * and every name and descriptor the runner wrote is rendered. Each row is
 * counted: it carries the checks its test made, so the report's assertion
 * figures are the checks the suite made, and what the test said follows its
 * console line. Nothing runs again.
 */
inline
void
drive_report(
    DReportBuilder&   _rb,
    const DModuleRun& _run
)
{
    const DModuleSpec& module = *_run.module;

    // a module the filter emptied is left out
    if (!internal::run_selected(_run))
    {
        return;
    }

    _rb.module(module.name,
               internal::report_text(module.descriptor));

    std::size_t bi = 0;

    // each block, a card
    for (bi = 0; bi < module.blocks.size(); ++bi)
    {
        const DBlockSpec& b = module.blocks[bi];

        // a block the filter emptied is left out
        if (!internal::block_selected(_run,
                                      bi))
        {
            continue;
        }

        _rb.open_unit(internal::report_text(b.name),
                      internal::report_text(b.descriptor));

        std::size_t ti = 0;

        // each test, a row
        for (ti = 0; ti < b.tests.size(); ++ti)
        {
            const DTestSpec& t = b.tests[ti];
            const DTestRun&  r = _run.blocks[bi][ti];

            // a test the filter left out
            if (!r.selected)
            {
                continue;
            }

            // a test not run stays pending
            DReportCheck row(internal::report_text(t.descriptor),
                             (r.not_run) ? DTestStatus::pending : r.status);

            row.expression   = internal::report_text(t.name);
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

/**
 * @brief Runs a module's tests once (run_module_tests), then projects that
 *        run onto `_rb`.
 *
 * @warning Allocates.
 *
 * @param[in,out] _rb      the builder.
 * @param[in]     _module  the module.
 */
inline
void
drive_report(
    DReportBuilder&    _rb,
    const DModuleSpec& _module
)
{
    drive_report(_rb,
                 run_module_tests(_module));

    return;
}

// 10.2   The results table
//------------------------------------------------------------------------------
//   a results table in the Markdown |...| grammar that parse_table_text<>()
// reads back: a header row, a full-width dash rule (the split of header and
// body), then a row for each test. It is the one place the |...| form is
// defined, so a change of format is made here and every runner has it (the
// runners only choose options). It is plain string assembly, linked against
// no table library, so this widely included header stays light; the text it
// writes is what that library parses.

/**
 * @brief Makes a cell's text safe for the grid: a '|' would read as a column's
 *        edge and a newline would break the row, so each is folded away.
 *
 * @warning Allocates.
 *
 * @param[in] _s  the text.
 * @return the text with each '|' a '/', each newline a space, and each
 *         carriage return dropped.
 *
 * It substitutes rather than escapes, so the result parses whether or not the
 * grammar has an escape. Names and descriptors rarely hold either.
 */
inline
std::string
pipe_escape(
    const std::string& _s
)
{
    std::string out{};
    std::size_t i = 0;

    out.reserve(_s.size());

    // each character, folded where it must be
    for (i = 0; i < _s.size(); ++i)
    {
        const char c = _s[i];

        // a delimiter becomes a slash, a newline a space, a carriage return
        // nothing
        if (c == '|')
        {
            out += '/';
        }
        else if (c == '\n')
        {
            out += ' ';
        }
        else if (c == '\r')
        {
            // dropped
        }
        else
        {
            out += c;
        }
    }

    return out;
}

NS_INTERNAL

    /**
     * @brief Gives the columns `_s` takes on a terminal, by the C face's rule
     *        (d_internal_test_suite_display_width): a wide character two, a
     *        combining mark none.
     *
     * @param[in] _s  the text.
     * @return its width in columns.
     */
    inline
    std::size_t
    cell_width(
        const std::string& _s
    )
    {
        return d_internal_test_suite_display_width(_s.data(),
                                                   _s.size());
    }

    /**
     * @brief Gives one "| a | b | c | d |" row, each cell padded on the right
     *        to its column's width, so the text reads well and parses as a
     *        grid.
     *
     * @warning Allocates.
     *
     * @param[in] _a   the first cell.
     * @param[in] _wa  its column's width.
     * @param[in] _b   the second cell.
     * @param[in] _wb  its column's width.
     * @param[in] _c   the third cell.
     * @param[in] _wc  its column's width.
     * @param[in] _d   the fourth cell.
     * @param[in] _wd  its column's width.
     * @return the row, with its newline.
     *
     * Widths are display columns (cell_width), as the C face's table counts
     * them, so a name in a wide script still lines its row up.
     */
    inline
    std::string
    pipe_table_row_helper(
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
        std::string out{};

        out += "| ";
        out += _a;
        out.append(_wa - cell_width(_a),
                   ' ');
        out += ' ';
        out += "| ";
        out += _b;
        out.append(_wb - cell_width(_b),
                   ' ');
        out += ' ';
        out += "| ";
        out += _c;
        out.append(_wc - cell_width(_c),
                   ' ');
        out += ' ';
        out += "| ";
        out += _d;
        out.append(_wd - cell_width(_d),
                   ' ');
        out += " |\n";

        return out;
    }

    /**
     * @brief Gives a full-width dash rule as wide as `_header`: the split of
     *        header and body, in the form the table parser's tests use
     *        (interior pipes optional; the columns come from the data rows).
     *
     * @warning Allocates.
     *
     * @param[in] _header  the header row.
     * @return the rule, with its newline.
     */
    inline
    std::string
    pipe_table_rule_helper(
        const std::string& _header
    )
    {
        const std::size_t inner = (_header.size() >= 3)
                                      ? (_header.size() - 3) : 0;
        std::string       sep   = "|";

        sep.append(inner,
                   '-');
        sep += "|\n";

        return sep;
    }

    /**
     * @brief Gives a run's verdict word, as the C face's report and table
     *        print a test's.
     *
     * @param[in] _run  the run.
     * @return "NOT RUN" for a test the run stopped before; for a skip,
     *         "XFAIL", "QUARANTINED", "UNRESOLVED" or "SKIP"; for a pass,
     *         "XPASS", "FLAKY" or "PASS"; and "FAIL" for the rest.
     */
    inline
    const char*
    run_verdict_word_helper(
        const DTestRun& _run
    ) D_NOEXCEPT
    {
        // a test the run did not reach has no verdict of its own
        if (_run.not_run)
        {
            return "NOT RUN";
        }

        switch (_run.status)
        {
            case DTestStatus::skipped:
            {
                return "SKIP";
            }

            case DTestStatus::xfail:
            {
                return "XFAIL";
            }

            case DTestStatus::quarantined:
            {
                return "QUARANTINED";
            }

            case DTestStatus::unresolved:
            {
                return "UNRESOLVED";
            }

            case DTestStatus::passed:
            {
                return "PASS";
            }

            case DTestStatus::xpass:
            {
                return "XPASS";
            }

            case DTestStatus::flaky:
            {
                return "FLAKY";
            }

            default:
            {
                return "FAIL";
            }
        }
    }

    /**
     * @brief Gives a module run's table rows: for each test the filter
     *        selected, its result, its number, its name, its descriptor and
     *        its time.
     *
     * @warning Allocates.
     *
     * @param[in]  _run    the module's run.
     * @param[in]  _unit   the unit of the time column.
     * @param[out] _timed  whether any of the tests was timed.
     * @return the rows, each of five cells.
     */
    inline
    std::vector<std::vector<std::string>>
    pipe_table_rows_helper(
        const DModuleRun& _run,
        DTestTimeUnit     _unit,
        bool&             _timed
    )
    {
        const DModuleSpec&                    module = *_run.module;
        std::vector<std::vector<std::string>> rows{};
        std::size_t                           n      = 0;
        std::size_t                           bi     = 0;

        _timed = false;

        // each block's tests
        for (bi = 0; bi < module.blocks.size(); ++bi)
        {
            const DBlockSpec& b  = module.blocks[bi];
            std::size_t       ti = 0;

            // each test the filter selected
            for (ti = 0; ti < b.tests.size(); ++ti)
            {
                const DTestSpec& t = b.tests[ti];
                const DTestRun&  r = _run.blocks[bi][ti];

                // a test the filter left out has no row
                if (!r.selected)
                {
                    continue;
                }

                char took[48] = {0};

                (void)d_test_suite_format_time(r.elapsed_ns,
                                               static_cast<int>(_unit),
                                               took,
                                               sizeof(took));
                ++n;
                _timed = ( (_timed) ||
                           (r.timed) );
                rows.push_back(std::vector<std::string>{
                    run_verdict_word_helper(r),
                    std::to_string(n),
                    pipe_escape(report_text(t.name)),
                    pipe_escape(report_text(t.descriptor)),
                    std::string(took) });
            }
        }

        return rows;
    }

    /**
     * @brief Gives one row of `_cols` cells, each padded to its width; with
     *        `_color` the result cell is in its colour, padded by its plain
     *        width.
     *
     * @warning Allocates.
     *
     * @param[in] _r      the cells.
     * @param[in] _w      the columns' widths.
     * @param[in] _cols   how many columns are shown.
     * @param[in] _color  whether the result is coloured.
     * @return the row, with its newline.
     */
    inline
    std::string
    pipe_table_cells_helper(
        const std::vector<std::string>& _r,
        const std::vector<std::size_t>& _w,
        std::size_t                     _cols,
        bool                            _color
    )
    {
        std::string out{};
        std::size_t k = 0;

        // each cell
        for (k = 0; k < _cols; ++k)
        {
            out += "| ";

            // the result in its colour, padded by its plain width
            if ( (k == 0) &&
                 (_color) )
            {
                out += (_r[0] == "PASS") ? D_TEST_SUITE_SGR_PASS
                     : (_r[0] == "FAIL") ? D_TEST_SUITE_SGR_FAIL
                                         : D_TEST_SUITE_SGR_SKIP;
                out += _r[0];
                out += D_TEST_SUITE_SGR_RESET;
            }
            else
            {
                out += _r[k];
            }

            out.append(_w[k] - cell_width(_r[k]),
                       ' ');
            out += ' ';
        }

        out += "|\n";

        return out;
    }

    /**
     * @brief Gives a report status as the table's word.
     *
     * @param[in] _s  the status.
     * @return "PASS", "FAIL", "SKIP", "ERROR", an outcome's word as the C face
     *         prints it ("XFAIL", "XPASS", "FLAKY", "QUARANTINED",
     *         "UNRESOLVED") or, for pending and the rest, "PENDING".
     */
    inline
    const char*
    report_status_word_helper(
        DTestStatus _s
    )
    {
        switch (_s)
        {
            case DTestStatus::passed:
            {
                return "PASS";
            }

            case DTestStatus::failed:
            {
                return "FAIL";
            }

            case DTestStatus::skipped:
            {
                return "SKIP";
            }

            case DTestStatus::error:
            {
                return "ERROR";
            }

            case DTestStatus::xfail:
            {
                return "XFAIL";
            }

            case DTestStatus::xpass:
            {
                return "XPASS";
            }

            case DTestStatus::flaky:
            {
                return "FLAKY";
            }

            case DTestStatus::quarantined:
            {
                return "QUARANTINED";
            }

            case DTestStatus::unresolved:
            {
                return "UNRESOLVED";
            }

            default:
            {
                return "PENDING";
            }
        }
    }

NS_END  // internal

/**
 * @brief Renders a module's run as a |...| table: RESULT | # | TEST |
 *        DESCRIPTION, a row for each test the filter selected, across every
 *        block.
 *
 * @warning Allocates.
 *
 * @param[in] _run    the module's run (run_module_tests); nothing runs again.
 * @param[in] _unit   the unit of the time column.
 * @param[in] _color  whether each result is in its colour.
 * @return the table.
 *
 * Each RESULT cell is PASS, FAIL, SKIP or NOT RUN, from the run. A timed run
 * adds a TIME column last. The columns are the C face's, so tooling reads
 * both.
 */
inline
std::string
render_run_pipe_table(
    const DModuleRun& _run,
    DTestTimeUnit     _unit  = DTestTimeUnit::automatic,
    bool              _color = false
)
{
    bool                                        timed = false;
    const std::vector<std::vector<std::string>> rows  =
        internal::pipe_table_rows_helper(_run,
                                         _unit,
                                         timed);

    // the columns' widths: the header's, or the widest cell's
    const std::vector<std::string> head{ "RESULT",
                                         "#",
                                         "TEST",
                                         "DESCRIPTION",
                                         "TIME" };
    const std::size_t              cols = (timed) ? 5u : 4u;
    std::vector<std::size_t>       w(5,
                                     0);
    std::size_t                    i = 0;
    std::size_t                    c = 0;

    // each column shown
    for (c = 0; c < cols; ++c)
    {
        w[c] = internal::cell_width(head[c]);

        // its widest cell
        for (i = 0; i < rows.size(); ++i)
        {
            w[c] = (std::max)(w[c],
                            internal::cell_width(rows[i][c]));
        }
    }

    std::string       out{};
    const std::string hdr = internal::pipe_table_cells_helper(head,
                                                              w,
                                                              cols,
                                                              false);

    out += hdr;
    out += internal::pipe_table_rule_helper(hdr);

    // each row
    for (i = 0; i < rows.size(); ++i)
    {
        out += internal::pipe_table_cells_helper(rows[i],
                                                 w,
                                                 cols,
                                                 _color);
    }

    return out;
}

/**
 * @brief Runs a module's tests once (run_module_tests), then renders that
 *        run's table.
 *
 * @warning Allocates.
 *
 * @param[in] _module  the module.
 * @return the table.
 *
 * A caller that has run them already renders its run with
 * render_run_pipe_table, so nothing runs twice.
 */
inline
std::string
render_spec_pipe_table(
    const DModuleSpec& _module
)
{
    return render_run_pipe_table(run_module_tests(_module));
}

/**
 * @brief Renders a DTestReport already filled (module > units > checks) as a
 *        |...| table: MODULE | UNIT | RESULT | CHECK, a row for each check.
 *
 * @warning Allocates.
 *
 * @param[in] _report  the report; nothing runs.
 * @return the table.
 */
inline
std::string
render_report_pipe_table(
    const DTestReport& _report
)
{
    std::vector<std::string> mods{};
    std::vector<std::string> units{};
    std::vector<std::string> results{};
    std::vector<std::string> checks{};
    std::size_t              mi = 0;

    // each module's units' checks, a row each
    for (mi = 0; mi < _report.modules.size(); ++mi)
    {
        const DReportModule& m  = _report.modules[mi];
        std::size_t          ui = 0;

        // each unit
        for (ui = 0; ui < m.units.size(); ++ui)
        {
            const DReportUnit& u  = m.units[ui];
            std::size_t        ci = 0;

            // each check
            for (ci = 0; ci < u.checks.size(); ++ci)
            {
                const DReportCheck& c = u.checks[ci];

                mods.push_back(pipe_escape(m.name));
                units.push_back(pipe_escape(u.name));
                results.push_back(
                    internal::report_status_word_helper(c.status));
                checks.push_back(pipe_escape(c.description));
            }
        }
    }

    const std::string h_mod  = "MODULE";
    const std::string h_unit = "UNIT";
    const std::string h_res  = "RESULT";
    const std::string h_chk  = "CHECK";
    std::size_t       w_mod  = h_mod.size();
    std::size_t       w_unit = h_unit.size();
    std::size_t       w_res  = h_res.size();
    std::size_t       w_chk  = h_chk.size();
    std::size_t       i      = 0;

    // each column's widest cell
    for (i = 0; i < results.size(); ++i)
    {
        w_mod  = (std::max)(w_mod,
                          internal::cell_width(mods[i]));
        w_unit = (std::max)(w_unit,
                          internal::cell_width(units[i]));
        w_res  = (std::max)(w_res,
                          internal::cell_width(results[i]));
        w_chk  = (std::max)(w_chk,
                          internal::cell_width(checks[i]));
    }

    std::string       out{};
    const std::string hdr = internal::pipe_table_row_helper(h_mod,
                                                            w_mod,
                                                            h_unit,
                                                            w_unit,
                                                            h_res,
                                                            w_res,
                                                            h_chk,
                                                            w_chk);

    out += hdr;
    out += internal::pipe_table_rule_helper(hdr);

    // each row
    for (i = 0; i < results.size(); ++i)
    {
        out += internal::pipe_table_row_helper(mods[i],
                                               w_mod,
                                               units[i],
                                               w_unit,
                                               results[i],
                                               w_res,
                                               checks[i],
                                               w_chk);
    }

    return out;
}

NS_INTERNAL

    /**
     * @brief Writes a module's |...| results table where the console report
     *        goes, under a caption line, so it is easy to find in (and to cut
     *        back out of) the console's stream.
     *
     * @warning Allocates.
     *
     * @param[in] _run   the module's run.
     * @param[in] _opts  the options: nothing is written when they ask for no
     *                   table, or no test is selected.
     *
     * The one seam through which the entry points write it.
     */
    inline
    void
    emit_spec_pipe_table(
        const DModuleRun&     _run,
        const DTestOptionSet& _opts
    )
    {
        // no table asked for, or no test selected to put in one
        if ( (!show_table(_opts)) ||
             (!run_selected(_run)) )
        {
            return;
        }

        std::FILE* const   to     = (report_console(_opts) != nullptr)
                                        ? report_console(_opts)
                                        : stdout;
        const bool         paint  =
            d_test_suite_color_on(static_cast<int>(color(_opts)),
                                  to,
                                  report_ostream(_opts));
        const DModuleSpec& module = *_run.module;
        const std::string  table  = render_run_pipe_table(_run,
                                                          time_unit(_opts),
                                                          paint);

        write_reportf(_opts,
                      stdout,
                      "\n|-- results table (%s) --|\n",
                      (module.name != nullptr) ? module.name : "");
        write_report(_opts,
                     stdout,
                     table.data(),
                     table.size());

        return;
    }

    /**
     * @brief emit_spec_pipe_table, as the framework's defaults say.
     *
     * @warning Allocates.
     *
     * @param[in] _run  the module's run.
     */
    inline
    void
    emit_spec_pipe_table(
        const DModuleRun& _run
    )
    {
        emit_spec_pipe_table(_run,
                             default_test_options());

        return;
    }

NS_END  // internal


//==============================================================================
// 11.  THE ENTRY POINTS
//==============================================================================

// 11.1   The flow
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Adds a module run's counts to a C face summary, as the C face
     *        counts its own: the tests the filter selected, by verdict and
     *        by outcome (test_marks.h), their checks, the checks that
     *        rewrote their expected text, and their time.
     *
     * @param[in]     _run      the module's run.
     * @param[in,out] _summary  the summary.
     */
    inline
    void
    tally_run(
        const DModuleRun& _run,
        dj_test_summary&  _summary
    )
    {
        std::size_t bi = 0;

        _summary.modules += (run_selected(_run)) ? 1u : 0u;

        // each block's tests
        for (bi = 0; bi < _run.blocks.size(); ++bi)
        {
            std::size_t ti = 0;

            // each test the filter selected
            for (ti = 0; ti < _run.blocks[bi].size(); ++ti)
            {
                const DTestRun& r = _run.blocks[bi][ti];

                // a test the filter left out
                if (!r.selected)
                {
                    continue;
                }

                ++_summary.tests;
                _summary.checks         += r.checks;
                _summary.checks_failed  += r.checks_failed;
                _summary.checks_updated += r.checks_updated;
                _summary.elapsed_ns     += r.elapsed_ns;

                // by verdict; a skip of any kind is a skip, its outcome
                // counted with it
                if (r.not_run)
                {
                    ++_summary.tests_not_run;
                }
                else if (test_status_skips(r.status))
                {
                    ++_summary.tests_skipped;
                    _summary.tests_xfail +=
                        (r.outcome == D_TEST_OUTCOME_XFAIL) ? 1u : 0u;
                    _summary.tests_unsup +=
                        (r.outcome == D_TEST_OUTCOME_UNSUPPORTED) ? 1u : 0u;
                    _summary.tests_quarantined +=
                        (r.outcome == D_TEST_OUTCOME_QUARANTINED) ? 1u : 0u;
                }
                else if (r.status == DTestStatus::failed)
                {
                    ++_summary.tests_failed;
                }

                // an unexpected pass, a flaky test, failed or let through,
                // and an unresolved one, skipped or failed
                _summary.tests_xpass +=
                    (r.outcome == D_TEST_OUTCOME_XPASS) ? 1u : 0u;
                _summary.tests_flaky +=
                    (r.outcome == D_TEST_OUTCOME_FLAKY) ? 1u : 0u;
                _summary.tests_unresolved +=
                    (r.outcome == D_TEST_OUTCOME_UNRESOLVED) ? 1u : 0u;
            }
        }

        return;
    }

    /**
     * @brief Adds one run's summary to the runs' total, its outcomes'
     *        counts with the rest.
     *
     * @param[in,out] _total    the total.
     * @param[in]     _summary  the run's summary.
     */
    inline
    void
    summary_add(
        dj_test_summary&       _total,
        const dj_test_summary& _summary
    )
    {
        _total.modules        += _summary.modules;
        _total.tests          += _summary.tests;
        _total.tests_failed   += _summary.tests_failed;
        _total.tests_skipped  += _summary.tests_skipped;
        _total.tests_not_run  += _summary.tests_not_run;
        _total.checks         += _summary.checks;
        _total.checks_failed  += _summary.checks_failed;
        _total.checks_updated += _summary.checks_updated;
        _total.elapsed_ns     += _summary.elapsed_ns;
        _total.tests_xfail    += _summary.tests_xfail;
        _total.tests_xpass    += _summary.tests_xpass;
        _total.tests_unsup    += _summary.tests_unsup;
        _total.tests_flaky    += _summary.tests_flaky;
        _total.tests_quarantined += _summary.tests_quarantined;
        _total.tests_unresolved  += _summary.tests_unresolved;
        _total.tests_unfocused   += _summary.tests_unfocused;
        _total.tests_focus_forbidden += _summary.tests_focus_forbidden;

        return;
    }

    /**
     * @brief Says whether the console report is in colour, as the options ask
     *        and where it goes (d_test_suite_color_on).
     *
     * @param[in] _opts  the options.
     * @return `true` when it is.
     */
    inline
    bool
    colored(
        const DTestOptionSet& _opts
    )
    {
        return d_test_suite_color_on(
            static_cast<int>(color(_opts)),
            (report_console(_opts) != nullptr) ? report_console(_opts)
                                               : stdout,
            report_ostream(_opts));
    }

    /**
     * @brief Writes the closing note of a run that asked for leak checks and
     *        had no checker to make them, as the C face's summary says it.
     *
     * @param[in] _opts       the options.
     * @param[in] _unchecked  whether the run's tests went unchecked; `false`
     *                        writes nothing.
     */
    inline
    void
    note_leaks(
        const DTestOptionSet& _opts,
        bool                  _unchecked
    )
    {
        // checked, or not asked
        if (!_unchecked)
        {
            return;
        }

#if defined(_WIN32)
        write_reportf(_opts,
                      stdout,
                      "  leaks:   not checked: no leak checker (build with "
                      "MSVC's debug runtime,\n           /MDd or /MTd)\n");
#else
        write_reportf(_opts,
                      stdout,
                      "  leaks:   not checked: no leak checker (run under "
                      "valgrind, or build\n           with -fsanitize="
                      "address or leak)\n");
#endif  // _WIN32

        return;
    }

    /**
     * @brief Writes the closing note of a run whose checks rewrote expected
     *        texts, as the C face writes it.
     *
     * @param[in] _opts     the options.
     * @param[in] _updated  how many texts were rewritten; 0 writes nothing.
     */
    inline
    void
    note_updates(
        const DTestOptionSet& _opts,
        std::size_t           _updated
    )
    {
        // nothing rewritten, nothing to note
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

    /**
     * @brief Readies a run's line of marks where its console report goes, as
     *        the C face readies its own (c/test_suite.h, 3.17).
     *
     * @param[out] _progress  the line.
     * @param[in]  _opts      the options.
     */
    inline
    void
    progress_begin(
        dj_test_progress&     _progress,
        const DTestOptionSet& _opts
    )
    {
        dj_test_suite_options c{};
        const bool            console =
            ( (static_cast<unsigned>(_opts.sinks) &
               static_cast<unsigned>(DTestSink::console)) != 0u );

        d_test_suite_options_init(&c);
        c.progress = run_progress(_opts);
        c.color    = static_cast<int>(color(_opts));
        c.ostream  = report_ostream(_opts);
        c.stream   = (report_console(_opts) != nullptr) ? report_console(_opts)
                                                        : stdout;
        c.output   = (console) ? nullptr : D_TEST_SUITE_OUTPUT_NONE;
        d_test_progress_begin(&_progress,
                              &c);

        return;
    }

    /**
     * @brief Lists a run's slowest tests, slowest first, the run's order
     *        breaking ties, as the C face lists them: as many as the options
     *        ask, of those it timed.
     *
     * @warning Allocates.
     *
     * @param[in] _opts  the options.
     * @param[in] _each  the run's modules' runs.
     */
    inline
    void
    note_slowest(
        const DTestOptionSet&          _opts,
        const std::vector<DModuleRun>& _each
    )
    {
        // DTestSlow
        //   struct: a timed test: its time and its path.
        struct DTestSlow
        {
            double      ns;
            std::string path;
        };

        std::vector<DTestSlow> slow{};

        // none asked
        if (run_durations(_opts) == 0u)
        {
            return;
        }

        // each timed test, in the run's order
        for (const DModuleRun& run : _each)
        {
            std::size_t bi = 0;

            for (bi = 0; bi < run.blocks.size(); ++bi)
            {
                const DBlockSpec& b  = run.module->blocks[bi];
                std::size_t       ti = 0;

                for (ti = 0; ti < run.blocks[bi].size(); ++ti)
                {
                    const DTestRun& test = run.blocks[bi][ti];

                    if ( (test.selected)  &&
                         (test.timed)     &&
                         (!test.not_run) )
                    {
                        slow.push_back({ test.elapsed_ns,
                                         std::string(run.module->name) +
                                             "/" + b.name + "/" +
                                             b.tests[ti].name });
                    }
                }
            }
        }

        std::stable_sort(slow.begin(),
                         slow.end(),
                         [](const DTestSlow& _a,
                            const DTestSlow& _b)
                         {
                             return (_a.ns > _b.ns);
                         });

        const std::size_t listed = (slow.size() < run_durations(_opts))
                                       ? slow.size()
                                       : run_durations(_opts);
        std::size_t       i      = 0;

        write_reportf(_opts,
                      stdout,
                      "\n-- slowest %lu --\n",
                      static_cast<unsigned long>(listed));

        // each, its time in a column
        for (i = 0; i < listed; ++i)
        {
            char time[48] = {0};

            (void)d_test_suite_format_time(slow[i].ns,
                                           static_cast<int>(time_unit(_opts)),
                                           time,
                                           sizeof(time));
            write_reportf(_opts,
                          stdout,
                          "  %12s  %s\n",
                          time,
                          slow[i].path.c_str());
        }

        return;
    }

    /**
     * @brief Writes focus's notes, as the C face's summary says them: the
     *        tests it left out, and the tests tagged focus in a run that
     *        forbids it.
     *
     * @param[in] _opts     the options.
     * @param[in] _summary  the run's counts.
     */
    inline
    void
    note_focus(
        const DTestOptionSet&  _opts,
        const dj_test_summary& _summary
    )
    {
        // the tests it left out
        if (_summary.tests_unfocused != 0u)
        {
            write_reportf(_opts,
                          stdout,
                          "  focus:   %lu %s left out: only the tests tagged "
                          "focus ran\n",
                          static_cast<unsigned long>(_summary.tests_unfocused),
                          (_summary.tests_unfocused == 1u) ? "test"
                                                           : "tests");
        }

        // focus where it is forbidden
        if (_summary.tests_focus_forbidden != 0u)
        {
            write_reportf(_opts,
                          stdout,
                          "  focus:   %lu %s tagged focus, which this run "
                          "forbids: it fails\n",
                          static_cast<unsigned long>(
                              _summary.tests_focus_forbidden),
                          (_summary.tests_focus_forbidden == 1u) ? "test"
                                                                 : "tests");
        }

        return;
    }

    /**
     * @brief Writes a shard's note, as the C face's summary says it: which
     *        shard the run was, and the tests left to the others.
     *
     * @param[in] _opts     the options.
     * @param[in] _shard    the shard, or `nullptr` for the whole run.
     * @param[in] _summary  the run's counts.
     */
    inline
    void
    note_shard(
        const DTestOptionSet&  _opts,
        const dj_test_shard*   _shard,
        const dj_test_summary& _summary
    )
    {
        char how[128] = {0};

        // the whole run
        if (_shard == nullptr)
        {
            return;
        }

        (void)d_test_shard_describe(_shard,
                                    how,
                                    sizeof(how));
        write_reportf(_opts,
                      stdout,
                      "  shard:   %s: %lu %s the other shards'\n",
                      how,
                      static_cast<unsigned long>(_summary.tests_other_shards),
                      (_summary.tests_other_shards == 1u) ? "test is"
                                                          : "tests are");

        return;
    }

    /**
     * @brief Writes a repeated run's totals, as the C face writes them.
     *
     * @param[in] _opts    the options.
     * @param[in] _total   the runs' summed counts.
     * @param[in] _runs    how many runs ran.
     * @param[in] _failed  how many of them failed.
     */
    inline
    void
    write_runs(
        const DTestOptionSet&  _opts,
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
            write_reportf(_opts,
                          stdout,
                          "  time:    %s\n",
                          text);
        }

        write_reportf(_opts,
                      stdout,
                      "  result:  %s%s%s\n",
                      (paint) ? sgr : "",
                      (passed) ? "PASSED" : "FAILED",
                      (paint) ? D_TEST_SUITE_SGR_RESET : "");

        return;
    }

    /**
     * @brief Gives a run's tests that passed and failed, as the session's end
     *        tells them: a skipped test, one not run and one left out are
     *        neither.
     *
     * @param[in] _runs  the run's modules' runs.
     * @return the counts.
     */
    inline
    dj_test_suite_event_session
    session_counts(
        const std::vector<DModuleRun>& _runs
    )
    {
        dj_test_suite_event_session counts = { 0, 0 };
        std::size_t                 m      = 0;

        // each module's blocks' tests
        for (m = 0; m < _runs.size(); ++m)
        {
            std::size_t bi = 0;

            // each block
            for (bi = 0; bi < _runs[m].blocks.size(); ++bi)
            {
                std::size_t ti = 0;

                // each test
                for (ti = 0; ti < _runs[m].blocks[bi].size(); ++ti)
                {
                    const DTestRun& r = _runs[m].blocks[bi][ti];

                    // neither passed nor failed: a skip of any kind
                    if ( (!r.selected)  ||
                         (r.not_run)    ||
                         (test_status_skips(r.status)) )
                    {
                        continue;
                    }

                    // failed, or passed
                    if (r.status == DTestStatus::failed)
                    {
                        ++counts.failed;
                    }
                    else
                    {
                        ++counts.passed;
                    }
                }
            }
        }

        return counts;
    }

    /**
     * @brief Makes the run's JUnit report, when the options ask for one, and
     *        binds it to `_told` as the run's own listener, told in a quiet
     *        run.
     *
     * @warning Allocates.
     *
     * @param[in]     _opts        the options.
     * @param[in]     _listeners   the caller's listeners, or `nullptr`.
     * @param[in,out] _told        the run's listeners.
     * @param[out]    _unreported  set when a report asked for could not be
     *                             made.
     * @return the report, or `nullptr` for none; the caller frees it.
     *
     * A report that cannot be made, or a build with no listeners to bind it
     * by (all three kinds are needed), is an error written to stderr, and the
     * run goes on without it.
     */
    inline
    dj_test_junit*
    run_junit(
        const DTestOptionSet& _opts,
        const DTestListeners* _listeners,
        DTestListeners&       _told,
        bool&                 _unreported
    )
    {
        dj_test_junit* junit = nullptr;

        // none asked for
        if (report_junit(_opts).empty())
        {
            return nullptr;
        }

        junit = d_test_junit_new(report_junit(_opts).c_str());

        // it could not be made
        if (junit == nullptr)
        {
            std::fprintf(stderr,
                         "error: could not make the JUnit report "
                         "'%s'\n",
                         report_junit(_opts).c_str());
            _unreported = true;
        }
        // all three, or the build has no listeners to bind it by
        else if ( (_told.own(D_TEST_EVENT_TEST_END,
                             &d_test_junit_listen,
                             junit) == 0)  ||
                  (_told.own(D_TEST_EVENT_CHECK_FAILED,
                             &d_test_junit_listen,
                             junit) == 0)  ||
                  (_told.own(D_TEST_EVENT_SESSION_END,
                             &d_test_junit_listen,
                             junit) == 0) )
        {
            std::fprintf(stderr,
                         "error: the JUnit report '%s' needs the "
                         "listeners (D_CFG_TEST_LISTENERS 1)\n",
                         report_junit(_opts).c_str());
            d_test_junit_free(junit);
            junit       = nullptr;
            _told       = (_listeners != nullptr) ? *_listeners
                                                  : DTestListeners();
            _unreported = true;
        }

        return junit;
    }

    /**
     * @brief Makes the run's TAP or JSON stream, when the options ask for
     *        one, and binds it to `_told` as the run's own listener, told in
     *        a quiet run, as the C face binds it.
     *
     * @warning Allocates.
     *
     * @param[in]     _path        the stream's path, or empty for none.
     * @param[in]     _format      D_TEST_STREAM_TAP or D_TEST_STREAM_JSON.
     * @param[in,out] _told        the run's listeners.
     * @param[out]    _unreported  set when a stream asked for could not be
     *                             made.
     * @return the stream, or `nullptr` for none; the caller frees it.
     *
     * A stream that cannot be made, or a build with no listeners to bind it
     * by, is an error written to stderr, and the run goes on without it; the
     * kinds bound before the one that failed then still hold a stream that
     * writes nothing until a session starts, so the caller frees it only
     * after the run.
     */
    inline
    dj_test_stream*
    run_stream(
        const std::string& _path,
        int                _format,
        DTestListeners&    _told,
        bool&              _unreported
    )
    {
        int         kinds[8] = {};
        std::size_t count    = 0;
        std::size_t k        = 0;
        bool        bound    = true;

        // none asked for
        if (_path.empty())
        {
            return nullptr;
        }

        dj_test_stream* const stream = d_test_stream_new(_path.c_str(),
                                                         _format);

        // it could not be made
        if (stream == nullptr)
        {
            std::fprintf(stderr,
                         "error: could not make the %s stream '%s'\n",
                         (_format == D_TEST_STREAM_TAP) ? "TAP" : "JSON",
                         _path.c_str());
            _unreported = true;

            return nullptr;
        }

        count = d_test_stream_kinds(_format,
                                    kinds);

        // each kind, or the build has no listeners to bind it by
        for (k = 0; k < count; ++k)
        {
            bound = ( (bound) &&
                      (_told.own(kinds[k],
                                 &d_test_stream_listen,
                                 stream) != 0) );
        }

        if (!bound)
        {
            std::fprintf(stderr,
                         "error: the %s stream '%s' needs the listeners "
                         "(D_CFG_TEST_LISTENERS 1)\n",
                         (_format == D_TEST_STREAM_TAP) ? "TAP" : "JSON",
                         _path.c_str());
            _unreported = true;
        }

        return stream;
    }

    /**
     * @brief Shows a run's modules: the six-kind tree, described (one
     *        module) or summed (a suite); the report, with its PDF when one
     *        is asked for; and each module's |...| table.
     *
     * @warning Allocates.
     *
     * @param[in] _each              the modules' runs.
     * @param[in] _modules           the modules.
     * @param[in] _one               whether it is one module's run.
     * @param[in] _suite_name        a suite's name.
     * @param[in] _suite_descriptor  a suite's descriptor.
     * @param[in] _title             the report's title.
     * @param[in] _subtitle          its subtitle, or `nullptr`.
     * @param[in] _pdf               the PDF's path, or `nullptr`.
     * @param[in] _opts              the options.
     * @return the report's exit code.
     */
    inline
    int
    run_views(
        const std::vector<DModuleRun>&         _each,
        const std::vector<const DModuleSpec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const char*                            _pdf,
        const DTestOptionSet&                  _opts
    )
    {
        // view 1: the six-kind tree
        if (_one)
        {
            const DModuleSpec& module = *_modules[0];
            DEnrichedTree      tree   =
                build_enriched_tree(module.name,
                                    (module.descriptor != nullptr)
                                        ? module.descriptor : "",
                                    _each);

            describe_tree(tree,
                          _opts);
        }
        else
        {
            DEnrichedTree tree = build_enriched_tree(_suite_name,
                                                     _suite_descriptor,
                                                     _each);

            tree_summary(tree,
                         _opts);
        }

        // view 2: the report, and its PDF when one is asked for
        DReportBuilder rb(_opts);

        rb.set_title(_title);

        // a subtitle, when given
        if (_subtitle != nullptr)
        {
            rb.set_subtitle(_subtitle);
        }

        const char* const description = (_one) ? _modules[0]->descriptor
                                               : _suite_descriptor;

        rb.set_description((description != nullptr) ? description : "");

        // a PDF, when asked for
        if (_pdf != nullptr)
        {
            rb.use_pdf(_pdf);
        }

        std::size_t m = 0;

        // each module's report and |...| table
        for (m = 0; m < _each.size(); ++m)
        {
            drive_report(rb,
                         _each[m]);
            emit_spec_pipe_table(_each[m],
                                 _opts);
        }

        return rb.finish();
    }

    /**
     * @brief Moves the numbers of an order whose things hold a test that
     *        failed last time to its front, each group in its order, as the
     *        C face moves them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _order  the order.
     * @param[in]     _first  the state the failures are read from, or
     *                        `nullptr` for none.
     * @param[in]     _scope  the scope: "" for a run's modules, the module's
     *                        name for its blocks, module/block for tests.
     * @param[in]     _name   the name of the thing a number numbers.
     */
    template<typename _Name>
    void
    failures_first(
        std::vector<std::size_t>& _order,
        const dj_test_state*      _first,
        const std::string&        _scope,
        _Name                     _name
    )
    {
        // no failure to put first
        if (_first == nullptr)
        {
            return;
        }

        (void)std::stable_partition(
            _order.begin(),
            _order.end(),
            [&](std::size_t _n)
            {
                const char* const name = _name(_n);
                const std::string text = (name != nullptr) ? name : "";
                const std::string path = (_scope.empty())
                                             ? text
                                             : _scope + "/" + text;

                return d_test_state_failed_at(_first,
                                              path.c_str());
            });

        return;
    }

    /**
     * @brief Copies a run's specs in its order: the modules, each module's
     *        blocks and each block's tests, shuffled as the C face orders
     *        them for the same seed (d_test_order), then, with a
     *        failed-first state, those holding last time's failures first.
     *
     * @warning Allocates.
     *
     * @param[in]  _modules  the specs, as written.
     * @param[in]  _seed     the seed; 0 for as written.
     * @param[in]  _first    the state for a failed-first order, or
     *                       `nullptr`.
     * @param[out] _store    receives the copies, which the result points
     *                       into, so it must outlive the result.
     * @param[out] _places   receives where each copy came from, or
     *                       `nullptr`.
     * @return a pointer to each copy, in the run's order.
     */
    inline
    std::vector<const DModuleSpec*>
    arranged_modules(
        const std::vector<const DModuleSpec*>& _modules,
        re_std::uint32_t                       _seed,
        const dj_test_state*                   _first,
        std::vector<DModuleSpec>&              _store,
        std::vector<DTestArranged>*            _places = nullptr
    )
    {
        std::vector<std::size_t>        modules(_modules.size());
        std::vector<const DModuleSpec*> out{};
        std::size_t                     m = 0;

        d_test_order(modules.data(),
                     modules.size(),
                     _seed,
                     "");
        failures_first(modules,
                       _first,
                       std::string(),
                       [&](std::size_t _n)
                       {
                           return _modules[_n]->name;
                       });
        _store.clear();
        _store.reserve(_modules.size());

        if (_places != nullptr)
        {
            _places->assign(_modules.size(),
                            DTestArranged{});
        }

        // each module, its blocks and their tests in their own orders
        for (m = 0; m < _modules.size(); ++m)
        {
            const DModuleSpec&       written = *_modules[modules[m]];
            DModuleSpec              copy    = written;
            std::vector<std::size_t> blocks(written.blocks.size());
            std::size_t              b       = 0;

            d_test_order(blocks.data(),
                         blocks.size(),
                         _seed,
                         written.name);
            failures_first(blocks,
                           _first,
                           std::string(written.name),
                           [&](std::size_t _n)
                           {
                               return written.blocks[_n].name;
                           });

            for (b = 0; b < blocks.size(); ++b)
            {
                const DBlockSpec&        block = written.blocks[blocks[b]];
                const std::string        scope = std::string(written.name) +
                                                 "/" + block.name;
                std::vector<std::size_t> tests(block.tests.size());
                std::size_t              i     = 0;

                d_test_order(tests.data(),
                             tests.size(),
                             _seed,
                             scope.c_str());
                failures_first(tests,
                               _first,
                               scope,
                               [&](std::size_t _n)
                               {
                                   return block.tests[_n].name;
                               });
                copy.blocks[b] = block;

                for (i = 0; i < tests.size(); ++i)
                {
                    copy.blocks[b].tests[i] = block.tests[tests[i]];
                }

                if (_places != nullptr)
                {
                    (*_places)[m].blocks.push_back(blocks[b]);
                    (*_places)[m].tests.push_back(tests);
                }
            }

            if (_places != nullptr)
            {
                (*_places)[m].module = modules[m];
            }

            _store.push_back(copy);
        }

        // the copies' addresses, once they no longer move
        for (m = 0; m < _store.size(); ++m)
        {
            out.push_back(&_store[m]);
        }

        return out;
    }

    /**
     * @brief The state a run's rerun takes its tests from: the run's own,
     *        when the options ask for a rerun and it holds a failure.
     *
     * @param[in] _opts   the options.
     * @param[in] _state  the run's state, or `nullptr`.
     * @return the state, or `nullptr` when the run takes every test.
     */
    inline
    const dj_test_state*
    run_rerun_of(
        const DTestOptionSet& _opts,
        const dj_test_state*  _state
    )
    {
        return ( (run_rerun_failed(_opts)) &&
                 (d_test_state_failures(_state) != 0u) ) ? _state : nullptr;
    }

    /**
     * @brief The state a run takes a failed-first order from: the run's own,
     *        when the options ask for one and it holds a failure.
     *
     * @param[in] _opts   the options.
     * @param[in] _state  the run's state, or `nullptr`.
     * @return the state, or `nullptr` for the run's own order.
     */
    inline
    const dj_test_state*
    run_first_of(
        const DTestOptionSet& _opts,
        const dj_test_state*  _state
    )
    {
        return ( (run_failed_first(_opts)) &&
                 (d_test_state_failures(_state) != 0u) ) ? _state : nullptr;
    }

    /**
     * @brief Says before a run's first test what its state file changes, as
     *        the C face says it: a rerun of last time's failures, every test
     *        since none failed, or the failures first.
     *
     * @param[in] _opts   the options.
     * @param[in] _state  the run's state, or `nullptr`.
     */
    inline
    void
    write_memory_note(
        const DTestOptionSet& _opts,
        const dj_test_state*  _state
    )
    {
        const std::size_t failures = d_test_state_failures(_state);
        const char* const tests    = (failures == 1u) ? "test" : "tests";
        const char* const path     = run_state(_opts).c_str();

        // nothing asked of the state
        if ( (_state == nullptr) ||
             ( (!run_rerun_failed(_opts)) &&
               (!run_failed_first(_opts)) ) )
        {
            return;
        }

        if ( (run_rerun_failed(_opts)) &&
             (failures == 0u) )
        {
            write_reportf(_opts,
                          stdout,
                          "no test failed last time (%s): running every "
                          "test\n",
                          path);
        }
        else if (run_rerun_failed(_opts))
        {
            write_reportf(_opts,
                          stdout,
                          "rerunning the %lu %s that failed last time "
                          "(%s)\n",
                          static_cast<unsigned long>(failures),
                          tests,
                          path);
        }
        else if (failures != 0u)
        {
            write_reportf(_opts,
                          stdout,
                          "running first the %lu %s that failed last time "
                          "(%s)\n",
                          static_cast<unsigned long>(failures),
                          tests,
                          path);
        }

        return;
    }

    /**
     * @brief The seed of one run of a repeated shuffled run, as the C face
     *        gives it: the first run's, then each next one, never 0.
     *
     * @param[in] _first  the first run's seed; 0 for as written.
     * @param[in] _n      the run's place, from 0.
     * @return the run's seed; 0 when the run is not shuffled.
     */
    inline
    re_std::uint32_t
    run_seed_of(
        re_std::uint32_t _first,
        std::size_t      _n
    )
    {
        const re_std::uint32_t seed =
            static_cast<re_std::uint32_t>(_first +
                                          static_cast<re_std::uint32_t>(_n));

        // as written
        if (_first == 0u)
        {
            return 0u;
        }

        return (seed != 0u) ? seed : 1u;
    }

    /**
     * @brief Names one test of a list: its path, or its JSON object, a comma
     *        before each but the first (c/test_suite.h, 3.18).
     *
     * @warning Allocates.
     *
     * @param[in]     _opts    the options: the list's format, and where the
     *                         report goes.
     * @param[in]     _module  the module.
     * @param[in]     _block   the block.
     * @param[in]     _test    the test.
     * @param[in]     _tags    its tags, its block's and module's with them.
     * @param[in,out] _named   the tests named so far.
     * @return `false` when memory ran out for its object.
     */
    inline
    bool
    list_name(
        const DTestOptionSet& _opts,
        const DModuleSpec&    _module,
        const DBlockSpec&     _block,
        const DTestSpec&      _test,
        const std::string&    _tags,
        std::size_t&          _named
    )
    {
        // a path a line
        if (run_list_format(_opts) != D_TEST_SUITE_LIST_JSON)
        {
            write_reportf(_opts,
                          stdout,
                          "%s\n",
                          test_path_of(_module,
                                       _block,
                                       _test).c_str());

            return true;
        }

        char* const json = d_test_list_json(_module.name,
                                            _block.name,
                                            _test.name,
                                            _test.descriptor,
                                            _tags.c_str(),
                                            _test.timeout_ms,
                                            _test.file,
                                            _test.line);

        // no memory for its object
        if (json == nullptr)
        {
            return false;
        }

        write_reportf(_opts,
                      stdout,
                      "%s%s",
                      (_named != 0u) ? ",\n" : "",
                      json);
        ++_named;
        std::free(json);

        return true;
    }

    /**
     * @brief Names the tests a run would run, in its first run's order,
     *        where the report goes, a path a line or as a JSON document, and
     *        runs none; a shard's list names its own tests only; a seed the
     *        clock chose goes to stderr, so the list stays paths, as the C
     *        face lists them.
     *
     * @warning Allocates.
     *
     * @param[in] _modules  the specs, as written.
     * @param[in] _seed     the first run's seed; 0 for as written.
     * @param[in] _opts     the options: the filter, what a state file
     *                      changes, and where the report goes.
     * @param[in] _state    the results remembered between runs, or
     *                      `nullptr`.
     * @return 0, or D_TEST_SUITE_EXIT_ERROR when the shard was refused or
     *         memory ran out.
     */
    inline
    int
    list_specs(
        const std::vector<const DModuleSpec*>& _modules,
        re_std::uint32_t                       _seed,
        const DTestOptionSet&                  _opts,
        const dj_test_state*                   _state
    )
    {
        const dj_test_state* const            rerun =
            run_rerun_of(_opts,
                         _state);
        const dj_test_state* const            first =
            run_first_of(_opts,
                         _state);
        std::vector<DModuleSpec>              store{};
        const std::vector<const DModuleSpec*> order =
            ( (_seed != 0u) ||
              (first != nullptr) ) ? arranged_modules(_modules,
                                                      _seed,
                                                      first,
                                                      store)
                                   : _modules;
        const bool                            focus =
            ( (!run_focus_fails(_opts)) &&
              (test_focus_count(_modules,
                                _opts,
                                rerun) != 0u) );
        std::size_t                           m     = 0;
        std::size_t                           named = 0;
        bool                                  kept  = true;
        dj_test_shard*                        shard = nullptr;

        // a shard's share, planned over the tests as written
        if (!test_shard_plan(shard,
                             _modules,
                             _opts,
                             rerun,
                             focus,
                             _state))
        {
            d_test_shard_free(shard);
            flush_report(_opts);

            return D_TEST_SUITE_EXIT_ERROR;
        }

        // a JSON list's first line
        if (run_list_format(_opts) == D_TEST_SUITE_LIST_JSON)
        {
            write_reportf(_opts,
                          stdout,
                          "%s\n",
                          D_TEST_SUITE_LIST_JSON_HEAD);
        }

        // each module, block and test the filter picks, focus leaves, and
        // the shard takes
        for (m = 0; m < order.size(); ++m)
        {
            const DModuleSpec& module = *order[m];
            std::size_t        b      = 0;

            for (b = 0; b < module.blocks.size(); ++b)
            {
                const DBlockSpec& block = module.blocks[b];
                std::size_t       i     = 0;

                for (i = 0; i < block.tests.size(); ++i)
                {
                    const std::string tags = test_tags(module.tags,
                                                       block.tags,
                                                       block.tests[i].tags);

                    if ( (test_selected(run_filter(_opts),
                                        module.name,
                                        block.name,
                                        block.tests[i].name,
                                        rerun,
                                        tags.c_str()))  &&
                         ( (!focus) ||
                           (test_focused(tags)) )       &&
                         (d_test_shard_takes(shard,
                                             test_path_of(module,
                                                          block,
                                                          block.tests[i])
                                                 .c_str())) )
                    {
                        kept = ( (list_name(_opts,
                                            module,
                                            block,
                                            block.tests[i],
                                            tags,
                                            named)) &&
                                 (kept) );
                    }
                }
            }
        }

        // a JSON list's last line
        if (run_list_format(_opts) == D_TEST_SUITE_LIST_JSON)
        {
            write_reportf(_opts,
                          stdout,
                          "%s%s\n",
                          (named != 0u) ? "\n" : "",
                          D_TEST_SUITE_LIST_JSON_TAIL);
        }

        d_test_shard_free(shard);
        flush_report(_opts);

        // a seed the clock chose, said where the list is not
        if ( (_seed != 0u) &&
             (run_seed(_opts) == 0u) )
        {
            std::fprintf(stderr,
                         "shuffled with seed %lu (--seed=%lu lists this "
                         "order again)\n",
                         static_cast<unsigned long>(_seed),
                         static_cast<unsigned long>(_seed));
        }

        return (kept) ? 0 : D_TEST_SUITE_EXIT_ERROR;
    }

    /**
     * @brief Prints the names a run's list holds that no probe has, as
     *        list_probes gives them.
     *
     * @param[in] _opts    the options: where the report goes.
     * @param[in] _list    the list.
     * @param[in] _answer  "assumed" or "denied".
     * @param[in] _skip    a list whose names are printed already.
     */
    inline
    void
    list_probes_named(
        const DTestOptionSet& _opts,
        const std::string&    _list,
        const char*           _answer,
        const std::string&    _skip
    )
    {
        std::size_t at = 0;

        // each word of the list
        while (at < _list.size())
        {
            const std::size_t end  = _list.find_first_of(" ,",
                                                         at);
            const std::string name = _list.substr(at,
                                                  (end == std::string::npos)
                                                      ? std::string::npos
                                                      : end - at);

            // a name, no probe's, not printed already
            if ( (!name.empty())                               &&
                 (d_test_probe_find(name.c_str()) == nullptr)  &&
                 (!d_test_has_tag(_skip.c_str(),
                                  name.c_str(),
                                  name.size())) )
            {
                write_reportf(_opts,
                              stdout,
                              "%-18s %-8s %s\n",
                              name.c_str(),
                              _answer,
                              "no probe of that name");
            }

            at = (end == std::string::npos) ? _list.size() : end + 1;
        }

        return;
    }

    /**
     * @brief Prints every probe's answer and why, a probe a line, where the
     *        report goes, and runs no test, as the C face's --list-probes
     *        does (c/test_probe.h): DTest's own first, then those the run
     *        holds, then the names the run's lists hold that no probe has.
     *
     * @param[in] _opts  the options: the lists, and where the report goes.
     */
    inline
    void
    list_probes(
        const DTestOptionSet& _opts
    )
    {
        dj_test_probe* one = d_test_probe_next(nullptr);

        write_reportf(_opts,
                      stdout,
                      "== probes ==\n");

        // each probe, asked as a test asking it would ask it
        for (; one != nullptr; one = d_test_probe_next(one))
        {
            const char* why    = nullptr;
            const int   answer = d_test_probe_answer(one->name,
                                                     &why);

            write_reportf(_opts,
                          stdout,
                          "%-18s %-8s %s\n",
                          one->name,
                          (one->source == D_TEST_PROBE_DENIED)    ? "denied"
                          : (one->source == D_TEST_PROBE_ASSUMED) ? "assumed"
                          : (answer == D_TEST_PROBE_YES)          ? "yes"
                                                                  : "no",
                          (why != nullptr) ? why : "");
        }

        // the lists' names no probe has, the deny list's over the other's
        list_probes_named(_opts,
                          run_deny(_opts),
                          "denied",
                          std::string());
        list_probes_named(_opts,
                          run_assume(_opts),
                          "assumed",
                          run_deny(_opts));
        flush_report(_opts);

        return;
    }

    /**
     * @brief Runs a run's modules once, told as a session to the listeners
     *        and to the JUnit report, then shows them (run_views).
     *
     * @warning Allocates.
     *
     * @param[in]     _modules_written   the modules, as written.
     * @param[in]     _one               whether it is one module's run.
     * @param[in]     _suite_name        a suite's name.
     * @param[in]     _suite_descriptor  a suite's descriptor.
     * @param[in]     _title             the report's title.
     * @param[in]     _subtitle          its subtitle, or `nullptr`.
     * @param[in]     _pdf               the PDF's path, or `nullptr`.
     * @param[in]     _opts              the options.
     * @param[in]     _listeners         the caller's listeners, or
     *                                   `nullptr`.
     * @param[in]     _n                 the run's place, from 0.
     * @param[in]     _runs              how many runs there are.
     * @param[in]     _seed              the run's seed; 0 for as written.
     * @param[in,out] _state             the results remembered between
     *                                   runs, which the run keeps each
     *                                   test's result in, or `nullptr`.
     * @param[in,out] _summary           zero, filled with the run's counts.
     * @param[in,out] _unreported        set when a JUnit report asked for
     *                                   could not be made.
     * @return the report's exit code.
     *
     * A shuffled or failed-first run runs and shows copies of the specs in
     * its order (arranged_modules), and says its seed before its first
     * test.
     */
    inline
    int
    run_once(
        const std::vector<const DModuleSpec*>& _modules_written,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const char*                            _pdf,
        const DTestOptionSet&                  _opts,
        const DTestListeners*                  _listeners,
        std::size_t                            _n,
        std::size_t                            _runs,
        re_std::uint32_t                       _seed,
        dj_test_state*                         _state,
        dj_test_summary&                       _summary,
        bool&                                  _unreported
    )
    {
        const dj_test_state* const            first = run_first_of(_opts,
                                                                   _state);
        std::vector<DModuleSpec>              store{};
        std::vector<DTestArranged>            places{};
        const bool                            moved = ( (_seed != 0u) ||
                                                        (first != nullptr) );
        const std::vector<const DModuleSpec*> _modules =
            (moved) ? arranged_modules(_modules_written,
                                       _seed,
                                       first,
                                       store,
                                       &places)
                    : _modules_written;
        std::vector<DModuleRun> each{};
        DTestRunControl         control{};

        // where each test was written, for a worker run again (4.6.3)
        control.written  = &_modules_written;
        control.ordered  = &_modules;
        control.arranged = (moved) ? &places : nullptr;

        // a run that picks a test tagged focus runs only such tests, unless
        // it forbids focus (c/test_suite.h, 3.17); and a shard of a split
        // run takes its share, or, refused, ends the run (3.18)
        control.rerun = run_rerun_of(_opts,
                                     _state);
        control.focus = ( (!run_focus_fails(_opts)) &&
                          (test_focus_count(_modules,
                                            _opts,
                                            control.rerun) != 0u) );

        if (!test_shard_plan(control.shard,
                             _modules_written,
                             _opts,
                             control.rerun,
                             control.focus,
                             _state))
        {
            d_test_shard_free(control.shard);
            _unreported = true;

            return D_TEST_SUITE_EXIT_ERROR;
        }

        DTestListeners          told  = (_listeners != nullptr)
                                            ? *_listeners
                                            : DTestListeners();
        dj_test_junit*          junit = run_junit(_opts,
                                                  _listeners,
                                                  told,
                                                  _unreported);
        dj_test_stream*         tap   = run_stream(report_tap(_opts),
                                                   D_TEST_STREAM_TAP,
                                                   told,
                                                   _unreported);
        dj_test_stream*         json  = run_stream(report_json(_opts),
                                                   D_TEST_STREAM_JSON,
                                                   told,
                                                   _unreported);

        control.listeners = &told;
        control.quiet     = !run_listeners(_opts);
        control.xpass_fails = run_xpass_fails(_opts);

        // the state, which keeps each test's result; the caller saves it
        if ( (_state != nullptr) &&
             (told.own(D_TEST_EVENT_TEST_END,
                       &d_test_state_listen,
                       _state) == 0) )
        {
            std::fprintf(stderr,
                         "error: the state file '%s' needs the listeners "
                         "(D_CFG_TEST_LISTENERS 1)\n",
                         run_state(_opts).c_str());
            _unreported = true;
        }

        // a repeated run's own heading
        if (_runs > 1)
        {
            write_reportf(_opts,
                          stdout,
                          "\n-- run %lu of %lu --\n",
                          static_cast<unsigned long>(_n + 1),
                          static_cast<unsigned long>(_runs));
        }

        write_memory_note(_opts,
                          _state);

        // a shuffled run's seed, said before its first test, as the C face
        // says it
        if (_seed != 0u)
        {
            write_reportf(_opts,
                          stdout,
                          "shuffled with seed %lu (--seed=%lu runs this "
                          "order again)\n",
                          static_cast<unsigned long>(_seed),
                          static_cast<unsigned long>(_seed));
        }

        // a run that asked for jobs and takes one says why, as the C face
        // says it, and so does one that asked for threads and takes worker
        // processes (c/test_jobs.h)
        {
            DTestJobsMode     mode = DTestJobsMode::pool;
            std::string       why{};
            const std::size_t jobs = test_jobs_count(_opts,
                                                     mode,
                                                     why);

            if (!why.empty())
            {
                write_reportf(_opts,
                              stdout,
                              (jobs > 1u) ? "jobs:    in worker processes: %s\n"
                                          : "jobs:    one at a time: %s\n",
                              why.c_str());
            }
        }

        // the line of marks, a mark as each test ends
        dj_test_progress progress{};

        progress_begin(progress,
                       _opts);
        control.progress = &progress;
        each.reserve(_modules.size());
        test_tell(control,
                  D_TEST_EVENT_SESSION_START,
                  nullptr);

        std::size_t m = 0;

        // each module, run and counted
        for (m = 0; m < _modules.size(); ++m)
        {
            each.push_back(run_module_tests(*_modules[m],
                                            _opts,
                                            control));
            tally_run(each.back(),
                      _summary);
        }

        // the run's fixtures end (c/test_fixture.h); then the session's,
        // and the JUnit report written with it
        d_test_fixtures_end(D_TEST_FIXTURE_RUN);

        {
            const dj_test_suite_event_session counts = session_counts(each);

            test_tell(control,
                      D_TEST_EVENT_SESSION_END,
                      &counts);
        }

        control.listeners = nullptr;
        d_test_junit_free(junit);
        d_test_stream_free(tap);
        d_test_stream_free(json);

        // the line of marks ends before the report; focus's counts
        d_test_progress_end(&progress);
        control.progress                = nullptr;
        _summary.tests_unfocused        = control.unfocused;
        _summary.tests_other_shards     = control.other_shards;
        _summary.tests_focus_forbidden  =
            (run_focus_fails(_opts)) ? test_focus_count(_modules,
                                                        _opts,
                                                        control.rerun)
                                     : 0u;

        const int code = run_views(each,
                                   _modules,
                                   _one,
                                   _suite_name,
                                   _suite_descriptor,
                                   _title,
                                   _subtitle,
                                   _pdf,
                                   _opts);

        note_slowest(_opts,
                     each);
        note_updates(_opts,
                     _summary.checks_updated);
        note_leaks(_opts,
                   control.unleaked);
        note_focus(_opts,
                   _summary);
        note_shard(_opts,
                   control.shard,
                   _summary);
        d_test_shard_free(control.shard);

        // focus where it is forbidden fails a run that passed
        return ( (code == 0) &&
                 (_summary.tests_focus_forbidden != 0u) )
                   ? D_TEST_SUITE_EXIT_FAILED
                   : code;
    }

    /**
     * @brief The one flow every entry point runs: each module's tests run once
     *        a run (run_module_tests), as the options say, the run a session
     *        told to `_listeners` and, with report_junit, report_tap and
     *        report_json, to a JUnit report and streams of the run's own;
     *        then the views (run_views).
     *
     * @warning Allocates.
     *
     * @param[in] _modules           the modules.
     * @param[in] _one               whether it is one module's run.
     * @param[in] _suite_name        a suite's name.
     * @param[in] _suite_descriptor  a suite's descriptor.
     * @param[in] _title             the report's title.
     * @param[in] _subtitle          its subtitle, or `nullptr`.
     * @param[in] _pdf               the PDF's path, or `nullptr`.
     * @param[in] _opts              the options.
     * @param[in] _listeners         the caller's listeners, or `nullptr`.
     * @return 0 when every run passed, 1 when one failed, and 2 when a JUnit
     *         report asked for could not be made, the run going on without
     *         it, as the C face's does, or when a state file could not be
     *         read or written.
     *
     * A repeated run does all of it a run at a time, each under its own
     * heading, then writes the runs' totals. A state file is read once,
     * before the first run, and written once, after the last; one that
     * cannot be read ends the run before any test, and is left as it was.
     * The modules are as run_specs gives them, each case of a table a test
     * of its own where the run says so.
     */
    inline
    int
    run_specs_made(
        const std::vector<const DModuleSpec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const char*                            _pdf,
        const DTestOptionSet&                  _opts,
        const DTestListeners*                  _listeners = nullptr
    )
    {
        const DTestTypeNames   named(run_type_names(_opts));
        const std::size_t      runs       = (run_repeat(_opts) != 0)
                                                ? run_repeat(_opts)
                                                : 1;
        const re_std::uint32_t first      = (run_shuffle(_opts))
                                                ? d_test_seed(run_seed(_opts))
                                                : 0u;
        dj_test_summary        total      = {};
        std::size_t            ran        = 0;
        std::size_t            failed     = 0;
        int                    code       = 0;
        bool                   unreported = false;  // a JUnit report not made
        dj_test_state* const   state      =
            (run_state(_opts).empty()) ? nullptr
                                       : d_test_state_load(
                                             run_state(_opts).c_str());

        // a run that lists its slowest tests times them, as the C face's
        // does, and so does a run shared out by time, for its state file
        if ( ( (run_durations(_opts) != 0u) ||
               ( (run_shard_by(_opts) == D_TEST_SUITE_SHARD_BY_TIME) &&
                 (!run_state(_opts).empty()) ) ) &&
             (!show_timing(_opts)) )
        {
            DTestOptionSet timed = _opts;

            timed.show_timing = true;
            d_test_state_free(state);

            return run_specs_made(_modules,
                                  _one,
                                  _suite_name,
                                  _suite_descriptor,
                                  _title,
                                  _subtitle,
                                  _pdf,
                                  timed,
                                  _listeners);
        }

        // a state file that cannot be read is left alone, and ends the run
        if ( (!run_state(_opts).empty()) &&
             (state == nullptr) )
        {
            std::fprintf(stderr,
                         "error: could not read '%s' as a state file, so "
                         "the run leaves it alone\n",
                         run_state(_opts).c_str());

            return D_TEST_SUITE_EXIT_ERROR;
        }

        // the probes' forced answers, as the run gives them
        // (c/test_probe.h); a listing of them runs no test
        (void)d_test_probes_configure(run_assume(_opts).c_str(),
                                      run_deny(_opts).c_str(),
                                      run_unknown_probe_fails(_opts));

        if (run_list_probes(_opts))
        {
            list_probes(_opts);
            d_test_state_free(state);

            return 0;
        }

        // a list names the tests, in the first run's order, and runs none
        if (run_list(_opts))
        {
            const int code = list_specs(_modules,
                                        first,
                                        _opts,
                                        state);

            d_test_state_free(state);

            return code;
        }

        // a paused run is the last run's own
        d_test_suite_resume(nullptr);

        std::size_t n = 0;

        // each run
        for (n = 0; n < runs; ++n)
        {
            dj_test_summary summary   = {};
            const int       this_code = run_once(_modules,
                                                 _one,
                                                 _suite_name,
                                                 _suite_descriptor,
                                                 _title,
                                                 _subtitle,
                                                 _pdf,
                                                 _opts,
                                                 _listeners,
                                                 n,
                                                 runs,
                                                 run_seed_of(first,
                                                             n),
                                                 state,
                                                 summary,
                                                 unreported);

            summary_add(total,
                        summary);
            ++ran;

            // a failing run; hunting a flaky test ends at the first
            if (this_code != 0)
            {
                ++failed;
                code = 1;

                // repeating until a failure
                if (run_repeat_until(_opts) == DTestRepeatUntil::failure)
                {
                    break;
                }
            }
        }

        // a repeated run's totals
        if (runs > 1)
        {
            write_runs(_opts,
                       total,
                       ran,
                       failed);
        }

        // the state file, written whole or an error
        if ( (state != nullptr) &&
             (!d_test_state_save(state)) )
        {
            std::fprintf(stderr,
                         "error: could not write the state file '%s' "
                         "whole\n",
                         run_state(_opts).c_str());
            unreported = true;
        }

        d_test_state_free(state);
        flush_report(_opts);

        // a JUnit report asked for and not made is an error, as in the C
        // face, over a failure
        return (unreported) ? D_TEST_SUITE_EXIT_ERROR : code;
    }

    /**
     * @brief The modules a run runs, each case of a table a test of its own
     *        where the run says so: the copies, their tests' names, and the
     *        modules, each its copy or itself.
     */
    struct DTestMade
    {
        std::vector<DModuleSpec>        copies;   // modules with a table
        std::deque<std::string>         names;    // their cases' tests' names
        std::vector<const DModuleSpec*> modules;  // the run's modules
    };

    /**
     * @brief A test's name for a case of its table's, name[case], as the C
     *        face names it.
     *
     * @warning Allocates.
     *
     * @param[in] _test   the test.
     * @param[in] _index  the case.
     * @return the name.
     */
    inline
    std::string
    test_case_name(
        const DTestSpec& _test,
        std::size_t      _index
    )
    {
        dj_test_each_cursor cursor = d_test_each_cursor(_test.each,
                                                        false);
        std::string         name   = (_test.name != nullptr) ? _test.name
                                                             : "";

        // the case's name, or its index where the source has not the case
        name += '[';
        name += (d_test_each_seek(&cursor,
                                  _index)) ? std::string(cursor.name)
                                           : std::to_string(_index);
        name += ']';
        d_test_each_close(&cursor);

        return name;
    }

    /**
     * @brief Whether a module has a test that runs for a table's cases.
     *
     * @param[in] _module  the module.
     * @return `true` when one of its tests has a table.
     */
    inline
    bool
    test_has_each(
        const DModuleSpec& _module
    )
    {
        // each block's tests
        for (const DBlockSpec& block : _module.blocks)
        {
            for (const DTestSpec& test : block.tests)
            {
                if (test.each != nullptr)
                {
                    return true;
                }
            }
        }

        return false;
    }

    /**
     * @brief Makes a run's modules: in a run of a test a case, each module
     *        with a table copied, each test with a table a test for each of
     *        its cases, name[case]; any other module as it is.
     *
     * @warning Allocates.
     *
     * @param[in]  _modules  the modules.
     * @param[in]  _each     whether each case is a test of its own.
     * @param[out] _made     receives them.
     *
     * A table with no case stays one test, which is skipped.
     */
    inline
    void
    test_make_modules(
        const std::vector<const DModuleSpec*>& _modules,
        bool                                   _each,
        DTestMade&                             _made
    )
    {
        _made.copies.reserve(_modules.size());

        // each module: as it is, or copied with its cases made tests
        for (const DModuleSpec* const module : _modules)
        {
            if ( (!_each)             ||
                 (module == nullptr)  ||
                 (!test_has_each(*module)) )
            {
                _made.modules.push_back(module);

                continue;
            }

            _made.copies.push_back(*module);

            // each block's tests, a table's a test a case
            for (DBlockSpec& block : _made.copies.back().blocks)
            {
                std::vector<DTestSpec> tests{};

                for (const DTestSpec& test : block.tests)
                {
                    const std::size_t cases =
                        (test.each != nullptr) ? d_test_each_count(test.each)
                                               : 0u;

                    tests.push_back(test);

                    // each case a test of its own, in the row's place
                    for (std::size_t i = 0; i < cases; ++i)
                    {
                        _made.names.push_back(test_case_name(test,
                                                             i));
                        tests.back().name       = _made.names.back().c_str();
                        tests.back().each_index = i;

                        if ((i + 1u) < cases)
                        {
                            tests.push_back(test);
                        }
                    }
                }

                block.tests = static_cast<std::vector<DTestSpec>&&>(tests);
            }

            _made.modules.push_back(&_made.copies.back());
        }

        return;
    }

    // the C face's options from a set, and back (12.1): the program run
    // again for one test makes a run begun outside it a child's
    inline
    dj_test_suite_options
    c_options_from(
        const DTestOptionSet& _opts
    );

    inline
    void
    take_c_options(
        const dj_test_suite_options& _c,
        DTestOptionSet&              _opts,
        std::string*                 _output,
        bool                         _show
    );

    /**
     * @brief The one flow every entry point runs (run_specs_made), with each
     *        case of a table a test of its own where the run's each says so
     *        (c/test_each.h); in the program run again for one test, a run
     *        begun outside it as a child's (c/test_child.h).
     *
     * @warning Allocates.
     *
     * @param[in] _modules           the modules.
     * @param[in] _one               whether it is one module's run.
     * @param[in] _suite_name        a suite's name.
     * @param[in] _suite_descriptor  a suite's descriptor.
     * @param[in] _title             the report's title.
     * @param[in] _subtitle          its subtitle, or `nullptr`.
     * @param[in] _pdf               the PDF's path, or `nullptr`.
     * @param[in] _opts              the options.
     * @param[in] _listeners         the caller's listeners, or `nullptr`.
     * @return as run_specs_made.
     */
    inline
    int
    run_specs(
        const std::vector<const DModuleSpec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const char*                            _pdf,
        const DTestOptionSet&                  _opts,
        const DTestListeners*                  _listeners = nullptr
    )
    {
        // its ordinal, by which a worker run again knows its run
        // (c/test_child.h)
        const unsigned ordinal = d_test_child_run_begins();
        DTestOptionSet opts(_opts);

        // the program run again, outside its test: a child's run, whose
        // parent reports
        if (d_test_child_again())
        {
            dj_test_suite_options c = c_options_from(_opts);

            if (d_test_child_prepare(0,
                                     nullptr,
                                     &c))
            {
                take_c_options(c,
                               opts,
                               nullptr,
                               false);

                // and what a set alone holds: no sink, document, route,
                // report or state file of its own
                opts.sinks    = DTestSink::none;
                opts.document = test_doc_type::text;
                opts.output_path.clear();
                opts.routes.clear();
                opts.report_junit.clear();
                opts.report_tap.clear();
                opts.report_json.clear();
                opts.state.clear();
                _pdf = nullptr;
            }
        }

        // a typed test's cases named as the run asks, as they are made
        const DTestTypeNames named(run_type_names(opts));
        DTestMade            made{};

        test_make_modules(_modules,
                          (run_each(opts) == D_TEST_EACH_TESTS),
                          made);

#if D_TEST_SUITE_HAS_JOBS
        // a jobs run's worker run again: a run before its own passes by; its
        // own module it works on, and ends there (4.6.3)
        {
            unsigned run  = 0u;
            unsigned part = 0u;

            if (d_test_child_worker_for(&run,
                                        &part))
            {
                if (run == ordinal)
                {
                    test_job_worker_exec(made.modules,
                                         part,
                                         opts);
                }

                return D_TEST_SUITE_EXIT_PASSED;
            }
        }
#else
        (void)ordinal;
#endif  // D_TEST_SUITE_HAS_JOBS

        return run_specs_made(made.modules,
                              _one,
                              _suite_name,
                              _suite_descriptor,
                              _title,
                              _subtitle,
                              _pdf,
                              opts,
                              _listeners);
    }

    /**
     * @brief Gives a suite's modules as run_specs takes them.
     *
     * @warning Allocates.
     *
     * @param[in] _modules  the modules, which must outlive the result.
     * @return a pointer to each, in order.
     */
    inline
    std::vector<const DModuleSpec*>
    module_pointers(
        const std::vector<DModuleSpec>& _modules
    )
    {
        std::vector<const DModuleSpec*> out{};
        std::size_t                     m = 0;

        out.reserve(_modules.size());

        // each module's address
        for (m = 0; m < _modules.size(); ++m)
        {
            out.push_back(&_modules[m]);
        }

        return out;
    }

NS_END  // internal

// 11.2   run_module and run_suite
//------------------------------------------------------------------------------
/**
 * @brief Runs one module, as the framework's defaults (the build's knobs)
 *        say: each test once a run, then the tree, the report and the table.
 *
 * @warning Allocates.
 *
 * @param[in] _module    the module.
 * @param[in] _title     the report's title.
 * @param[in] _subtitle  its subtitle, or `nullptr`.
 * @param[in] _pdf       the PDF's path, or `nullptr` for none.
 * @return the report's exit code.
 *
 * Each test's checks are counted through the C face's check sink; the run is
 * lowered into the six-kind tree and described, and projected onto a
 * DReportBuilder feeding the console and a PDF, and onto the |...| table.
 */
inline
int
run_module(
    const DModuleSpec& _module,
    const char*        _title,
    const char*        _subtitle = nullptr,
    const char*        _pdf = nullptr
)
{
    return internal::run_specs(std::vector<const DModuleSpec*>(1,
                                                               &_module),
                               true,
                               nullptr,
                               nullptr,
                               _title,
                               _subtitle,
                               _pdf,
                               default_test_options());
}

/**
 * @brief Runs several modules as one suite: one tree rooted at a test_suite
 *        with each module beneath it (summed), then one report with a band
 *        for each module, to the console and one PDF covering them all.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @param[in] _title             the report's title.
 * @param[in] _pdf               the PDF's path, or `nullptr` for none.
 * @return the report's exit code.
 *
 * A stop in one module leaves the later ones not run.
 */
inline
int
run_suite(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules,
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

/**
 * @brief Runs one module as `_opts` says: its report and PDF too, so the
 *        builder is seeded from them and use_pdf is not called.
 *
 * @warning Allocates.
 *
 * @param[in] _module    the module.
 * @param[in] _title     the report's title.
 * @param[in] _subtitle  its subtitle, or `nullptr`.
 * @param[in] _opts      the options.
 * @return the report's exit code.
 *
 * The options carry the document, output_file, split and show decisions, and
 * the run's settings (colour, timing, stopping, the filter, the table,
 * repeating, updating, listing, shuffling). A PDF is chosen so:
 *
 *     opts.set<DTestOption::document>(test_doc_type::pdf);
 *     opts.set<DTestOption::output_file>("suite.pdf");
 *
 * or `document` is left at its `text` default for a console-only run. Each
 * test runs once a run.
 */
inline
int
run_module(
    const DModuleSpec&    _module,
    const char*           _title,
    const char*           _subtitle,
    const DTestOptionSet& _opts
)
{
    return internal::run_specs(std::vector<const DModuleSpec*>(1,
                                                               &_module),
                               true,
                               nullptr,
                               nullptr,
                               _title,
                               _subtitle,
                               nullptr,
                               _opts);
}

/**
 * @brief Runs one module as `_opts` says, its run told to `_listeners`: a
 *        session for each run, and each module, block, test and failed
 *        check.
 *
 * @warning Allocates.
 *
 * @param[in] _module     the module.
 * @param[in] _title      the report's title.
 * @param[in] _subtitle   its subtitle, or `nullptr`.
 * @param[in] _opts       the options.
 * @param[in] _listeners  the listeners.
 * @return the report's exit code.
 */
inline
int
run_module(
    const DModuleSpec&    _module,
    const char*           _title,
    const char*           _subtitle,
    const DTestOptionSet& _opts,
    const DTestListeners& _listeners
)
{
    return internal::run_specs(std::vector<const DModuleSpec*>(1,
                                                               &_module),
                               true,
                               nullptr,
                               nullptr,
                               _title,
                               _subtitle,
                               nullptr,
                               _opts,
                               &_listeners);
}

/**
 * @brief Runs several modules as one suite, as `_opts` says: its report and
 *        PDF too, so the builder is seeded from them and use_pdf is not
 *        called.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @param[in] _title             the report's title.
 * @param[in] _opts              the options.
 * @return the report's exit code.
 *
 * With split per_module the run writes a document for each module; whole_run
 * (the default) writes one covering them all. Each test runs once a run.
 */
inline
int
run_suite(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules,
    const char*                     _title,
    const DTestOptionSet&           _opts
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

/**
 * @brief Runs several modules as one suite, as `_opts` says, its run told to
 *        `_listeners`, as run_module's is.
 *
 * @warning Allocates.
 *
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @param[in] _title             the report's title.
 * @param[in] _opts              the options.
 * @param[in] _listeners         the listeners.
 * @return the report's exit code.
 */
inline
int
run_suite(
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules,
    const char*                     _title,
    const DTestOptionSet&           _opts,
    const DTestListeners&           _listeners
)
{
    return internal::run_specs(internal::module_pointers(_modules),
                               false,
                               _suite_name,
                               _suite_descriptor,
                               _title,
                               nullptr,
                               nullptr,
                               _opts,
                               &_listeners);
}


//==============================================================================
// 12.  THE COMMAND LINE
//==============================================================================

// 12.1   parse_command_line
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Gives the C face's options, seeded from a set, for its parser to
     *        read a command line over.
     *
     * @param[in] _opts  the set.
     * @return the C face's options.
     */
    inline
    dj_test_suite_options
    c_options_from(
        const DTestOptionSet& _opts
    )
    {
        dj_test_suite_options c{};

        d_test_suite_options_init(&c);

        const bool failures =
            ( (show(_opts) == DTestShow::failures_only) ||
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
        c.timeout_ms      = run_timeout_ms(_opts);
        c.timeout_mode    = static_cast<int>(run_timeout_mode(_opts));
        c.listeners       = run_listeners(_opts);
        c.hook_failure    = static_cast<int>(run_hook_failure(_opts));
        c.paused_tests    = static_cast<int>(run_paused_tests(_opts));
        c.array_diffs     = run_array_diffs(_opts);
        c.report_junit    = nullptr;
        c.report_tap      = nullptr;
        c.report_json     = nullptr;
        c.break_on        = static_cast<int>(run_break(_opts));
        c.keep_temp       = static_cast<int>(run_keep_temp(_opts));
        c.leak_check      = run_leak_check(_opts);
        c.list            = run_list(_opts);
        c.shuffle         = run_shuffle(_opts);
        c.seed            = run_seed(_opts);
        c.state           = nullptr;
        c.rerun_failed    = run_rerun_failed(_opts);
        c.failed_first    = run_failed_first(_opts);
        c.value_width     = run_value_width(_opts);
        c.value_format    = nullptr;
        c.value_context   = nullptr;
        c.xpass_fails     = run_xpass_fails(_opts);
        c.each            = run_each(_opts);
        c.snapshot        = run_snapshot(_opts);
        c.snapshot_path   = (run_snapshot_path(_opts).empty())
                                ? nullptr
                                : run_snapshot_path(_opts).c_str();
        c.snapshot_redact = run_snapshot_redact(_opts).c_str();
        c.retries         = run_retries(_opts);
        c.flaky_fails     = run_flaky_fails(_opts);
        c.quarantine      = run_quarantine(_opts).c_str();
        c.assume          = run_assume(_opts).c_str();
        c.deny            = run_deny(_opts).c_str();
        c.list_probes     = run_list_probes(_opts);
        c.unknown_probe_fails = run_unknown_probe_fails(_opts);
        c.jobs            = run_jobs(_opts);
        c.jobs_mode       = static_cast<int>(run_jobs_mode(_opts));
        c.jobs_report     = static_cast<int>(run_jobs_report(_opts));
        c.jobs_order      = static_cast<int>(run_jobs_order(_opts));
        c.progress        = run_progress(_opts);
        c.durations       = run_durations(_opts);
        c.focus_fails     = run_focus_fails(_opts);
        c.watch           = run_watch(_opts);
        c.watch_paths     = run_watch_paths(_opts).c_str();
        c.watch_run       = run_watch_run(_opts).c_str();
        c.watch_interval_ms = run_watch_interval(_opts);
        c.shard           = (run_shard(_opts).empty())
                                ? nullptr
                                : run_shard(_opts).c_str();
        c.shard_by        = run_shard_by(_opts);
        c.shard_env       = run_shard_env(_opts);
        c.list_format     = run_list_format(_opts);
        c.type_names      = run_type_names(_opts);
        c.clock_step_us   = run_clock_step(_opts);
        c.clock_rate      = run_clock_rate(_opts);
        c.clock_scope     = run_clock_scope(_opts);
        c.child           = run_child(_opts);
        c.mock_calls      = run_mock_calls(_opts);
        c.transcript_shell = run_transcript_shell(_opts).c_str();

        return c;
    }

    /**
     * @brief Reads the C face's options into a set.
     *
     * @warning Allocates.
     *
     * @param[in]     _c       the C face's options.
     * @param[in,out] _opts    the set.
     * @param[out]    _output  where a path the output names is given back,
     *                         for the caller to open; `nullptr` for nowhere.
     * @param[in]     _show    whether to take the show (a finer show the C
     *                         face cannot hold is kept otherwise).
     *
     * Every setting; the filter, the JUnit report's and the streams' paths
     * and the state file's copied; and the output: none turns the console
     * off, a path is given back, and stdout or stderr is the console.
     */
    inline
    void
    take_c_options(
        const dj_test_suite_options& _c,
        DTestOptionSet&              _opts,
        std::string*                 _output,
        bool                         _show
    )
    {
        // the show, when asked
        if (_show)
        {
            _opts.show = (_c.show == D_TEST_SUITE_SHOW_FAILURES)
                             ? DTestShow::failures_and_skipped
                             : DTestShow::all;
        }

        _opts.table           = _c.table;
        _opts.color           = static_cast<DTestColor>(_c.color);
        _opts.show_timing     = _c.timing;
        _opts.time_unit       = static_cast<DTestTimeUnit>(_c.time_unit);
        _opts.stop_on_failure = _c.stop_on_failure;
        _opts.max_failures    = _c.max_failures;
        _opts.repeat          = _c.repeat;
        _opts.repeat_until    =
            static_cast<DTestRepeatUntil>(_c.repeat_until);
        _opts.update          = _c.update;
        _opts.timeout_ms      = _c.timeout_ms;
        _opts.timeout_mode    =
            static_cast<DTestTimeoutMode>(_c.timeout_mode);
        _opts.listeners       = _c.listeners;
        _opts.hook_failure    =
            static_cast<DTestHookFailure>(_c.hook_failure);
        _opts.paused_tests    =
            static_cast<DTestPausedTests>(_c.paused_tests);
        _opts.array_diffs     = _c.array_diffs;
        _opts.break_on        = static_cast<DTestBreak>(_c.break_on);
        _opts.keep_temp       = static_cast<DTestKeepTemp>(_c.keep_temp);
        _opts.leak_check      = _c.leak_check;
        _opts.list            = _c.list;
        _opts.shuffle         = _c.shuffle;
        _opts.seed            = _c.seed;
        _opts.rerun_failed    = _c.rerun_failed;
        _opts.failed_first    = _c.failed_first;
        _opts.value_width     = _c.value_width;
        _opts.xpass_fails     = _c.xpass_fails;
        _opts.each            = _c.each;
        _opts.snapshot        = _c.snapshot;

        // a snapshot's template and rules, where the C options have them
        if (_c.snapshot_path != nullptr)
        {
            _opts.snapshot_path = _c.snapshot_path;
        }

        if (_c.snapshot_redact != nullptr)
        {
            _opts.snapshot_redact = _c.snapshot_redact;
        }

        // the retries, a flaky test's verdict, and the quarantine
        _opts.retries     = _c.retries;
        _opts.flaky_fails = _c.flaky_fails;

        if (_c.quarantine != nullptr)
        {
            _opts.quarantine = _c.quarantine;
        }

        // the probes' forced answers, an unknown one's verdict, the listing
        if (_c.assume != nullptr)
        {
            _opts.assume = _c.assume;
        }

        if (_c.deny != nullptr)
        {
            _opts.deny = _c.deny;
        }

        _opts.unknown_probe_fails = _c.unknown_probe_fails;
        _opts.list_probes         = _c.list_probes;

        // the jobs: how many, how they run, how they are told, the order
        _opts.jobs        = _c.jobs;
        _opts.jobs_mode   = static_cast<DTestJobsMode>(_c.jobs_mode);
        _opts.jobs_report = static_cast<DTestJobsReport>(_c.jobs_report);
        _opts.jobs_order  = static_cast<DTestJobsOrder>(_c.jobs_order);

        // the developer loop: marks, the slowest, focus, a watch
        _opts.progress       = _c.progress;
        _opts.durations      = _c.durations;
        _opts.focus_fails    = _c.focus_fails;
        _opts.watch          = _c.watch;
        _opts.watch_interval = _c.watch_interval_ms;

        if (_c.watch_paths != nullptr)
        {
            _opts.watch_paths = _c.watch_paths;
        }

        if (_c.watch_run != nullptr)
        {
            _opts.watch_run = _c.watch_run;
        }

        // a shard of a split run, and a list's format
        _opts.shard       = (_c.shard != nullptr) ? _c.shard : "";
        _opts.shard_by    = _c.shard_by;
        _opts.shard_env   = _c.shard_env;
        _opts.list_format = _c.list_format;
        _opts.type_names  = _c.type_names;
        _opts.clock_step  = _c.clock_step_us;
        _opts.clock_rate  = _c.clock_rate;
        _opts.clock_scope = _c.clock_scope;
        _opts.child       = _c.child;
        _opts.mock_calls  = _c.mock_calls;

        // a transcript's shell, where the C options name one
        if (_c.transcript_shell != nullptr)
        {
            _opts.transcript_shell = _c.transcript_shell;
        }

        // the filter, copied
        if (_c.filter != nullptr)
        {
            _opts.filter = _c.filter;
        }

        // the JUnit report's path, copied, and the streams'
        if (_c.report_junit != nullptr)
        {
            _opts.report_junit = _c.report_junit;
        }

        if (_c.report_tap != nullptr)
        {
            _opts.report_tap = _c.report_tap;
        }

        if (_c.report_json != nullptr)
        {
            _opts.report_json = _c.report_json;
        }

        // the state file's path, copied
        if (_c.state != nullptr)
        {
            _opts.state = _c.state;
        }

        // the output: none, a path for the caller, or a console stream
        if ( (_c.output != nullptr) &&
             (std::string(_c.output) == D_TEST_SUITE_OUTPUT_NONE) )
        {
            _opts.sinks = static_cast<DTestSink>(
                static_cast<unsigned>(_opts.sinks) &
                ~static_cast<unsigned>(DTestSink::console));
        }
        else if (_c.output != nullptr)
        {
            _opts.ostream = nullptr;

            // given back, when asked
            if (_output != nullptr)
            {
                *_output = _c.output;
            }
        }
        else
        {
            _opts.ostream = _c.ostream;

            // a console stream, when named
            if (_c.stream != nullptr)
            {
                _opts.console = _c.stream;
            }
        }

        return;
    }

NS_END  // internal

/**
 * @brief Reads the C face's flags (d_test_suite_options_parse) into `_opts`,
 *        over what it holds.
 *
 * @warning Allocates.
 *
 * @param[in]     _argc    the argument count.
 * @param[in]     _argv    the arguments.
 * @param[in,out] _opts    the set; left as it was after --help or a refused
 *                         argument.
 * @param[out]    _output  where a path --output names is given back, for the
 *                         caller to open, as the set holds no file it owns;
 *                         `nullptr` for nowhere.
 * @return 0; 1 after --help; or -1 for a refused argument, the usage then
 *         written where the report goes.
 *
 * The flags: --failures, --tests, --checks, --no-table, --filter=LIST,
 * --output=WHERE, --color=WHEN, --timing, --time-unit=UNIT,
 * --stop-on-failure, --max-failures=N, --repeat=N, --repeat-until=WHEN,
 * --update, --timeout-ms=N, --timeout-mode=MODE, --no-listeners,
 * --hook-failure=WHAT, --paused-tests=WHAT, --array-diffs=N,
 * --report-junit=PATH, --report-tap=PATH, --report-json=PATH,
 * --break[=WHEN], --keep-temp=WHEN, --leak-check, --list, --shuffle,
 * --seed=N, --state=PATH, --rerun-failed, --failed-first and --help, with
 * the --no- forms the C face reads. --failures shows failures and skips;
 * --tests and --checks show every result, the C++ report listing no check by
 * itself. --output=stdout or stderr is the console; none turns the console
 * off. A time limit's mode the build has not got is refused by name.
 */
inline
int
parse_command_line(
    int             _argc,
    char**          _argv,
    DTestOptionSet& _opts,
    std::string*    _output = nullptr
)
{
    dj_test_suite_options c           = internal::c_options_from(_opts);
    const int             seeded_show = c.show;
    const int             parsed      = d_test_suite_options_parse(&c,
                                                                   _argc,
                                                                   _argv);

    // --help, or a refused argument: the set is left as it was
    if (parsed != 0)
    {
        return parsed;
    }

    // a show the command line changed; any other keeps its finer value
    internal::take_c_options(c,
                             _opts,
                             _output,
                             (c.show != seeded_show));

    return 0;
}

// 12.2   The whole runners
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief The argv runners' common part: the options a C runner starts
     *        from, the command line over them, the output file opened for the
     *        run's length, then run_specs.
     *
     * @warning Allocates.
     *
     * @param[in] _argc              the argument count.
     * @param[in] _argv              the arguments.
     * @param[in] _modules           the modules.
     * @param[in] _one               whether it is one module's run.
     * @param[in] _suite_name        a suite's name.
     * @param[in] _suite_descriptor  a suite's descriptor.
     * @param[in] _title             the report's title.
     * @param[in] _subtitle          its subtitle, or `nullptr`.
     * @param[in] _listeners         the caller's listeners, or `nullptr`.
     * @return the run's code; 0 after --help; 2 for a refused argument or
     *         environment value, or an output that cannot be opened, as in
     *         the C face.
     *
     * Where a C runner starts is d_test_suite_options_load's: the knobs, or
     * with the machine the djin `test`.
     */
    inline
    int
    run_argv(
        int                                    _argc,
        char**                                 _argv,
        const std::vector<const DModuleSpec*>& _modules,
        bool                                   _one,
        const char*                            _suite_name,
        const char*                            _suite_descriptor,
        const char*                            _title,
        const char*                            _subtitle,
        const DTestListeners*                  _listeners = nullptr
    )
    {
        DTestOptionSet        opts = default_test_options();
        dj_test_suite_options c{};
        std::string           path{};

        // where a C runner starts, then its command line
        if (d_test_suite_options_load(&c,
                                      ( (_argc > 0) &&
                                        (_argv != nullptr) ) ? _argv[0]
                                                             : nullptr) != 0)
        {
            return D_TEST_SUITE_EXIT_ERROR;
        }

        const int parsed = d_test_suite_options_parse(&c,
                                                      _argc,
                                                      _argv);

        // --help passes; a refused argument is an error
        if (parsed != 0)
        {
            return (parsed > 0) ? D_TEST_SUITE_EXIT_PASSED
                                : D_TEST_SUITE_EXIT_ERROR;
        }

        // the program's arguments for a child run again; and a child's run
        // made one (c/test_child.h)
        (void)d_test_child_prepare(_argc,
                                   _argv,
                                   &c);

        // a watch sees what it watches as the run starts, and may give the
        // run a state file and its failures first (c/test_suite.h, 3.17)
        dj_test_watch* const watch = d_test_watch_begin(_argc,
                                                        _argv,
                                                        &c);

        take_c_options(c,
                       opts,
                       &path,
                       true);

        std::FILE* file = nullptr;

        // a path: the console report goes to the file, opened here
        if (!path.empty())
        {
#if D_ENV_COMPILER_MSVC_FAMILY
            // MSVC's checked open
            if (fopen_s(&file,
                        path.c_str(),
                        "w") != 0)
            {
                file = nullptr;
            }
#else
            file = std::fopen(path.c_str(),
                              "w");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

            // it could not be opened
            if (file == nullptr)
            {
                std::fprintf(stderr,
                             "error: could not open the report's output "
                             "'%s'\n",
                             path.c_str());
                d_test_watch_free(watch);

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
                                   opts,
                                   _listeners);

        // the file, closed
        if (file != nullptr)
        {
            std::fclose(file);
        }

        // a watch waits for a change, then runs the program again
        return d_test_watch_end(watch,
                                code);
    }

NS_END  // internal

/**
 * @brief A whole runner for one module: the framework's defaults, the
 *        command line over them (parse_command_line), then the one-module
 *        flow.
 *
 * @warning Allocates.
 *
 * @param[in] _argc      the argument count.
 * @param[in] _argv      the arguments.
 * @param[in] _module    the module.
 * @param[in] _title     the report's title.
 * @param[in] _subtitle  its subtitle, or `nullptr`.
 * @return the run's exit code.
 *
 * A runner's main is one call:
 *
 *     return run_module(argc, argv, my_spec(), "my tests");
 */
inline
int
run_module(
    int                _argc,
    char**             _argv,
    const DModuleSpec& _module,
    const char*        _title,
    const char*        _subtitle = nullptr
)
{
    return internal::run_argv(_argc,
                              _argv,
                              std::vector<const DModuleSpec*>(1,
                                                              &_module),
                              true,
                              nullptr,
                              nullptr,
                              _title,
                              _subtitle);
}

/**
 * @brief The whole runner for one module, its run told to `_listeners`.
 *
 * @warning Allocates.
 *
 * @param[in] _argc       the argument count.
 * @param[in] _argv       the arguments.
 * @param[in] _module     the module.
 * @param[in] _title      the report's title.
 * @param[in] _subtitle   its subtitle, or `nullptr`.
 * @param[in] _listeners  the listeners.
 * @return the run's exit code.
 */
inline
int
run_module(
    int                   _argc,
    char**                _argv,
    const DModuleSpec&    _module,
    const char*           _title,
    const char*           _subtitle,
    const DTestListeners& _listeners
)
{
    return internal::run_argv(_argc,
                              _argv,
                              std::vector<const DModuleSpec*>(1,
                                                              &_module),
                              true,
                              nullptr,
                              nullptr,
                              _title,
                              _subtitle,
                              &_listeners);
}

/**
 * @brief A whole runner for several modules, as run_module's is for one.
 *
 * @warning Allocates.
 *
 * @param[in] _argc              the argument count.
 * @param[in] _argv              the arguments.
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @param[in] _title             the report's title.
 * @return the run's exit code.
 */
inline
int
run_suite(
    int                             _argc,
    char**                          _argv,
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules,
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

/**
 * @brief The whole runner for several modules, its run told to
 *        `_listeners`.
 *
 * @warning Allocates.
 *
 * @param[in] _argc              the argument count.
 * @param[in] _argv              the arguments.
 * @param[in] _suite_name        the suite's name.
 * @param[in] _suite_descriptor  its descriptor.
 * @param[in] _modules           the modules.
 * @param[in] _title             the report's title.
 * @param[in] _listeners         the listeners.
 * @return the run's exit code.
 */
inline
int
run_suite(
    int                             _argc,
    char**                          _argv,
    const char*                     _suite_name,
    const char*                     _suite_descriptor,
    const std::vector<DModuleSpec>& _modules,
    const char*                     _title,
    const DTestListeners&           _listeners
)
{
    return internal::run_argv(_argc,
                              _argv,
                              internal::module_pointers(_modules),
                              false,
                              _suite_name,
                              _suite_descriptor,
                              _title,
                              nullptr,
                              &_listeners);
}

// 12.3   Registered tests
//------------------------------------------------------------------------------
/**
 * @brief A contract's instance as this face's block (c/test_contract.h):
 *        named contract[implementation], its tests the contract's rows, its
 *        setup and teardown the instance's block's, which make its
 *        implementation the current one and none.
 *
 * @warning Allocates.
 *
 * @param[in] _instance  the instance, D_TEST_CONTRACT_INSTANCE's.
 * @param[in] _tags      the block's tests' tags; may be `nullptr`.
 * @return the block.
 */
inline
DBlockSpec
contract_block(
    const dj_test_contract_instance& _instance,
    const char*                      _tags = nullptr
)
{
    DBlockSpec block{};

    block.name       = (_instance.block != nullptr) ? _instance.block : "";
    block.descriptor = (_instance.descriptor != nullptr)
                           ? _instance.descriptor
                           : block.name;
    block.tags       = _tags;

    // the hooks, where the instance has them
    if (_instance.enter != nullptr)
    {
        block.setup = _instance.enter;
    }

    if (_instance.leave != nullptr)
    {
        block.teardown = _instance.leave;
    }

    // each of the contract's rows a test
    for (std::size_t i = 0; i < _instance.count; i++)
    {
        const dj_test_case_spec& row  = _instance.tests[i];
        DTestSpec                test{};

        test.name       = (row.name != nullptr) ? row.name : "";
        test.descriptor = (row.descriptor != nullptr) ? row.descriptor : "";
        test.fn         = row.fn;
        test.timeout_ms = row.timeout_ms;
        test.tags       = row.tags;
        test.each       = row.each;
        test.file       = row.file;
        test.line       = row.line;
        block.tests.push_back(test);
    }

    return block;
}

/**
 * @brief The whole runner for every registered test (test_register.h), as
 *        the C face's d_test_run_registered is, through this face: the
 *        records made into module specs, a module a module name and a block
 *        a block name within it, in the run's order.
 *
 * @warning Allocates.
 *
 * @param[in] _argc   the argument count.
 * @param[in] _argv   the arguments.
 * @param[in] _begin  the section's first pointer (D_TEST_CPP_RUN_REGISTERED
 *                    gives it).
 * @param[in] _end    past its last.
 * @return the run's exit code.
 *
 * The program's name titles the run and names the modules of files that
 * define none; a build that registers nothing says so on stderr.
 */
inline
int
run_registered(
    int                                 _argc,
    char**                              _argv,
    struct dj_test_registration* const* _begin,
    struct dj_test_registration* const* _end
)
{
    char                          program[128] = {0};
    char                          module[128]  = {0};
    std::size_t                   count        = 0;
    std::vector<std::string>      names{};
    std::vector<DModuleSpec>      modules{};
    struct dj_test_registration** records      = nullptr;

    (void)d_test_program_name( ( (_argc > 0) &&
                                 (_argv != nullptr) ) ? _argv[0] : nullptr,
                              program,
                              sizeof(program));
    records = d_test_registered(_begin,
                                _end,
                                program,
                                &count);

    // nothing registered
    if (count == 0)
    {
        std::fprintf(stderr,
                     "note: no test is registered\n");
    }

    // room for every name first, so none moves while the specs point at it
    names.reserve(count);

    // each record a test; a new module or block where the name changes
    for (std::size_t i = 0; i < count; i++)
    {
        const struct dj_test_registration* const r = records[i];
        DTestSpec                                 test{};

        (void)d_test_registered_module(r->module,
                                       program,
                                       module,
                                       sizeof(module));

        if ( (names.empty()) ||
             (names.back() != module) )
        {
            DModuleSpec spec{};

            names.emplace_back(module);
            spec.name       = names.back().c_str();
            spec.descriptor = spec.name;
            modules.push_back(spec);
        }

        // a contract's instance, a block of its own
        if (r->contract != nullptr)
        {
            modules.back().blocks.push_back(contract_block(*r->contract,
                                                           r->tags));

            continue;
        }

        if ( (modules.back().blocks.empty())                          ||
             (static_cast<bool>(modules.back().blocks.back().setup))  ||
             (std::strcmp(modules.back().blocks.back().name,
                          r->block) != 0) )
        {
            DBlockSpec block{};

            block.name       = r->block;
            block.descriptor = r->block;
            modules.back().blocks.push_back(block);
        }

        test.name       = r->name;
        test.descriptor = r->descriptor;
        test.fn         = r->fn;
        test.timeout_ms = r->timeout_ms;
        test.tags       = r->tags;
        test.each       = r->each;
        test.file       = r->file;
        test.line       = (r->line > 0) ? static_cast<unsigned long>(r->line)
                                        : 0u;
        modules.back().blocks.back().tests.push_back(test);
    }

    std::free(records);

    return run_suite(_argc,
                     _argv,
                     program,
                     program,
                     modules,
                     program);
}

NS_END  // test
NS_END  // djinterp

// D_TEST_CPP_RUN_REGISTERED
//   macro: runs every registered test through the C++ face (run_registered),
// the section read in the unit that calls it, which is the executable's.
#define D_TEST_CPP_RUN_REGISTERED(_argc, _argv)                                \
    ::djinterp::test::run_registered((_argc),                                  \
                                     (_argv),                                  \
                                     D_INTERNAL_TEST_SECTION_BEGIN,            \
                                     D_INTERNAL_TEST_SECTION_END)

// D_TEST_CPP_MAIN
//   macro: a main that runs every registered test through the C++ face, at
// file scope.
#define D_TEST_CPP_MAIN                                                        \
    int                                                                        \
    main(                                                                      \
        int   _argc,                                                           \
        char* _argv[]                                                          \
    )                                                                          \
    {                                                                          \
        return D_TEST_CPP_RUN_REGISTERED(_argc,                                \
                                         _argv);                               \
    }

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_DEFAULTS_HPP
