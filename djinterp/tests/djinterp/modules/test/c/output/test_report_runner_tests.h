/*******************************************************************************
* djinterp [test.output]                              test_report_runner_tests.h
*
* The suite of DTest's C runner front end, test_report_runner.h: making and
* configuring a builder, what each call records, the console it prints and
* where that goes, finishing, the table runner, the checks of a value, and
* the documents a run writes.
*   The console is read back through a string ostream (the capture below),
* or through a file where the test is about files. Exact texts are held
* here for the cases a reader should see whole; the C++ suite's parity block
* holds the two faces' consoles to each other over random runs.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_runner_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURES
    --------
2.  TESTS
    -----
    1.  The builder
    2.  The console
    3.  Finishing
    4.  The documents
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_REPORT_RUNNER_TESTS_H
#define DJINTERP_TESTS_C_TEST_REPORT_RUNNER_TESTS_H 1

// std
#include <string.h>  // memset
// djinterp
#include "../../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_init_string
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_runner.h"  // the builder


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_RULE_EQ
//   macro: the console's heavy rule and its line's end, at the default width.
#define D_TESTS_RULE_EQ                                                        \
    "========================================"                                 \
    "========================================\n"

// D_TESTS_RULE_DASH
//   macro: the console's light rule and its line's end.
#define D_TESTS_RULE_DASH                                                      \
    "----------------------------------------"                                 \
    "----------------------------------------\n"

// d_tests_report_capture
//   struct: a builder's console, caught in a string through an ostream.
struct d_tests_report_capture
{
    struct dj_ostream os;    // the stream the builder writes
    struct dj_string  text;  // what it wrote
};

/*
d_tests_report_capture_open
  Makes a builder with its console caught, in no colour and in automatic
units; whether the stream was made.
*/
D_STATIC_INLINE
bool
d_tests_report_capture_open(
    struct d_tests_report_capture* _capture,
    struct dj_test_report_builder* _builder
)
{
    memset(_capture,
           0,
           sizeof(*_capture));

    d_test_report_builder_init(_builder);

    _builder->options.ostream   = &_capture->os;
    _builder->options.output    = NULL;
    _builder->options.color     = D_TEST_SUITE_COLOR_NEVER;
    _builder->options.time_unit = D_TEST_SUITE_TIME_AUTO;

    return (d_ostream_init_string(&_capture->os,
                                  &_capture->text) == 1);
}

/*
d_tests_report_capture_text
  What the builder has written so far, as a C string.
*/
D_STATIC_INLINE
const char*
d_tests_report_capture_text(
    struct d_tests_report_capture* _capture
)
{
    (void)d_ostream_flush(&_capture->os);

    return d_test_report_text(&_capture->text);
}

/*
d_tests_report_capture_clear
  Forgets what the builder has written so far. The string is the stream's
while it is open, so the stream is closed, the string emptied, and the
stream made again in the same place, where the builder still finds it.
*/
D_STATIC_INLINE
void
d_tests_report_capture_clear(
    struct d_tests_report_capture* _capture
)
{
    (void)d_ostream_close(&_capture->os);

    d_string_clear(&_capture->text);

    (void)d_ostream_init_string(&_capture->os,
                                &_capture->text);

    return;
}

/*
d_tests_report_capture_close
  Releases the capture and the builder.
*/
D_STATIC_INLINE
void
d_tests_report_capture_close(
    struct d_tests_report_capture* _capture,
    struct dj_test_report_builder* _builder
)
{
    d_test_report_builder_free(_builder);

    (void)d_ostream_close(&_capture->os);
    d_string_free_contents(&_capture->text);

    return;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The builder
//------------------------------------------------------------------------------

bool
d_tests_test_report_runner_init(void);

bool
d_tests_test_report_runner_records(void);

bool
d_tests_test_report_runner_default_module(void);

bool
d_tests_test_report_runner_no_unit(void);

bool
d_tests_test_report_runner_lost(void);

bool
d_tests_test_report_runner_null_arguments(void);

// 2.2    The console
//------------------------------------------------------------------------------

bool
d_tests_test_report_runner_banner(void);

bool
d_tests_test_report_runner_lines(void);

bool
d_tests_test_report_runner_rows(void);

bool
d_tests_test_report_runner_colour(void);

bool
d_tests_test_report_runner_quiet(void);

bool
d_tests_test_report_runner_where(void);

// 2.3    Finishing
//------------------------------------------------------------------------------

bool
d_tests_test_report_runner_finish_passed(void);

bool
d_tests_test_report_runner_finish_failed(void);

bool
d_tests_test_report_runner_named_tests(void);

bool
d_tests_test_report_runner_value_checks(void);

// 2.4    The documents
//------------------------------------------------------------------------------

bool
d_tests_test_report_runner_document_options(void);

bool
d_tests_test_report_runner_document_setters(void);

bool
d_tests_test_report_runner_document_loose(void);

bool
d_tests_test_report_runner_document_packed(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------

#ifdef DTEST_SPEC_MODE

// dj_internal_tests_report_runner_builder_rows
//   constant: the builder block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_runner_builder_rows[] =
{
    D_TEST_CASE(d_tests_test_report_runner_init,
                "defaults, seeded options, the report's texts; free keeps "
                "the options"),
    D_TEST_CASE(d_tests_test_report_runner_records,
                "each call records what the C++ builder's does, value for "
                "value"),
    D_TEST_CASE(d_tests_test_report_runner_default_module,
                "a unit with no module opens \"tests\", once"),
    D_TEST_CASE(d_tests_test_report_runner_no_unit,
                "a check with no unit open does nothing; a row stays the "
                "caller's"),
    D_TEST_CASE(d_tests_test_report_runner_lost,
                "a result memory could not hold is printed, said and fails "
                "the run"),
    D_TEST_CASE(d_tests_test_report_runner_null_arguments,
                "every call takes NULL without harm and answers as its "
                "contract says")
};

// dj_internal_tests_report_runner_console_rows
//   constant: the console block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_runner_console_rows[] =
{
    D_TEST_CASE(d_tests_test_report_runner_banner,
                "a module's banner, with its description and without"),
    D_TEST_CASE(d_tests_test_report_runner_lines,
                "a unit's line, its band, a check's line, a test's line and "
                "the close"),
    D_TEST_CASE(d_tests_test_report_runner_rows,
                "a counted row: its tag, count, time and what it said; not "
                "run"),
    D_TEST_CASE(d_tests_test_report_runner_colour,
                "tags in their colours when asked, and only the tags"),
    D_TEST_CASE(d_tests_test_report_runner_quiet,
                "the console off, or output none, prints nothing and records "
                "all"),
    D_TEST_CASE(d_tests_test_report_runner_where,
                "the output by name, the ostream, the file, the stream, in "
                "that order")
};

// dj_internal_tests_report_runner_finish_rows
//   constant: the finishing block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_runner_finish_rows[] =
{
    D_TEST_CASE(d_tests_test_report_runner_finish_passed,
                "a passing run's whole console, and exit code 0"),
    D_TEST_CASE(d_tests_test_report_runner_finish_failed,
                "a failing run: its boxes, the stop, the time, exit code 1"),
    D_TEST_CASE(d_tests_test_report_runner_named_tests,
                "a table of tests as one module; NULL tables refused"),
    D_TEST_CASE(d_tests_test_report_runner_value_checks,
                "integers to their extremes, truth values and strings, each "
                "shown")
};

// dj_internal_tests_report_runner_document_rows
//   constant: the documents block's rows.
static const struct dj_test_case_spec
dj_internal_tests_report_runner_document_rows[] =
{
    D_TEST_CASE(d_tests_test_report_runner_document_options,
                "--document, --split and --output-file: defaults, every "
                "format's name, refusals"),
    D_TEST_CASE(d_tests_test_report_runner_document_setters,
                "each call sets what it says; free keeps the options and "
                "the packaging"),
    D_TEST_CASE(d_tests_test_report_runner_document_loose,
                "a PDF of the run, one a module by pattern, none for other "
                "formats, none written said"),
    D_TEST_CASE(d_tests_test_report_runner_document_packed,
                "in a container, chosen or named for the report; compressed "
                "with the codec's suffix")
};

// dj_internal_tests_test_report_runner_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec
dj_internal_tests_test_report_runner_blocks[] =
{
    { "builder",
      "making a builder, and what each call records",
      dj_internal_tests_report_runner_builder_rows,
      sizeof(dj_internal_tests_report_runner_builder_rows) /
          sizeof(dj_internal_tests_report_runner_builder_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "console",
      "what the console prints, and where",
      dj_internal_tests_report_runner_console_rows,
      sizeof(dj_internal_tests_report_runner_console_rows) /
          sizeof(dj_internal_tests_report_runner_console_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "finish",
      "finishing a run, the table runner and the checks of a value",
      dj_internal_tests_report_runner_finish_rows,
      sizeof(dj_internal_tests_report_runner_finish_rows) /
          sizeof(dj_internal_tests_report_runner_finish_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "documents",
      "the documents a run writes, and the options that choose them",
      dj_internal_tests_report_runner_document_rows,
      sizeof(dj_internal_tests_report_runner_document_rows) /
          sizeof(dj_internal_tests_report_runner_document_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// dj_internal_tests_test_report_runner_module
//   constant: the suite.
static const struct dj_test_module_spec
dj_internal_tests_test_report_runner_module =
{
    "test_report_runner",
    "test.output: DTest's C runner front end",
    dj_internal_tests_test_report_runner_blocks,
    sizeof(dj_internal_tests_test_report_runner_blocks) /
        sizeof(dj_internal_tests_test_report_runner_blocks[0]),
    NULL,
    NULL,
    NULL
};

// d_tests_test_report_runner_spec
//   function: the suite's module spec, for the runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_report_runner_spec(void)
{
    return &dj_internal_tests_test_report_runner_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_REPORT_RUNNER_TESTS_H
