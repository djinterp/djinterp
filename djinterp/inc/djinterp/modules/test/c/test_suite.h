/*******************************************************************************
* djinterp [c][test]                                                test_suite.h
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
* NOT THREAD-SAFE
* ---------------
*   A suite is built and run by one thread, and D_TEST_REQUIRE reaches the suite
* being run, or the check sink installed, through a file-scope pointer, so one
* suite runs at a time in a process. Tests that start threads join them before
* they return.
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
*   struct dj_test_suite_options: how much the report shows
* (D_TEST_SUITE_SHOW_*), whether each module prints its results table, a
* filter on test paths, and where the report goes: a C stream (stdout unless
* set), a dj_ostream of c/util/ostream (a file, the console or a string),
* which wins over the stream when set, or a path or nowhere by name.
* d_test_run_modules reads them from the command line: --failures, --tests
* (the default), --checks, --no-table, --filter=TEXT,
* --output=stdout|stderr|none|PATH and --help.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/test_suite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.01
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
    3.  Where the report goes
         1.  D_TEST_SUITE_OUTPUT_NONE
2.  TYPES
    -----
    1.  The suite and its summary
         1.  dj_test_suite
         2.  dj_test_summary
    2.  Options
         1.  dj_test_suite_options
    3.  Specs
         1.  fn_test_case
         2.  dj_test_case_spec
         3.  dj_test_block_spec
         4.  dj_test_module_spec
    4.  Text
         1.  dj_test_text
    5.  Sinks
         1.  dj_test_check_sink
3.  FUNCTIONS
    ---------
    1.  Lifetime and options
    2.  Building a suite
    3.  Running a suite
    4.  Support for the check macros
    5.  Check helpers
    6.  Comparing text
    7.  Shared with the C++ face
4.  CHECK MACROS
    ------------
    1.  Imperative checks
         1.  D_TEST_CHECK
         2.  D_TEST_CHECK_MSG
         3.  D_TEST_CHECK_TEXT
    2.  Spec checks
         1.  D_TEST_REQUIRE
         2.  D_TEST_SKIP
         3.  D_TEST_NOTE
         4.  D_TEST_EXPECT
         5.  D_TEST_REQUIRE_TEXT
         6.  D_TEST_EXPECT_TEXT
    3.  Spec rows
         1.  D_TEST_CASE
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

// 1.3    Where the report goes
//------------------------------------------------------------------------------
// 1.3.1
// D_TEST_SUITE_OUTPUT_NONE
//   constant: the output that takes no report at all, as --output=none sets
// it. An options' output equal to it, by its text, writes nothing; any other
// output is a path.
#define D_TEST_SUITE_OUTPUT_NONE   "none"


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
    size_t modules;        // modules opened
    size_t tests;          // tests opened
    size_t tests_failed;   // tests with a failing check, or with none at all
    size_t tests_skipped;  // tests skipped
    size_t checks;         // checks made
    size_t checks_failed;  // checks that failed
};

// 2.2    Options
//------------------------------------------------------------------------------
// 2.2.1
// dj_test_suite_options
//   struct: what a run reports and where. d_test_suite_options_init sets the
// defaults: every test listed, the results table on, stdout, no filter.
//   The report goes to the first of these that is set: output, by name (a
// path the run opens, writes and closes, or D_TEST_SUITE_OUTPUT_NONE for no
// report); ostream; stream; and stdout. Neither text is copied, and the
// stream, the ostream and the texts must outlive the run.
struct dj_test_suite_options
{
    int                show;     // D_TEST_SUITE_SHOW_*
    bool               table;    // print each module's |...| results table
    bool               color;    // reserved: the report has no color yet
    FILE*              stream;   // where the report goes; NULL is stdout
    const char*        filter;   // run only spec tests whose path holds it
    struct dj_ostream* ostream;  // where the report goes, over stream
    const char*        output;   // a path, or D_TEST_SUITE_OUTPUT_NONE
};

// 2.3    Specs
//------------------------------------------------------------------------------
// 2.3.1
// fn_test_case
//   function pointer: a spec test. It checks with D_TEST_REQUIRE and returns
// true at its end; returning false fails the test too.
typedef bool (*fn_test_case)(void);

// 2.3.2
// dj_test_case_spec
//   struct: one test of a spec, a row of C++'s test_spec: its name (the
// function's), a one-clause descriptor of what it verifies, and the function.
struct dj_test_case_spec
{
    const char*  name;
    const char*  descriptor;
    fn_test_case fn;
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
};


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================


// 3.1    Lifetime and options
//------------------------------------------------------------------------------
/**
 * @brief Creates an empty suite, with the default options.
 *
 * @return the suite, or `NULL` if allocation failed.
 * @post The suite belongs to the caller, who releases it with
 *       d_test_suite_free.
 */
struct dj_test_suite*
     d_test_suite_new(void);

/**
 * @brief Releases a suite and everything it recorded.
 *
 * @param[in] _suite  the suite; may be `NULL`.
 * @post `_suite` is invalid.
 */
void d_test_suite_free(struct dj_test_suite* _suite);

/**
 * @brief Sets options to the defaults: every test listed, the results table
 *        on, stdout, no filter, no ostream and no output.
 *
 * @param[out] _options  the options to set; `NULL` is ignored.
 */
void d_test_suite_options_init(struct dj_test_suite_options* _options);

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
int  d_test_suite_options_parse(struct dj_test_suite_options* _options,
                                int                           _argc,
                                char**                        _argv);

/**
 * @brief Sets what a suite reports and where.
 *
 * @param[in,out] _suite    the suite.
 * @param[in]     _options  the options, copied; the filter and output texts
 *                          are not, so they must outlive the run, as must the
 *                          stream and the ostream.
 */
void d_test_suite_set_options(struct dj_test_suite*               _suite,
                              const struct dj_test_suite_options* _options);

// 3.2    Building a suite
//------------------------------------------------------------------------------
// Each open call starts a node beneath the one before it: a block belongs to
// the module open last, a test to the block open last (or to the module, when
// it has none). The names are copied. A call returns false when the suite is
// NULL or could not grow, and the suite then reports
// D_TEST_SUITE_EXIT_ERROR.
bool d_test_suite_module(struct dj_test_suite* _suite,
                         const char*           _name);

bool d_test_suite_block(struct dj_test_suite* _suite,
                        const char*           _name);

bool d_test_suite_test(struct dj_test_suite* _suite,
                       const char*           _name);

/**
 * @brief Gives the node opened last its descriptor: one clause saying what it
 *        verifies, as a spec row's descriptor does.
 *
 * @param[in,out] _suite       the suite.
 * @param[in]     _descriptor  the text, copied; `NULL` clears it.
 * @return `true` if recorded, `false` when nothing is open or out of memory.
 */
bool d_test_suite_describe(struct dj_test_suite* _suite,
                           const char*           _descriptor);

/**
 * @brief Attaches a note to the node opened last: what a check cannot carry,
 *        such as the value a failed check got, or a module's build profile.
 *
 * @note The report prints a note beneath its node, in the order it was made
 *       among that node's checks. At D_TEST_SUITE_SHOW_CHECKS every note is
 *       printed; otherwise a test's notes are printed when the test fails, and
 *       a module's or block's when a test beneath it fails. A note's text may
 *       run to several lines; a final newline is dropped.
 *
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
bool d_test_suite_note(struct dj_test_suite* _suite,
                       const char*           _format,
                       ...) D_FORMAT_PRINTF(2, 3);

/**
 * @brief d_test_suite_note with its arguments as a `va_list`, for a helper
 *        that takes its own format.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _format  a printf format.
 * @param[in]     _args    its arguments; read as vsnprintf reads them.
 * @return as d_test_suite_note.
 */
bool d_test_suite_vnote(struct dj_test_suite* _suite,
                        const char*           _format,
                        va_list               _args) D_FORMAT_PRINTF(2, 0);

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
bool d_test_suite_check(struct dj_test_suite* _suite,
                        bool                  _result,
                        const char*           _expr,
                        const char*           _file,
                        int                   _line);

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
bool d_test_suite_check_msg(struct dj_test_suite* _suite,
                            bool                  _result,
                            const char*           _name,
                            const char*           _message,
                            const char*           _file,
                            int                   _line);

/**
 * @brief Marks the test opened last as skipped: neither passed nor failed,
 *        and not empty.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _reason  why, for the report; copied; may be `NULL`.
 * @return `true` if recorded, `false` when no test is open or out of memory.
 */
bool d_test_suite_skip(struct dj_test_suite* _suite,
                       const char*           _reason);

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
bool d_test_suite_add_module(struct dj_test_suite*             _suite,
                             const struct dj_test_module_spec* _module);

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
int  d_test_suite_run(const struct dj_test_suite* _suite,
                      struct dj_test_summary*     _summary);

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
int  d_test_run_modules(int                                      _argc,
                        char**                                   _argv,
                        const char*                              _title,
                        const struct dj_test_module_spec* const* _modules,
                        size_t                                   _count);

// 3.4    Support for the check macros
//------------------------------------------------------------------------------
// The spec macros below reach the suite being run, which
// d_test_suite_add_module sets for the length of each test function, through
// these; or, while one is installed, a check sink (2.5.1), which takes the
// place of any suite. With neither, a failure is written to stderr (a text
// check's note with it), and D_TEST_REQUIRE still returns false from the
// test; a note is dropped. d_test_suite_check_text_at is
// d_test_suite_check_text with the place the check was made, which the text
// macros pass.
bool d_test_suite_require(bool        _result,
                          const char* _expr,
                          const char* _file,
                          int         _line);

void d_test_suite_skip_current(const char* _reason);

bool d_test_suite_note_current(const char* _format,
                               ...) D_FORMAT_PRINTF(1, 2);

bool d_test_suite_check_text_at(struct dj_test_suite* _suite,
                                const char*           _name,
                                struct dj_test_text   _actual,
                                struct dj_test_text   _expected,
                                const char*           _file,
                                int                   _line);

/**
 * @brief Installs a check sink, until the call that gives back the one it
 *        returns.
 *
 * @param[in] _sink  the sink, which must outlive its installation; `NULL`
 *                   installs none, so the spec macros reach the suite being
 *                   run, or stderr.
 * @return the sink installed before, to install again when this one is done;
 *         `NULL` if there was none.
 *
 * While a sink is installed, the spec macros' checks, skips and notes go to
 * it and to no suite, as does a check made with a `NULL` suite. A spec test
 * that d_test_suite_add_module runs meanwhile hides it for its length, so a
 * C suite run from inside a sink's test keeps its own checks. Calls nest: a
 * runner installs its sink, runs the test, and installs again what it was
 * given back.
 */
const struct dj_test_check_sink*
d_test_suite_set_check_sink(const struct dj_test_check_sink* _sink);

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
bool d_test_suite_str_equal(const char* _a,
                            const char* _b);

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
struct dj_test_text d_test_text_buffer(const char* _text,
                                       size_t      _length);

/**
 * @brief A text in memory, up to its terminating NUL.
 *
 * @param[in] _text  the string; `NULL` is no text, which fails a comparison.
 * @return the text.
 */
struct dj_test_text d_test_text_cstr(const char* _text);

/**
 * @brief A text in a file, read whole, in binary, when it is compared.
 *
 * @param[in] _path  the file's path; it must outlive the check. A file that
 *                   cannot be read, or a `NULL` path, fails a comparison, and
 *                   the note names the path and why.
 * @return the text.
 */
struct dj_test_text d_test_text_file(const char* _path);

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
bool d_test_suite_check_text(struct dj_test_suite* _suite,
                             const char*           _name,
                             struct dj_test_text   _actual,
                             struct dj_test_text   _expected);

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
size_t d_internal_test_suite_display_width(const char* _text,
                                           size_t      _length);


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

// 4.3    Spec rows
//------------------------------------------------------------------------------
// 4.3.1
// D_TEST_CASE
//   macro: one row of a spec table, { "_fn", _descriptor, &_fn }, so a row's
// name is always its function's. C's dj_test_case_spec and C++'s test_spec
// (test_defaults.hpp) have the same three fields in the same order, so it
// writes a row of either; a C++ table reaches it by including this header.
#define D_TEST_CASE(_fn, _descriptor)                                         \
    { #_fn, (_descriptor), &_fn }


D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SUITE_H
