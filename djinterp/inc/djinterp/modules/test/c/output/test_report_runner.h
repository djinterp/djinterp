/*******************************************************************************
* djinterp [test.output]                                    test_report_runner.h
*
* The runner's front end for a DTest report, for C.
*   The C face of test_report_runner.hpp's DReportBuilder. A builder gathers a
* run into a struct dj_test_report (test_report.h) while it prints the live
* console report: a banner for each module, a line for each unit test and
* each check, then at the end each module's box of results, the summary
* across modules, the overall assessment and a last tally. Its console reads
* as the C++ builder's does, character for character, which a parity block
* of the C++ suite holds it to.
*
*   WHERE THE CONSOLE GOES. The builder keeps a struct dj_test_suite_options,
* the C suites' own, and reads from it what the console needs: where it goes,
* its colour and its unit of time. The first of these that is set wins:
* `output`, by name (D_TEST_SUITE_OUTPUT_NONE, or a file the builder opens
* and closes); `ostream`; the builder's own file (d_test_report_builder_
* set_file); `stream`; the console stream (d_test_suite_console). The rest of
* the options are a suite's, and the builder leaves them alone.
*
*   THE DOCUMENTS. Once the assessment is printed, finish writes the
* documents the options ask for, as the C++ builder does: with `document`
* D_DOC_FORMAT_PDF, the report as a PDF (test_report_pdf.h), one for the run
* or one a module (`split`), named by `output_file` or by the builder's
* file-name pattern, and written loose, compressed or in one container, as
* its packaging says (test_packaging.h). The console names each file
* written, or says that none was. Any other format writes nothing, as in
* the C++.
*   Where the faces differ: the C builder always has packaging, which the
* C++ builder has only under D_TEST_REPORT_ENABLE_ARCHIVE; and the C suites'
* options have no silent level, so a run whose console is on always says
* when no document was written.
*
*   MEMORY. A result the builder could not record (memory ran out) is still
* printed, but is lost from the report; the builder remembers it, the
* assessment says so, and finish fails the run, so a report missing a result
* never passes.
*
* HOW TO USE
* ----------
*     struct dj_test_report_builder rb;
*     int                           code = 0;
*
*     d_test_report_builder_init(&rb);
*     d_test_report_builder_set_title(&rb, "nightly");
*
*     d_test_report_builder_module(&rb, "parse", "the parser");
*     d_test_report_builder_run(&rb, "empty input", &tests_empty_input);
*
*     d_test_report_builder_open_unit(&rb, "tokens", NULL);
*     D_TEST_REPORT_CHECK_UINT(&rb, token_count(&tokens), 4u);
*     d_test_report_builder_close_unit(&rb);
*     d_test_report_builder_use_pdf(&rb, "nightly.pdf");
*
*     code = d_test_report_builder_finish(&rb);
*     d_test_report_builder_free(&rb);
*
*   d_test_report_run_named_tests runs a table of named bool(void) tests as
* one module, in one call.
*
* OPTIONS
* -------
*   A struct dj_test_suite_options, as above: d_test_report_builder_init
* starts from d_test_suite_options_init's, d_test_report_builder_init_with
* from the caller's; its document, split and output_file choose the
* documents. The builder's own: its file-name pattern, and its packaging, a
* struct dj_output_config whose defaults are DTest's knobs.
*
* CONFIGURATION
* -------------
*   D_TEST_REPORT_RULE_COLS sets the console rule's width (80), as it does
* for the C++ face. cfg_test_output.h's knobs choose a new builder's
* packaging.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_report_runner.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BUILDER
    -----------
    1.  Making and configuring
    2.  Recording
    3.  Finishing
    4.  The documents
2.  RUNNING A TABLE OF TESTS
    ------------------------
3.  CHECKS OF A VALUE
    -----------------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_REPORT_RUNNER_H
#define DJINTERP_C_TEST_OUTPUT_TEST_REPORT_RUNNER_H 1

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../../../../c/dstring.h"   // dj_string
#include "../../../../c/util/output/output_packaging.h"  // dj_output_config
#include "../test_suite.h"           // dj_test_suite_options, fn_test_case
#include "../test_common.h"          // dj_test_int, dj_test_uint
#include "./test_report.h"           // dj_test_report
#include "../test_suite_options.h"  // dj_test_suite_options


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE BUILDER
//==============================================================================

// D_TEST_REPORT_RULE_COLS
//   macro: the console rule's width, in columns; the C++ face reads the same
// macro.
#ifndef D_TEST_REPORT_RULE_COLS
    #define D_TEST_REPORT_RULE_COLS 80
#endif  // D_TEST_REPORT_RULE_COLS

// dj_test_report_builder
//   struct: gathers a run into a report while it prints the live console
// report. Its members are public, to read: `report` is the report as it
// gathers, and `options` the options the console reads, which a runner may
// set between calls. The rest is the builder's to keep.
struct dj_test_report_builder
{
    struct dj_test_report        report;          // the report, as it gathers
    struct dj_test_suite_options options;         // where the console goes
    size_t                       module_index;    // the current module's place
    bool                         have_module;     // whether a module is open
    bool                         console;         // whether the console is on
    FILE*                        file;            // where the console goes,
                                                  // over `stream`; or NULL
    FILE*                        opened;          // the output file it opened
    bool                         unopened;        // the output file would not
                                                  // open
    bool                         color;           // whether it has colour
    bool                         module_dropped;  // the module last asked for
                                                  // could not be had
    bool                         unit_dropped;    // the unit last asked for
                                                  // could not be had
    bool                         lost;            // a result was not recorded
    struct dj_string             file_name_pattern;  // names each document,
                                                     // when set
    struct dj_output_config      packaging;          // how the documents are
                                                     // packed
};

// 1.1    Making and configuring
//------------------------------------------------------------------------------

/**
 * @brief Makes a builder with the C suites' default options, the console on.
 *
 * @param[out] _builder  the builder; `NULL` is ignored.
 */
void
d_test_report_builder_init(
    struct dj_test_report_builder* _builder
);

/**
 * @brief Makes a builder seeded with the caller's options, the console on.
 *
 * @param[out] _builder  the builder; `NULL` is ignored.
 * @param[in]  _options  the options, copied in; `NULL` gives the defaults.
 *                       Its pointers (the stream, the ostream, the output's
 *                       name) are kept, not copied, and must outlive the
 *                       builder.
 */
void
d_test_report_builder_init_with(
    struct dj_test_report_builder*      _builder,
    const struct dj_test_suite_options* _options
);

/**
 * @brief Releases the report, and closes the output file the builder
 *        opened; the builder is then as d_test_report_builder_init_with
 *        leaves it, its options kept.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 */
void
d_test_report_builder_free(
    struct dj_test_report_builder* _builder
);

/**
 * @brief Sets the report's title.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _title    the title; `NULL` leaves it as it is.
 * @return `false` when `_builder` is `NULL` or memory could not be had.
 */
bool
d_test_report_builder_set_title(
    struct dj_test_report_builder* _builder,
    const char*                    _title
);

/**
 * @brief Sets the report's subtitle.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder   the builder.
 * @param[in]     _subtitle  the subtitle; `NULL` leaves it as it is.
 * @return `false` when `_builder` is `NULL` or memory could not be had.
 */
bool
d_test_report_builder_set_subtitle(
    struct dj_test_report_builder* _builder,
    const char*                    _subtitle
);

/**
 * @brief Sets the report's author.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _author   the author; `NULL` leaves it as it is.
 * @return `false` when `_builder` is `NULL` or memory could not be had.
 */
bool
d_test_report_builder_set_author(
    struct dj_test_report_builder* _builder,
    const char*                    _author
);

/**
 * @brief Sets the run's description.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder      the builder.
 * @param[in]     _description  the description; `NULL` leaves it as it is.
 * @return `false` when `_builder` is `NULL` or memory could not be had.
 */
bool
d_test_report_builder_set_description(
    struct dj_test_report_builder* _builder,
    const char*                    _description
);

/**
 * @brief Sets the report's notes.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _notes    the notes; `NULL` leaves them as they are.
 * @return `false` when `_builder` is `NULL` or memory could not be had.
 */
bool
d_test_report_builder_set_notes(
    struct dj_test_report_builder* _builder,
    const char*                    _notes
);

/**
 * @brief Turns the console on or off.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in]     _on       whether it is on.
 */
void
d_test_report_builder_set_console(
    struct dj_test_report_builder* _builder,
    bool                           _on
);

/**
 * @brief Sends the console to `_file`, over the options' stream; a named
 *        output and an ostream still win.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in]     _file     the file; `NULL` gives the options' stream back.
 */
void
d_test_report_builder_set_file(
    struct dj_test_report_builder* _builder,
    FILE*                          _file
);

// 1.2    Recording
//------------------------------------------------------------------------------

/**
 * @brief Opens a new module, prints its banner, and makes it the module
 *        later calls record into.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder      the builder.
 * @param[in]     _name         its name; `NULL` is "".
 * @param[in]     _description  its description; `NULL` or "" for none.
 * @return the stored module, good until the next module; `NULL` when
 *         `_builder` is `NULL` or memory could not be had, what follows
 *         then lost until the next module.
 */
struct dj_test_report_module*
d_test_report_builder_module(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description
);

/**
 * @brief Runs a boolean unit test, records it as a unit of one check in the
 *        current module, and prints its line at once.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _name     the test's name; `NULL` is "".
 * @param[in]     _test     the test; `NULL` counts as a failure.
 * @return whether it passed; `false` when `_builder` is `NULL`.
 * @post A module is open: a default one, "tests", when none was.
 */
bool
d_test_report_builder_run(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    fn_test_case                   _test
);

/**
 * @brief Records a unit whose result is already known, and prints its line:
 *        d_test_report_builder_run without a test to call.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in]     _name     the unit's name; `NULL` is "".
 * @param[in]     _ok       whether it passed.
 * @post A module is open: a default one, "tests", when none was.
 */
void
d_test_report_builder_unit(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    bool                           _ok
);

/**
 * @brief Opens a unit of several checks in the current module and prints its
 *        band; checks and d_test_report_builder_close_unit follow.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder      the builder; `NULL` is ignored.
 * @param[in]     _name         the unit's name; `NULL` is "".
 * @param[in]     _description  its descriptor, the test card's line of
 *                              description; `NULL` for none.
 * @post A module is open: a default one, "tests", when none was.
 */
void
d_test_report_builder_open_unit(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description
);

/**
 * @brief Records a check with its expression and the values expected and
 *        found, and prints its line. The D_TEST_REPORT_CHECK_* macros take
 *        all three from one comparison.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder     the builder; `NULL` is ignored.
 * @param[in]     _expression  the expression checked; `NULL` is "".
 * @param[in]     _expected    the value expected, as text; `NULL` is "".
 * @param[in]     _actual      the value found, as text; `NULL` is "".
 * @param[in]     _ok          whether it passed.
 *
 * Nothing happens when no unit is open.
 */
void
d_test_report_builder_check(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    const char*                    _expected,
    const char*                    _actual,
    bool                           _ok
);

/**
 * @brief Records a result with a name (a spec test's) and a descriptor in
 *        prose, with no values, and prints its line. A document renders such
 *        a row in the form of a test: its name and its description.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder      the builder; `NULL` is ignored.
 * @param[in]     _name         the test's name; `NULL` is "".
 * @param[in]     _description  its descriptor; `NULL` is "".
 * @param[in]     _ok           whether it passed.
 *
 * Nothing happens when no unit is open.
 */
void
d_test_report_builder_check_test(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    const char*                    _description,
    bool                           _ok
);

/**
 * @brief Records a row built whole, as a spec runner builds one for each
 *        test (its expression the test's name, its description the
 *        descriptor, its checks counted, and passed, failed or skipped),
 *        taking what it holds; prints its line, with its count, and what the
 *        test said after it, a line each.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in,out] _row      the row; on success it is left empty and pending,
 *                          as d_test_report_unit_take_check leaves it. `NULL`
 *                          is ignored.
 *
 * Nothing happens when no unit is open: the row is then as it was, still
 * the caller's to free.
 */
void
d_test_report_builder_take_row(
    struct dj_test_report_builder* _builder,
    struct dj_test_report_check*   _row
);

/**
 * @brief Prints the current unit's closing line: passed, failed or not run.
 *
 * @param[in] _builder  the builder; `NULL` is ignored.
 *
 * Nothing happens when no unit is open or the console is off.
 */
void
d_test_report_builder_close_unit(
    const struct dj_test_report_builder* _builder
);

// 1.3    Finishing
//------------------------------------------------------------------------------

/**
 * @brief Prints each module's box of results, the summary across modules
 *        and the overall assessment, writes the documents the options ask
 *        for and names them, then prints a last tally of unit tests and
 *        flushes the console.
 *
 * @param[in,out] _builder  the builder.
 * @return the process's exit code: 0 when the whole run passed, every
 *         result was recorded and the output file opened; 1 otherwise,
 *         `NULL` included.
 *
 * The builder keeps its report, to read or finish again, until
 * d_test_report_builder_free.
 */
int
d_test_report_builder_finish(
    struct dj_test_report_builder* _builder
);

// 1.4    The documents
//------------------------------------------------------------------------------

/**
 * @brief Chooses the PDF document and, when given, its path: the one call
 *        a runner needs to have finish write a PDF.
 *
 * @param[in,out] _builder      the builder; `NULL` is ignored.
 * @param[in]     _output_file  the path, kept, not copied; `NULL` or "" to
 *                              leave the path as it is.
 */
void
d_test_report_builder_use_pdf(
    struct dj_test_report_builder* _builder,
    const char*                    _output_file
);

/**
 * @brief Sets the document to write: the options' `document`.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in]     _format   an enum dj_doc_format; only D_DOC_FORMAT_PDF
 *                          writes one.
 */
void
d_test_report_builder_set_document(
    struct dj_test_report_builder* _builder,
    int                            _format
);

/**
 * @brief Sets the document's path: the options' `output_file`, a whole
 *        run's document's or the container's.
 *
 * @param[in,out] _builder      the builder; `NULL` is ignored.
 * @param[in]     _output_file  the path, kept, not copied; `NULL` for none.
 */
void
d_test_report_builder_set_output_file(
    struct dj_test_report_builder* _builder,
    const char*                    _output_file
);

/**
 * @brief Chooses one document for the whole run or one a module: the
 *        options' `split`.
 *
 * @param[in,out] _builder  the builder; `NULL` is ignored.
 * @param[in]     _split    D_TEST_SUITE_SPLIT_*.
 */
void
d_test_report_builder_set_split(
    struct dj_test_report_builder* _builder,
    int                            _split
);

/**
 * @brief Sets the pattern each document's file is named by, folded through
 *        test_report.h's d_test_report_file_name when the documents are
 *        written ({module}, {index}, {title}, {date}, {time}, {ext}).
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder  the builder.
 * @param[in]     _pattern  the pattern, copied; `NULL` or "" for the
 *                          default, "{module}.{ext}".
 * @return `false` when `_builder` is `NULL` or memory could not be had; the
 *         pattern is then as it was.
 */
bool
d_test_report_builder_set_file_name_pattern(
    struct dj_test_report_builder* _builder,
    const char*                    _pattern
);

/**
 * @brief Sets how the documents are packed: loose, compressed with a
 *        codec, or in one container, and each one's tuning.
 *
 * @param[in,out] _builder    the builder; `NULL` is ignored.
 * @param[in]     _packaging  the packaging, copied; `NULL` for DTest's
 *                            defaults (d_test_report_packaging_init). Its
 *                            naming and its container's name are the
 *                            builder's: each document keeps its name, and
 *                            the container is "report" with its format's
 *                            extension unless `output_file` names it.
 */
void
d_test_report_builder_set_packaging(
    struct dj_test_report_builder* _builder,
    const struct dj_output_config* _packaging
);


//==============================================================================
// 2.  RUNNING A TABLE OF TESTS
//==============================================================================

/**
 * @brief Runs a table of named tests as the units of one module, printing
 *        the live console report: the short path for a runner with only a
 *        table of tests.
 *
 * @warning Allocates.
 *
 * @param[in] _module       the module's name; `NULL` is "".
 * @param[in] _description  its description; `NULL` or "" for none.
 * @param[in] _names        the tests' names, `_count` of them.
 * @param[in] _tests        the matching tests, `_count` of them.
 * @param[in] _count        how many tests.
 * @param[in] _options      the options; `NULL` gives the defaults.
 * @return the process's exit code: 0 when every test passed; 1 otherwise,
 *         and when `_count` is not 0 and either table is `NULL`.
 */
int
d_test_report_run_named_tests(
    const char*                         _module,
    const char*                         _description,
    const char* const*                  _names,
    const fn_test_case*                 _tests,
    size_t                              _count,
    const struct dj_test_suite_options* _options
);


//==============================================================================
// 3.  CHECKS OF A VALUE
//==============================================================================

/**
 * @brief Records "_expression == expected" for signed integers, their values
 *        in decimal: D_TEST_REPORT_CHECK_INT's body. dj_test_int is the
 *        widest signed integer the unit has (test_common.h).
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder     the builder; `NULL` is ignored.
 * @param[in]     _expression  the expression, as text.
 * @param[in]     _expected    the value expected.
 * @param[in]     _actual      the value found.
 * @return whether they are equal.
 */
bool
d_test_report_builder_check_int(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    dj_test_int                    _expected,
    dj_test_int                    _actual
);

/**
 * @brief Records "_expression == expected" for unsigned integers, their
 *        values in decimal: D_TEST_REPORT_CHECK_UINT's body.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder     the builder; `NULL` is ignored.
 * @param[in]     _expression  the expression, as text.
 * @param[in]     _expected    the value expected.
 * @param[in]     _actual      the value found.
 * @return whether they are equal.
 */
bool
d_test_report_builder_check_uint(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    dj_test_uint                   _expected,
    dj_test_uint                   _actual
);

/**
 * @brief Records "_expression == expected" for truth values, as "true" or
 *        "false": D_TEST_REPORT_CHECK_BOOL's body.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder     the builder; `NULL` is ignored.
 * @param[in]     _expression  the expression, as text.
 * @param[in]     _expected    the value expected.
 * @param[in]     _actual      the value found.
 * @return whether they are equal.
 */
bool
d_test_report_builder_check_bool(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    bool                           _expected,
    bool                           _actual
);

/**
 * @brief Records "_expression == expected" for C strings, compared and shown
 *        as they are: D_TEST_REPORT_CHECK_STR's body.
 *
 * @warning Allocates.
 *
 * @param[in,out] _builder     the builder; `NULL` is ignored.
 * @param[in]     _expression  the expression, as text.
 * @param[in]     _expected    the text expected; `NULL` is "".
 * @param[in]     _actual      the text found; `NULL` is "".
 * @return whether they are equal, `NULL` and "" being equal.
 */
bool
d_test_report_builder_check_str(
    struct dj_test_report_builder* _builder,
    const char*                    _expression,
    const char*                    _expected,
    const char*                    _actual
);

// D_TEST_REPORT_CHECK_INT
//   macro: records `_expr == _expected` against the builder `_builder`, as
// the C++ face's D_CHECK_EQ does: the expression as text, then the two
// values, each evaluated once, in an order C leaves open. _INT compares as
// dj_test_int, _UINT as dj_test_uint (int64_t and uint64_t where the unit has
// them), _BOOL as truth values and _STR as C strings.
// Each gives whether they were equal.
//
//     D_TEST_REPORT_CHECK_UINT(&rb, token_count(&tokens), 4u);
#define D_TEST_REPORT_CHECK_INT(_builder, _expr, _expected)                    \
    d_test_report_builder_check_int((_builder),                                \
                                    #_expr,                                    \
                                    (dj_test_int)(_expected),                  \
                                    (dj_test_int)(_expr))

// D_TEST_REPORT_CHECK_UINT
//   macro: D_TEST_REPORT_CHECK_INT for unsigned values.
#define D_TEST_REPORT_CHECK_UINT(_builder, _expr, _expected)                   \
    d_test_report_builder_check_uint((_builder),                               \
                                     #_expr,                                   \
                                     (dj_test_uint)(_expected),                \
                                     (dj_test_uint)(_expr))

// D_TEST_REPORT_CHECK_BOOL
//   macro: D_TEST_REPORT_CHECK_INT for truth values.
#define D_TEST_REPORT_CHECK_BOOL(_builder, _expr, _expected)                   \
    d_test_report_builder_check_bool((_builder),                               \
                                     #_expr,                                   \
                                     ((_expected) ? true : false),             \
                                     ((_expr) ? true : false))

// D_TEST_REPORT_CHECK_STR
//   macro: D_TEST_REPORT_CHECK_INT for C strings.
#define D_TEST_REPORT_CHECK_STR(_builder, _expr, _expected)                    \
    d_test_report_builder_check_str((_builder),                                \
                                    #_expr,                                    \
                                    (_expected),                               \
                                    (_expr))

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_REPORT_RUNNER_H
