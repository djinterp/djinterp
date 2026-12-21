/*******************************************************************************
* djinterp [test.output]                      test_report_runner_tests_console.c
*
* The console block of test_report_runner_tests.h: the banner, the live
* lines, counted rows, colour, a console that is off or goes nowhere, and
* the order in which the destinations win.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_runner_tests_console.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_runner_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // FILE, fopen(_s), fread, fclose, remove, rewind
#include <string.h>  // strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_COMPILER_*


/*
d_internal_tests_report_runner_open
  Opens a scratch file, as every platform allows it: Microsoft's runtime is
given fopen_s, as it deprecates fopen (C4996), which /sdl makes an error.
*/
static FILE*
d_internal_tests_report_runner_open(
    const char* _path,
    const char* _mode
)
{
#if D_ENV_COMPILER_MSVC_FAMILY
    FILE* file = NULL;

    // fopen_s answers with the reason; the stream is NULL on failure
    if (fopen_s(&file,
                _path,
                _mode) != 0)
    {
        return NULL;
    }

    return file;
#else
    return fopen(_path,
                 _mode);
#endif  // D_ENV_COMPILER_MSVC_FAMILY
}

/*
d_internal_tests_report_runner_read
  Reads what a stream holds from its start into `_buffer` (at most `_size`
less one bytes), ending it; the text.
*/
static const char*
d_internal_tests_report_runner_read(
    FILE*  _file,
    char*  _buffer,
    size_t _size
)
{
    size_t n = 0;

    (void)fflush(_file);
    rewind(_file);

    n = fread(_buffer,
              1,
              _size - 1,
              _file);

    _buffer[n] = '\0';

    return _buffer;
}

/*
d_tests_test_report_runner_banner
  A module's banner: an empty line, a heavy rule, its name, a rule, its
description and a rule when it has one, and an empty line.
*/
bool
d_tests_test_report_runner_banner(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));

    (void)d_test_report_builder_module(&b,
                                       "parse",
                                       "the parser");
    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "\n"
                          D_TESTS_RULE_EQ
                          "TESTING MODULE: parse\n"
                          D_TESTS_RULE_EQ
                          "description: the parser\n"
                          D_TESTS_RULE_EQ
                          "\n") == 0);

    // no description, and an empty one, print no line for it
    d_tests_report_capture_clear(&cap);
    (void)d_test_report_builder_module(&b,
                                       "lex",
                                       NULL);
    (void)d_test_report_builder_module(&b,
                                       "scan",
                                       "");
    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "\n"
                          D_TESTS_RULE_EQ
                          "TESTING MODULE: lex\n"
                          D_TESTS_RULE_EQ
                          "\n"
                          "\n"
                          D_TESTS_RULE_EQ
                          "TESTING MODULE: scan\n"
                          D_TESTS_RULE_EQ
                          "\n") == 0);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_lines
  A unit's line; a rich unit's band, its check of values, its named test, and
its close, passed or failed; an empty unit closes as failed, as nothing in
it passed.
*/
bool
d_tests_test_report_runner_lines(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    d_tests_report_capture_clear(&cap);

    d_test_report_builder_unit(&b,
                               "quick",
                               true);
    d_test_report_builder_unit(&b,
                               "broken",
                               false);
    d_test_report_builder_open_unit(&b,
                                    "rich",
                                    "several checks");
    d_test_report_builder_check(&b,
                                "n == 4",
                                "4",
                                "4",
                                true);
    d_test_report_builder_close_unit(&b);
    d_test_report_builder_check_test(&b,
                                     "tests_late",
                                     "a check after the close still counts",
                                     false);
    d_test_report_builder_close_unit(&b);
    d_test_report_builder_open_unit(&b,
                                    "empty",
                                    NULL);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "  [PASS] quick\n"
                          "  [FAIL] broken\n"
                          "  --- Testing rich ---\n"
                          "    [PASS] n == 4  (expected 4, got 4)\n"
                          "    [PASS] rich unit test passed\n"
                          "    [FAIL] tests_late  a check after the close "
                          "still counts\n"
                          "    [FAIL] rich unit test failed\n"
                          "  --- Testing empty ---\n"
                          "    [FAIL] empty unit test failed\n") == 0);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_internal_tests_report_runner_row
  Gives a counted row its fields: its name, status, count and failures, its
time when `_ns` is not negative, and whether a stop left it.
*/
static bool
d_internal_tests_report_runner_row(
    struct dj_test_report_check* _row,
    const char*                  _name,
    const char*                  _description,
    dj_test_status               _status,
    size_t                       _count,
    size_t                       _failed,
    double                       _ns,
    bool                         _not_run
)
{
    d_test_report_check_init(_row);

    // its texts and status first: setting them starts the check afresh
    if (!d_test_report_check_init_detail(_row,
                                         _description,
                                         _status,
                                         _name,
                                         NULL,
                                         NULL))
    {
        return false;
    }

    _row->counted      = true;
    _row->count        = _count;
    _row->count_failed = _failed;
    _row->timed        = (_ns >= 0.0);
    _row->elapsed_ns   = (_ns >= 0.0) ? _ns : 0.0;
    _row->not_run      = _not_run;

    return true;
}

/*
d_tests_test_report_runner_rows
  A counted row's line gives its tag, its name, its descriptor, its count
("1 check", "12 checks, 2 failed") and its time, then what it said, ten
spaces in; a row a stop left has neither count nor time, and its unit,
all of it left, closes as not run.
*/
bool
d_tests_test_report_runner_rows(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    struct dj_test_report_check   row;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    d_test_report_builder_open_unit(&b,
                                    "spec",
                                    NULL);
    d_tests_report_capture_clear(&cap);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_one",
                                                      "makes one check",
                                                      D_TEST_STATUS_PASSED,
                                                      1,
                                                      0,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_many",
                                                      NULL,
                                                      D_TEST_STATUS_FAILED,
                                                      12,
                                                      2,
                                                      1500.0,
                                                      false));
    D_TEST_REQUIRE(d_test_report_check_say(&row,
                                           "first said"));
    D_TEST_REQUIRE(d_test_report_check_say(&row,
                                           "second said"));
    d_test_report_builder_take_row(&b,
                                   &row);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_skipped",
                                                      "not here",
                                                      D_TEST_STATUS_SKIPPED,
                                                      0,
                                                      0,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_open",
                                                      NULL,
                                                      D_TEST_STATUS_PENDING,
                                                      3,
                                                      0,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_errs",
                                                      NULL,
                                                      D_TEST_STATUS_ERROR,
                                                      1,
                                                      1,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "    [PASS] tests_one  makes one check  (1 check)\n"
                          "    [FAIL] tests_many  (12 checks, 2 failed, "
                          "1.500 us)\n"
                          "          first said\n"
                          "          second said\n"
                          "    [SKIP] tests_skipped  not here  (0 checks)\n"
                          "    [....] tests_open  (3 checks)\n"
                          "    [FAIL] tests_errs  (1 check, 1 failed)\n"
                          "    [FAIL] spec unit test failed\n") == 0);

    // a unit the run stopped before, all of it
    d_test_report_builder_open_unit(&b,
                                    "late",
                                    NULL);
    d_tests_report_capture_clear(&cap);

    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "tests_never",
                                                      "left by the stop",
                                                      D_TEST_STATUS_PENDING,
                                                      4,
                                                      0,
                                                      900.0,
                                                      true));
    d_test_report_builder_take_row(&b,
                                   &row);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "    [NOT RUN] tests_never  left by the stop\n"
                          "    [NOT RUN] late unit test not run\n") == 0);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_colour
  Asked for colour, each tag is wrapped in its colour and reset after it:
green for a pass, yellow for a skip or a row not run, red for the rest; a
pending row and the rest of the text stay plain. Never asked, no escape is
written.
*/
bool
d_tests_test_report_runner_colour(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    struct dj_test_report_check   row;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    b.options.color = D_TEST_SUITE_COLOR_ALWAYS;

    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    D_TEST_REQUIRE(b.color);
    d_tests_report_capture_clear(&cap);

    d_test_report_builder_unit(&b,
                               "ok",
                               true);
    d_test_report_builder_unit(&b,
                               "bad",
                               false);
    d_test_report_builder_open_unit(&b,
                                    "u",
                                    NULL);
    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "skips",
                                                      NULL,
                                                      D_TEST_STATUS_SKIPPED,
                                                      0,
                                                      0,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);
    D_TEST_REQUIRE(d_internal_tests_report_runner_row(&row,
                                                      "waits",
                                                      NULL,
                                                      D_TEST_STATUS_PENDING,
                                                      0,
                                                      0,
                                                      -1.0,
                                                      false));
    d_test_report_builder_take_row(&b,
                                   &row);

    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "  " D_TEST_SUITE_SGR_PASS "[PASS]"
                          D_TEST_SUITE_SGR_RESET " ok\n"
                          "  " D_TEST_SUITE_SGR_FAIL "[FAIL]"
                          D_TEST_SUITE_SGR_RESET " bad\n"
                          "  --- Testing u ---\n"
                          "    " D_TEST_SUITE_SGR_SKIP "[SKIP]"
                          D_TEST_SUITE_SGR_RESET " skips  (0 checks)\n"
                          "    [....] waits  (0 checks)\n") == 0);

    // the colour is settled again at the next module, and at finish
    b.options.color = D_TEST_SUITE_COLOR_NEVER;
    (void)d_test_report_builder_module(&b,
                                       "n",
                                       NULL);
    D_TEST_REQUIRE(!b.color);
    d_tests_report_capture_clear(&cap);

    d_test_report_builder_unit(&b,
                               "plain",
                               true);
    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "  [PASS] plain\n") == 0);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_quiet
  With the console off, or the output named none, nothing is written, the
report still records every call, and finish still answers for it.
*/
bool
d_tests_test_report_runner_quiet(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    size_t                        pass = 0;

    // twice: the console off, then the output none
    for (pass = 0; pass < 2; ++pass)
    {
        D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                                   &b));

        // this pass's silence
        if (pass == 0)
        {
            d_test_report_builder_set_console(&b,
                                              false);
        }
        else
        {
            b.options.output = D_TEST_SUITE_OUTPUT_NONE;
        }

        (void)d_test_report_builder_module(&b,
                                           "m",
                                           "quiet");
        d_test_report_builder_unit(&b,
                                   "a",
                                   true);
        d_test_report_builder_open_unit(&b,
                                        "b",
                                        NULL);
        d_test_report_builder_check(&b,
                                    "x",
                                    "1",
                                    "2",
                                    false);
        d_test_report_builder_close_unit(&b);

        D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 1);
        D_TEST_REQUIRE(d_tests_report_capture_text(&cap)[0] == '\0');
        D_TEST_REQUIRE(b.report.modules[0].unit_count == 2);
        D_TEST_REQUIRE(d_test_report_failed_checks(&b.report) == 1);
        D_TEST_REQUIRE(!b.unopened);

        d_tests_report_capture_close(&cap,
                                     &b);
    }

    return true;
}

/*
d_tests_test_report_runner_where
  The ostream wins over the builder's file, the file over the options'
stream; an output by name wins over them all, and is opened, written and
closed; an output that will not open sends nothing anywhere and fails the
run.
*/
bool
d_tests_test_report_runner_where(void)
{
    static const char* const path = "c_test_report_runner_output.txt";
    static const char* const file_path =
        "c_test_report_runner_file.txt";
    static const char* const stream_path =
        "c_test_report_runner_stream.txt";
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    FILE*                         file   =
        d_internal_tests_report_runner_open(file_path,
                                            "w+b");
    FILE*                         stream =
        d_internal_tests_report_runner_open(stream_path,
                                            "w+b");
    FILE*                         back   = NULL;
    char                          text[256];

    D_TEST_REQUIRE( (file != NULL) &&
                    (stream != NULL) );

    // the ostream over the file, the file over the stream
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    b.options.stream = stream;
    d_test_report_builder_set_file(&b,
                                   file);
    d_test_report_builder_unit(&b,
                               "to the ostream",
                               true);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "  [PASS] to the ostream\n") != NULL);
    D_TEST_REQUIRE(d_internal_tests_report_runner_read(
                       file,
                       text,
                       sizeof(text))[0] == '\0');

    b.options.ostream = NULL;
    d_test_report_builder_unit(&b,
                               "to the file",
                               true);
    D_TEST_REQUIRE(strcmp(d_internal_tests_report_runner_read(file,
                                                              text,
                                                              sizeof(text)),
                          "  [PASS] to the file\n") == 0);

    d_test_report_builder_set_file(&b,
                                   NULL);
    d_test_report_builder_unit(&b,
                               "to the stream",
                               true);
    D_TEST_REQUIRE(strcmp(d_internal_tests_report_runner_read(stream,
                                                              text,
                                                              sizeof(text)),
                          "  [PASS] to the stream\n") == 0);
    d_tests_report_capture_close(&cap,
                                 &b);

    // an output by name, over the ostream: opened at the module, closed at
    // free
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    b.options.output = path;
    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    D_TEST_REQUIRE(b.opened != NULL);
    d_test_report_builder_unit(&b,
                               "to the output",
                               true);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_tests_report_capture_text(&cap)[0] == '\0');
    d_tests_report_capture_close(&cap,
                                 &b);
    D_TEST_REQUIRE(b.opened == NULL);

    back = d_internal_tests_report_runner_open(path,
                                               "rb");
    D_TEST_REQUIRE(back != NULL);
    D_TEST_REQUIRE(strstr(d_internal_tests_report_runner_read(back,
                                                              text,
                                                              sizeof(text)),
                          "TESTING MODULE: m\n") != NULL);
    (void)fclose(back);
    (void)remove(path);

    // an output that will not open
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    b.options.output = "no_such_directory_for_dtest/out.txt";
    d_test_report_builder_unit(&b,
                               "nowhere",
                               true);
    D_TEST_REQUIRE(b.unopened);
    D_TEST_REQUIRE(b.report.modules[0].unit_count == 1);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 1);
    D_TEST_REQUIRE(d_tests_report_capture_text(&cap)[0] == '\0');
    d_tests_report_capture_close(&cap,
                                 &b);

    (void)fclose(file);
    (void)fclose(stream);
    (void)remove(file_path);
    (void)remove(stream_path);

    return true;
}
