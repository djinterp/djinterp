/*******************************************************************************
* djinterp [test]                                      test_suite_tests_output.c
*
* test_suite.h's suite, section 6: where the report goes, and the columns a
* cell takes.
*   The report goes to the first of the options' output (a path, or none), its
* ostream, its stream and stdout. Each case runs a small inner suite to one of
* them and reads back what reached each: a fixed ostream of c/util/ostream
* holds its bytes in memory, a scratch file and a path are read back from the
* start.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_output.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE, fclose, ftell, remove, snprintf, stdout, stderr
#include <stdlib.h>  // free
#include <string.h>  // memset, strcmp, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // dj_ostream


// D_TESTS_TEST_SUITE_OUT_DIR
//   constant: where the path cases write their files: the leaf's output
// directory when the build gives one, else the working directory.
#ifdef D_TEST_OUTPUT_DIR
    #define D_TESTS_TEST_SUITE_OUT_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_OUT_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// D_TESTS_TEST_SUITE_OUT_ROOM
//   constant: the bytes a fixed ostream holds for an inner suite's report.
#define D_TESTS_TEST_SUITE_OUT_ROOM 8192

// dj_tests_test_suite_held
//   struct: a fixed ostream and the array it writes to.
struct dj_tests_test_suite_held
{
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
    char                    text[D_TESTS_TEST_SUITE_OUT_ROOM];
};

/**
 * @brief Opens a fixed ostream over a holder's array, NUL-terminated.
 *
 * @param[out] _held  the holder.
 * @return `true` if the stream opened.
 */
static bool
d_internal_tests_test_suite_held_open(
    struct dj_tests_test_suite_held* _held
)
{
    memset(_held,
           0,
           sizeof(*_held));

    return (d_ostream_init_fixed(&_held->os,
                                 &_held->fixed,
                                 _held->text,
                                 sizeof(_held->text),
                                 1) == 1);
}

/**
 * @brief Adds one passing test to an inner suite.
 *
 * @param[in,out] _suite  the suite.
 * @return `true` if the nodes were recorded.
 */
static bool
d_internal_tests_test_suite_one_test(
    struct dj_test_suite* _suite
)
{
    const bool opened = ( (d_test_suite_module(_suite,
                                               "outmod"))   &&
                          (d_test_suite_block(_suite,
                                              "outblock"))  &&
                          (d_test_suite_test(_suite,
                                             "outtest")) );

    D_TEST_CHECK(_suite,
                 1 + 1 == 2);

    return opened;
}

/**
 * @brief A scratch file's length.
 *
 * @param[in] _stream  the file, at its end.
 * @return its length, or -1.
 */
static long
d_internal_tests_test_suite_length(
    FILE* _stream
)
{
    return ftell(_stream);
}

/**
 * @brief A path in the leaf's output directory.
 *
 * @param[out] _path  receives the path.
 * @param[in]  _size  the size of _path.
 * @param[in]  _name  the file's name.
 * @return `true` if it fit.
 */
static bool
d_internal_tests_test_suite_out_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    const int written = snprintf(_path,
                                 _size,
                                 "%s/%s",
                                 D_TESTS_TEST_SUITE_OUT_DIR,
                                 _name);

    return ( (written > 0) &&
             ((size_t)written < _size) );
}

/*
d_tests_test_suite_output_ostream
  The ostream takes the report.
  Tests the following:
  - the report, its summary and its table reach the ostream
  - the stream set beside it gets nothing: the ostream wins
  - the exit code and the counts are the run's
*/
bool
d_tests_test_suite_output_ostream(void)
{
    struct dj_tests_test_suite_held held = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_held_open(&held));

    FILE* const           stream = d_tests_test_suite_scratch();
    struct dj_test_suite* suite  = d_test_suite_new();

    D_TEST_REQUIRE( (stream != NULL) &&
                    (suite != NULL) );

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};

    d_test_suite_options_init(&options);
    options.stream  = stream;
    options.ostream = &held.os;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_internal_tests_test_suite_one_test(suite));

    const int code = d_test_suite_run(suite,
                                      &summary);

    d_test_suite_free(suite);
    (void)d_ostream_close(&held.os);

    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT( (summary.tests == 1) &&
                   (summary.checks == 1) );
    D_TEST_EXPECT(strstr(held.text,
                         "[PASS] outtest") != NULL);
    D_TEST_EXPECT(strstr(held.text,
                         "|-- results table (outmod) --|") != NULL);
    D_TEST_EXPECT(strstr(held.text,
                         "result:  PASSED") != NULL);
    D_TEST_EXPECT(d_ostream_fixed_truncated(&held.fixed) == 0);
    D_TEST_EXPECT(d_internal_tests_test_suite_length(stream) == 0);

    fclose(stream);

    return true;
}

/*
d_tests_test_suite_output_none
  An output of none takes no report.
  Tests the following:
  - nothing reaches the stream or the ostream set beside it
  - the exit code still says what the tests did, and so do the counts
*/
bool
d_tests_test_suite_output_none(void)
{
    struct dj_tests_test_suite_held held = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_held_open(&held));

    FILE* const           stream = d_tests_test_suite_scratch();
    struct dj_test_suite* suite  = d_test_suite_new();

    D_TEST_REQUIRE( (stream != NULL) &&
                    (suite != NULL) );

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};

    d_test_suite_options_init(&options);
    options.stream  = stream;
    options.ostream = &held.os;
    options.output  = D_TEST_SUITE_OUTPUT_NONE;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_internal_tests_test_suite_one_test(suite));
    D_TEST_CHECK(suite,
                 1 + 1 == 3);

    const int code = d_test_suite_run(suite,
                                      &summary);

    d_test_suite_free(suite);
    (void)d_ostream_close(&held.os);

    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT( (summary.tests == 1) &&
                   (summary.checks_failed == 1) );
    D_TEST_EXPECT(held.text[0] == '\0');
    D_TEST_EXPECT(d_internal_tests_test_suite_length(stream) == 0);

    fclose(stream);

    return true;
}

/*
d_tests_test_suite_output_path
  An output by path is a file the run writes.
  Tests the following:
  - the file holds the report; the stream set beside it gets nothing
  - a run again writes the file afresh
  - a path that cannot be opened is an error, and the counts are still given
*/
bool
d_tests_test_suite_output_path(void)
{
    char path[512] = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_out_path(
                       path,
                       sizeof(path),
                       "dtest_output_path.txt"));

    FILE* const           stream = d_tests_test_suite_scratch();
    struct dj_test_suite* suite  = d_test_suite_new();

    D_TEST_REQUIRE( (stream != NULL) &&
                    (suite != NULL) );

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};

    d_test_suite_options_init(&options);
    options.stream = stream;
    options.output = path;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_internal_tests_test_suite_one_test(suite));

    D_TEST_EXPECT(d_test_suite_run(suite,
                                   NULL) == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_test_suite_run(suite,
                                   &summary) == D_TEST_SUITE_EXIT_PASSED);

    char* const       text       = d_tests_test_suite_read_file(path);
    const char* const summary_at = (text) ? strstr(text,
                                                   "-- summary --")
                                          : NULL;

    D_TEST_EXPECT( (text != NULL) &&
                   (strstr(text,
                           "[PASS] outtest") != NULL) );

    // written afresh: the second run's report alone, one summary
    D_TEST_EXPECT( (summary_at != NULL) &&
                   (strstr(summary_at + 1,
                           "-- summary --") == NULL) );
    D_TEST_EXPECT(d_internal_tests_test_suite_length(stream) == 0);
    free(text);
    (void)remove(path);

    // a directory that does not exist
    char missing[600] = {0};

    snprintf(missing,
             sizeof(missing),
             "%s/no_such_directory/report.txt",
             D_TESTS_TEST_SUITE_OUT_DIR);
    options.output = missing;
    d_test_suite_set_options(suite,
                             &options);
    memset(&summary,
           0,
           sizeof(summary));

    D_TEST_EXPECT(d_test_suite_run(suite,
                                   &summary) == D_TEST_SUITE_EXIT_ERROR);
    D_TEST_EXPECT(summary.tests == 1);

    d_test_suite_free(suite);
    fclose(stream);

    return true;
}

/*
d_tests_test_suite_output_parse
  --output on the command line.
  Tests the following:
  - stdout and stderr become the stream, and clear an ostream and an output
  - none and a path become the output, pointing into argv
  - an empty --output= is refused, with the usage
*/
bool
d_tests_test_suite_output_parse(void)
{
    struct dj_tests_test_suite_held held = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_held_open(&held));

    char  prog[]       = "runner";
    char  to_stdout[]  = "--output=stdout";
    char  to_stderr[]  = "--output=stderr";
    char  to_none[]    = "--output=none";
    char  to_path[]    = "--output=out/report.txt";
    char  to_nothing[] = "--output=";
    char* argv[3]      = {NULL};

    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);
    options.ostream = &held.os;
    options.output  = "set by the program";
    argv[0]         = prog;
    argv[1]         = to_stderr;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             argv) == 0);
    D_TEST_EXPECT(options.stream == stderr);
    D_TEST_EXPECT( (options.ostream == NULL) &&
                   (options.output == NULL) );

    argv[1] = to_stdout;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             argv) == 0);
    D_TEST_EXPECT(options.stream == stdout);

    argv[1] = to_none;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             argv) == 0);
    D_TEST_EXPECT( (options.output != NULL) &&
                   (strcmp(options.output,
                           D_TEST_SUITE_OUTPUT_NONE) == 0) );

    argv[1] = to_path;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             argv) == 0);
    D_TEST_EXPECT(options.output == to_path + 9);

    // refused, with the usage, which goes to the options' ostream
    options.output  = NULL;
    options.ostream = &held.os;
    argv[1]         = to_nothing;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             argv) == -1);
    (void)d_ostream_flush(&held.os);
    D_TEST_EXPECT(strstr(held.text,
                         "unknown argument '--output='") != NULL);
    D_TEST_EXPECT(strstr(held.text,
                         "--output=WHERE") != NULL);
    (void)d_ostream_close(&held.os);

    return true;
}

/*
d_tests_test_suite_output_runner
  d_test_run_modules with --output.
  Tests the following:
  - a path takes the heading and the report both
  - none runs the tests and writes nothing, and the exit code is theirs
  - a path that cannot be opened ends the run with an error
*/
bool
d_tests_test_suite_output_runner(void)
{
    static const struct dj_test_case_spec rows[] =
    {
        { "d_tests_test_suite_str_equal",
          "the NULL-safe string equality",
          d_tests_test_suite_str_equal }
    };
    static const struct dj_test_block_spec block =
        { "inner_block", "the inner block", rows, 1 };
    static const struct dj_test_module_spec module =
        { "inner", "the inner module", &block, 1 };
    static const struct dj_test_module_spec* const modules[] = { &module };

    char path[512]    = {0};
    char option[600]  = {0};
    char missing[700] = {0};
    char prog[]       = "runner";
    char to_none[]    = "--output=none";
    char* argv[3]     = {NULL};

    D_TEST_REQUIRE(d_internal_tests_test_suite_out_path(
                       path,
                       sizeof(path),
                       "dtest_output_runner.txt"));
    snprintf(option,
             sizeof(option),
             "--output=%s",
             path);
    argv[0] = prog;
    argv[1] = option;

    D_TEST_EXPECT(d_test_run_modules(2,
                                     argv,
                                     "the heading",
                                     modules,
                                     1) == D_TEST_SUITE_EXIT_PASSED);

    char* const text = d_tests_test_suite_read_file(path);

    D_TEST_EXPECT( (text != NULL) &&
                   (strncmp(text,
                            "== the heading ==\n",
                            18) == 0) );
    D_TEST_EXPECT( (text != NULL) &&
                   (strstr(text,
                           "result:  PASSED") != NULL) );
    free(text);
    (void)remove(path);

    argv[1] = to_none;
    D_TEST_EXPECT(d_test_run_modules(2,
                                     argv,
                                     "the heading",
                                     modules,
                                     1) == D_TEST_SUITE_EXIT_PASSED);

    snprintf(missing,
             sizeof(missing),
             "--output=%s/no_such_directory/report.txt",
             D_TESTS_TEST_SUITE_OUT_DIR);
    argv[1] = missing;
    D_TEST_EXPECT(d_test_run_modules(2,
                                     argv,
                                     "the heading",
                                     modules,
                                     1) == D_TEST_SUITE_EXIT_ERROR);

    return true;
}

/*
d_tests_test_suite_display_width
  The columns a text takes.
  Tests the following:
  - ASCII takes a column a byte; a carriage return none; NULL and empty none
  - a CJK character and a wide emoji take two
  - a combining mark, a variation selector and a zero-width joiner take none
  - a stray continuation byte, a cut sequence and an overlong one take one
    column each byte, and the scan goes on
*/
bool
d_tests_test_suite_display_width(void)
{
    // "\xE6\xB5\x8B\xE8\xAF\x95" is two CJK characters
    static const char cjk[]      = "\xE6\xB5\x8B\xE8\xAF\x95";
    // "e" and a combining acute accent
    static const char combined[] = "e\xCC\x81";
    // a red heart, a variation selector, a zero-width joiner, a fire emoji
    static const char emoji[]    = "\xE2\x9D\xA4\xEF\xB8\x8F\xE2\x80\x8D"
                                   "\xF0\x9F\x94\xA5";
    // a stray continuation byte, then "a", then a cut three-byte sequence
    static const char broken[]   = "\x80" "a" "\xE6\xB5";
    // an overlong "/" (0x2F in two bytes)
    static const char overlong[] = "\xC0\xAF";

    D_TEST_EXPECT(d_internal_test_suite_display_width(NULL,
                                                      4) == 0);
    D_TEST_EXPECT(d_internal_test_suite_display_width("",
                                                      0) == 0);
    D_TEST_EXPECT(d_internal_test_suite_display_width("abc",
                                                      3) == 3);
    D_TEST_EXPECT(d_internal_test_suite_display_width("a\r\nb",
                                                      4) == 3);
    D_TEST_EXPECT(d_internal_test_suite_display_width(cjk,
                                                      strlen(cjk)) == 4);
    D_TEST_EXPECT(d_internal_test_suite_display_width(combined,
                                                      strlen(combined)) == 1);
    D_TEST_EXPECT(d_internal_test_suite_display_width(emoji,
                                                      strlen(emoji)) == 3);
    D_TEST_EXPECT(d_internal_test_suite_display_width(broken,
                                                      strlen(broken)) == 4);
    D_TEST_EXPECT(d_internal_test_suite_display_width(overlong,
                                                      strlen(overlong)) == 2);

    return true;
}

/*
d_tests_test_suite_table_columns
  The results table pads by display columns.
  Tests the following:
  - a test named in a wide script, and one with a combining mark, end their
    rows in the same column as an ASCII one, so every row's bars line up
*/
bool
d_tests_test_suite_table_columns(void)
{
    FILE*                 stream = NULL;
    struct dj_test_suite* suite  =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(suite != NULL);

    (void)d_test_suite_module(suite,
                              "widths");
    (void)d_test_suite_test(suite,
                            "\xE6\xB5\x8B\xE8\xAF\x95");
    D_TEST_CHECK(suite,
                 true);
    (void)d_test_suite_test(suite,
                            "caf" "e\xCC\x81");
    D_TEST_CHECK(suite,
                 true);
    (void)d_test_suite_test(suite,
                            "plain");
    D_TEST_CHECK(suite,
                 true);

    char* const report = d_tests_test_suite_report(suite,
                                                   stream,
                                                   NULL,
                                                   NULL);

    D_TEST_REQUIRE(report != NULL);

    // every row of the table, the rule's included, takes as many columns
    const char* line    = strstr(report,
                                 "| RESULT");
    size_t      columns = 0;
    size_t      rows    = 0;
    bool        aligned = (line != NULL);

    while ( (line) &&
            (line[0] == '|') )
    {
        const char* const end    = strchr(line,
                                          '\n');
        const size_t      length = (end) ? (size_t)(end - line)
                                         : strlen(line);
        const size_t      width  = d_internal_test_suite_display_width(line,
                                                                       length);

        // the first row sets the width the others must have
        if (rows == 0)
        {
            columns = width;
        }
        else if (width != columns)
        {
            aligned = false;
        }

        rows++;
        line = (end) ? (end + 1) : NULL;
    }

    D_TEST_EXPECT(rows == 5);
    D_TEST_EXPECT(aligned);

    // as text: nothing that should be one test's row lost its bar
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "| \xE6\xB5\x8B\xE8\xAF\x95  "));

    if (!aligned)
    {
        D_TEST_NOTE("%s",
                    report);
    }

    free(report);

    return true;
}
