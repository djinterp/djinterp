/*******************************************************************************
* djinterp [test]                                     test_suite_tests_compare.c
*
* test_suite.h's suite, section 15, and test_compare.h: checks that keep both
* values. Each typed comparison's results; a value as text; the report's
* lines beneath a check; a value cut around the first difference; a
* formatter of one's own; a check sink that takes the values; the untyped
* names' choice; and the JSON, TAP and JUnit outputs.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_compare.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <math.h>    // NAN
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen, strstr


// D_TESTS_TEST_SUITE_COMPARE_DIR
//   constant: where the inner runs write their streams.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_TEST_SUITE_COMPARE_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_COMPARE_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// a sink that keeps the last check it took
//------------------------------------------------------------------------------

// dj_internal_tests_cmp_taken
//   struct: what the sink took last.
struct dj_internal_tests_cmp_taken
{
    int  checks;      // checks taken, with or without values
    int  valued;      // of them, with values
    bool result;      // the last one's result
    int  op;          // its values' operator
    int  kind;        // their kind
    char text[128];   // its text
    char left[128];   // its left value
    char right[128];  // its right value
};

// copies a text into a field of the sink's record, cut to fit
static void
d_internal_tests_cmp_copy(
    char*       _field,
    size_t      _size,
    const char* _text
)
{
    (void)snprintf(_field,
                   _size,
                   "%s",
                   (_text) ? _text : "(null)");

    return;
}

// the sink's check without values
static void
d_internal_tests_cmp_check(
    void*       _context,
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    struct dj_internal_tests_cmp_taken* const taken =
        (struct dj_internal_tests_cmp_taken*)_context;

    (void)_message;
    (void)_file;
    (void)_line;
    taken->checks++;
    taken->result = _result;
    d_internal_tests_cmp_copy(taken->text,
                              sizeof(taken->text),
                              _text);

    return;
}

// the sink's check with values
static void
d_internal_tests_cmp_check_values(
    void*                              _context,
    bool                               _result,
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    struct dj_internal_tests_cmp_taken* const taken =
        (struct dj_internal_tests_cmp_taken*)_context;

    (void)_file;
    (void)_line;
    taken->checks++;
    taken->valued++;
    taken->result = _result;
    taken->op     = _values->op;
    taken->kind   = _values->kind;
    d_internal_tests_cmp_copy(taken->text,
                              sizeof(taken->text),
                              _text);
    d_internal_tests_cmp_copy(taken->left,
                              sizeof(taken->left),
                              _values->left);
    d_internal_tests_cmp_copy(taken->right,
                              sizeof(taken->right),
                              _values->right);

    return;
}

// a formatter that shows every integer in words, and defers the rest
static int
d_internal_tests_cmp_words(
    void*                       _context,
    const struct dj_test_operand* _value,
    char*                       _buffer,
    size_t                      _size
)
{
    int* const calls = (int*)_context;

    (*calls)++;

    if (_value->kind != D_TEST_VALUE_INT)
    {
        return -1;
    }

    return snprintf(_buffer,
                    _size,
                    "the integer %ld, which this formatter spells out at "
                    "length, and at more length still, so that the text "
                    "needs a second call to fit whole",
                    (long)_value->as.i);
}

// runs one check through a sink, and gives back what the sink took
#define D_INTERNAL_TESTS_CMP_SINK(_taken, _check)                              \
    do                                                                         \
    {                                                                          \
        const struct dj_test_check_sink d_internal_sink =                      \
        {                                                                      \
            &d_internal_tests_cmp_check,                                       \
            NULL,                                                              \
            NULL,                                                              \
            &(_taken),                                                         \
            &d_internal_tests_cmp_check_values                                 \
        };                                                                     \
        const struct dj_test_check_sink* const d_internal_was =                \
            d_test_suite_set_check_sink(&d_internal_sink);                     \
                                                                               \
        memset(&(_taken), 0, sizeof(_taken));                                  \
        (void)(_check);                                                        \
        (void)d_test_suite_set_check_sink(d_internal_was);                     \
    } while (0)

/*
d_tests_test_suite_compare_typed
  Each typed comparison's result.
  Tests the following:
  - every operator, for integers signed and unsigned, sizes, pointers,
    strings, bools, doubles and bytes, gives the result C's operator does
  - a string NULL sorts before any string and equals another NULL; bytes
    NULL sort before any, and no bytes are equal
  - a NaN is unordered: only != holds
  - each check counts in the suite, its failures as failures
*/
bool
d_tests_test_suite_compare_typed(void)
{
    struct dj_test_summary      summary = {0};
    FILE*                       stream  = NULL;
    const double                nan     = (double)NAN;
    const unsigned char         a[3]    = { 1, 2, 3 };
    const unsigned char         b[3]    = { 1, 2, 4 };
    struct dj_test_suite* const s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "typed"));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_INT(s, -3, -3));
    D_TEST_EXPECT(D_TEST_CHECK_LT_INT(s, -3, 2));
    D_TEST_EXPECT(!D_TEST_CHECK_GT_INT(s, -3, 2));
    D_TEST_EXPECT(D_TEST_CHECK_GE_UINT(s, 5u, 5u));
    D_TEST_EXPECT(D_TEST_CHECK_NE_SIZE(s, (size_t)1, (size_t)2));
    D_TEST_EXPECT(D_TEST_CHECK_LE_SIZE(s, (size_t)1, (size_t)2));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_PTR(s, (const void*)a, (const void*)a));
    D_TEST_EXPECT(D_TEST_CHECK_LT_PTR(s, (const void*)&a[0], &a[1]));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_STR(s, "abc", "abc"));
    D_TEST_EXPECT(D_TEST_CHECK_LT_STR(s, "abc", "abd"));
    D_TEST_EXPECT(D_TEST_CHECK_LT_STR(s, NULL, ""));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_STR(s, NULL, NULL));
    D_TEST_EXPECT(!D_TEST_CHECK_EQ_STR(s, NULL, "x"));
    D_TEST_EXPECT(D_TEST_CHECK_GT_BOOL(s, true, false));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_DBL(s, 0.5, 0.5));
    D_TEST_EXPECT(!D_TEST_CHECK_EQ_DBL(s, nan, nan));
    D_TEST_EXPECT(D_TEST_CHECK_NE_DBL(s, nan, nan));
    D_TEST_EXPECT(!D_TEST_CHECK_LE_DBL(s, nan, 1.0));
    D_TEST_EXPECT(D_TEST_CHECK_LT_MEM(s, a, b, 3));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_MEM(s, a, b, 2));
    D_TEST_EXPECT(D_TEST_CHECK_EQ_MEM(s, NULL, b, 0));
    D_TEST_EXPECT(D_TEST_CHECK_LT_MEM(s, NULL, b, 3));
    free(d_tests_test_suite_report(s,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_EXPECT(summary.checks == 22u);
    D_TEST_EXPECT(summary.checks_failed == 4u);

    return true;
}

/*
d_tests_test_suite_compare_text
  d_test_value_text.
  Tests the following:
  - an integer in decimal, the most negative too; an unsigned one above 255
    in hexadecimal as well
  - NULL by name; a string quoted, with C's escapes; a bool as a word
  - a double by the fewest digits that read back as it
  - bytes in hexadecimal, spaced; a C++ text as it is
  - snprintf's contract: the whole length answered, the text cut to fit
  - a NULL value, or a kind not listed, is refused
*/
bool
d_tests_test_suite_compare_text(void)
{
    char                 text[64] = {0};
    const unsigned char  bytes[3] = { 0x00, 0x1F, 0xFF };
    struct dj_test_operand value    = {0};

    value.kind = D_TEST_VALUE_INT;
    value.as.i = -42;
    D_TEST_EXPECT(d_test_value_text(&value, text, sizeof(text)) == 3);
    D_TEST_EXPECT(strcmp(text, "-42") == 0);
    value.kind = D_TEST_VALUE_UINT;
    value.as.u = 300u;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "300 (0x12c)") == 0);
    value.as.u = 255u;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "255") == 0);
    value.kind = D_TEST_VALUE_STR;
    value.as.s = "a\"b\\c\n\x01";
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "\"a\\\"b\\\\c\\n\\x01\"") == 0);
    value.as.s = NULL;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "NULL") == 0);
    value.kind = D_TEST_VALUE_BOOL;
    value.as.b = false;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "false") == 0);
    value.kind = D_TEST_VALUE_DBL;
    value.as.d = 0.1 + 0.2;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "0.30000000000000004") == 0);
    value.as.d = 0.5;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "0.5") == 0);
    value.kind = D_TEST_VALUE_MEM;
    value.as.p = bytes;
    value.size = 3u;
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "00 1f ff") == 0);
    value.kind = D_TEST_VALUE_TEXT;
    value.as.s = "{1, 2}";
    (void)d_test_value_text(&value, text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "{1, 2}") == 0);
    D_TEST_EXPECT(d_test_value_text(&value, text, 3u) == 6);
    D_TEST_EXPECT(strcmp(text, "{1") == 0);
    D_TEST_EXPECT(d_test_value_text(&value, NULL, 0u) == 6);
    value.kind = 99;
    D_TEST_EXPECT(d_test_value_text(&value, text, sizeof(text)) == -1);
    D_TEST_EXPECT(d_test_value_text(NULL, text, sizeof(text)) == -1);
    D_TEST_EXPECT(strcmp(d_test_op_text(D_TEST_OP_GE), ">=") == 0);
    D_TEST_EXPECT(strcmp(d_test_op_text(D_TEST_OP_NONE), "") == 0);

    return true;
}

/*
d_tests_test_suite_compare_report
  The report's lines beneath a check.
  Tests the following:
  - a failed check shows each side's value beneath it, labelled as written
  - a side that reads as it is written, a literal, is left out
  - two strings are both shown, and a caret marks their first difference
  - a passing check shows its values at --checks, and none otherwise
*/
bool
d_tests_test_suite_compare_report(void)
{
    FILE*                 stream = NULL;
    char*                 report = NULL;
    const int             count  = 4;
    const char* const     got    = "alpha";
    struct dj_test_suite* s      =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_CHECKS,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "shown"));
    (void)D_TEST_CHECK_EQ_INT(s, count, 3);
    (void)D_TEST_CHECK_EQ_STR(s, got, "alphb");
    (void)D_TEST_CHECK_LT_INT(s, count, 9);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "test_suite_tests_compare.c:"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "count == 3\n"
                                              "               count: 4\n"
                                              "          "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "got == \"alphb\"\n"
                                              "               got:     "
                                              "\"alpha\"\n"
                                              "               \"alphb\": "
                                              "\"alphb\"\n"
                                              "                             "
                                              "^\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "count < 9\n"
                                              "               count: 4\n"));
    free(report);

    // a passing check, below --checks, keeps nothing
    s = d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);
    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "quiet"));
    (void)D_TEST_CHECK_LT_INT(s, count, 9);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "count: 4"));
    free(report);

    return true;
}

/*
d_tests_test_suite_compare_cut
  value_width.
  Tests the following:
  - a value longer than the width is cut around the first difference, the
    same on both sides, with a mark at each end it lost, within the width
  - 0 shows a value whole; the knob's default is 72
  - --value-width takes 0 to 65535, a width under 12 being 12, and refuses
    more, a word, or nothing
  - d_test_suite_set_value_width_default cuts a check made with no suite
*/
bool
d_tests_test_suite_compare_cut(void)
{
    struct dj_test_suite_options     options = {0};
    struct dj_internal_tests_cmp_taken taken = {0};
    FILE*                            stream  = NULL;
    char*                            report  = NULL;
    char*                            argv[2] = { "tests", NULL };
    const char* const                a       = "0123456789abcdefghijXklmnop";
    const char* const                b       = "0123456789abcdefghijYklmnop";
    struct dj_test_suite* const      s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.value_width == 72u);
    options.value_width = 12u;
    options.stream      = stream;
    options.show        = D_TEST_SUITE_SHOW_FAILURES;
    d_test_suite_set_options(s,
                             &options);
    D_TEST_REQUIRE(d_test_suite_test(s, "cut"));
    (void)D_TEST_CHECK_EQ_STR(s, a, b);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "a: ...ghijXk...\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "b: ...ghijYk...\n"));
    free(report);

    // the flag; each refused, the usage to a scratch stream
    d_test_suite_options_init(&options);
    options.stream = d_tests_test_suite_scratch();
    argv[1] = "--value-width=5";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.value_width == 12u);
    argv[1] = "--value-width=0";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.value_width == 0u);
    argv[1] = "--value-width=65536";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--value-width=wide";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--value-width=";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    if (options.stream)
    {
        (void)fclose(options.stream);
    }

    // the default, for a check made with no suite
    {
        const size_t was = d_test_suite_set_value_width_default(3u);

        D_INTERNAL_TESTS_CMP_SINK(taken,
                                  D_TEST_EXPECT_EQ_STR(a, b));
        D_TEST_EXPECT(strcmp(taken.left, "...ghijXk...") == 0);
        D_TEST_EXPECT(d_test_suite_set_value_width_default(0u) == 12u);
        D_INTERNAL_TESTS_CMP_SINK(taken,
                                  D_TEST_EXPECT_EQ_STR(a, b));
        D_TEST_EXPECT(strlen(taken.left) == strlen(a) + 2u);
        (void)d_test_suite_set_value_width_default(was);
    }

    return true;
}

/*
d_tests_test_suite_compare_format
  A formatter of one's own.
  Tests the following:
  - the options' value_format shows a value, given value_context, in place
    of d_test_value_text; a text longer than its first buffer is asked for
    again, whole
  - a negative answer leaves the value to d_test_value_text
*/
bool
d_tests_test_suite_compare_format(void)
{
    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    char*                        report  = NULL;
    int                          calls   = 0;
    struct dj_test_suite* const  s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    d_test_suite_options_init(&options);
    options.stream        = stream;
    options.show          = D_TEST_SUITE_SHOW_FAILURES;
    options.value_width   = 0u;
    options.value_format  = &d_internal_tests_cmp_words;
    options.value_context = &calls;
    d_test_suite_set_options(s,
                             &options);
    D_TEST_REQUIRE(d_test_suite_test(s, "format"));
    (void)D_TEST_CHECK_EQ_INT(s, 7, 8);
    (void)D_TEST_CHECK_EQ_BOOL(s, true, false);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "7: the integer 7, which this "
                                              "formatter spells out at "
                                              "length, and at more length "
                                              "still, so that the text needs "
                                              "a second call to fit whole\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "true == false\n"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "true: true"));
    D_TEST_EXPECT(calls == 6);
    free(report);

    return true;
}

/*
d_tests_test_suite_compare_sink
  A check sink, and a check with no suite.
  Tests the following:
  - a sink's check_values takes a check's result, text, operator, kind and
    both values; a passing check is taken with no values
  - a sink without check_values takes the check by check, without them
  - d_test_suite_wants_values: a failing check always; a passing one only
    in a suite listing every check
  - d_test_suite_check_values with NULL values is a plain check
*/
bool
d_tests_test_suite_compare_sink(void)
{
    struct dj_internal_tests_cmp_taken taken = {0};
    const int                          n     = 4;

    D_INTERNAL_TESTS_CMP_SINK(taken,
                              D_TEST_EXPECT_GT_INT(n, 9));
    D_TEST_EXPECT( (taken.checks == 1) && (taken.valued == 1) );
    D_TEST_EXPECT(!taken.result);
    D_TEST_EXPECT(taken.op == D_TEST_OP_GT);
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_INT);
    D_TEST_EXPECT(strcmp(taken.text, "n > 9") == 0);
    D_TEST_EXPECT(strcmp(taken.left, "4") == 0);
    D_TEST_EXPECT(strcmp(taken.right, "9") == 0);
    D_INTERNAL_TESTS_CMP_SINK(taken,
                              D_TEST_EXPECT_LT_INT(n, 9));
    D_TEST_EXPECT( (taken.checks == 1) && (taken.valued == 0) );
    D_TEST_EXPECT(taken.result);
    D_INTERNAL_TESTS_CMP_SINK(taken,
                              d_test_suite_check_values(NULL,
                                                        false,
                                                        "plain",
                                                        NULL,
                                                        NULL,
                                                        0));
    D_TEST_EXPECT( (taken.checks == 1) && (taken.valued == 0) );
    D_TEST_EXPECT(strcmp(taken.text, "plain") == 0);

    // a sink of three functions
    {
        const struct dj_test_check_sink old =
        {
            &d_internal_tests_cmp_check,
            NULL,
            NULL,
            &taken,
            NULL
        };
        const struct dj_test_check_sink* const was =
            d_test_suite_set_check_sink(&old);

        memset(&taken, 0, sizeof(taken));
        (void)D_TEST_EXPECT_EQ_STR("a", "b");
        (void)d_test_suite_set_check_sink(was);
        D_TEST_EXPECT( (taken.checks == 1) && (taken.valued == 0) );
        D_TEST_EXPECT(strcmp(taken.text, "\"a\" == \"b\"") == 0);
    }

    D_TEST_EXPECT(d_test_suite_wants_values(NULL, false));

    return true;
}

/*
d_tests_test_suite_compare_untyped
  The untyped names, by _Generic.
  Tests the following:
  - two signed integers compare as signed, a size and an int as unsigned, a
    double and an int as doubles
  - a string with a string, or with NULL, as strings; other pointers by
    address; a bool on the left as bools
  - each side is evaluated once
*/
bool
d_tests_test_suite_compare_untyped(void)
{
    struct dj_internal_tests_cmp_taken taken = {0};
    const char* const                  name  = "x";
    const size_t                       size  = 3u;
    const bool                         flag  = true;
    int                                calls = 0;

    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(-1, 2));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_INT);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(size, 2));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_UINT);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(1, 2.5));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_DBL);
    D_TEST_EXPECT(strcmp(taken.left, "1") == 0);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(name, "y"));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_STR);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(name, NULL));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_STR);
    D_TEST_EXPECT(strcmp(taken.right, "NULL") == 0);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(&size, NULL));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_PTR);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_EQ(flag, false));
    D_TEST_EXPECT(taken.kind == D_TEST_VALUE_BOOL);
    D_TEST_EXPECT(strcmp(taken.left, "true") == 0);
    D_INTERNAL_TESTS_CMP_SINK(taken, D_TEST_EXPECT_NE(++calls, 1));
    D_TEST_EXPECT(calls == 1);

    return true;
}

/*
d_tests_test_suite_compare_outputs
  The JSON stream, the TAP stream and the JUnit report.
  Tests the following:
  - a check_failed event's JSON object carries its values, the operator,
    each side as written and each value
  - its TAP YAML carries found, wanted and compare
  - its JUnit failure carries each value's line beneath the check
*/
bool
d_tests_test_suite_compare_outputs(void)
{
#if D_INTERNAL_TEST_SUITE_LISTENERS
    char                  paths[3][512] = {{0}};
    const char* const     names[3]      = { "dtest_cmp.json",
                                            "dtest_cmp.tap",
                                            "dtest_cmp.xml" };
    FILE*                 stream        = NULL;
    char*                 text          = NULL;
    const int             count         = 4;
    struct dj_test_suite* s             =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);

    for (size_t i = 0; i < 3u; i++)
    {
        (void)snprintf(paths[i],
                       sizeof(paths[i]),
                       "%s/%s",
                       D_TESTS_TEST_SUITE_COMPARE_DIR,
                       names[i]);
    }

    D_TEST_EXPECT(d_test_suite_report_json(s, paths[0]));
    D_TEST_EXPECT(d_test_suite_report_tap(s, paths[1]));
    D_TEST_EXPECT(d_test_suite_report_junit(s, paths[2]));
    D_TEST_REQUIRE(d_test_suite_module(s, "cmp"));
    D_TEST_REQUIRE(d_test_suite_test(s, "outs"));
    (void)D_TEST_CHECK_EQ_INT(s, count, 3);
    free(d_tests_test_suite_report(s,
                                   stream,
                                   NULL,
                                   NULL));
    text = d_tests_test_suite_read_file(paths[0]);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "\"values\":{\"op\":\"==\","
                                              "\"left_text\":\"count\","
                                              "\"left\":\"4\","
                                              "\"right_text\":\"3\","
                                              "\"right\":\"3\"}}"));
    free(text);
    text = d_tests_test_suite_read_file(paths[1]);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "      found: \"4\"\n"
                                              "      wanted: \"3\"\n"
                                              "      compare: \"==\"\n"));
    free(text);
    text = d_tests_test_suite_read_file(paths[2]);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "count == 3\n  count: 4"));
    free(text);

    for (size_t i = 0; i < 3u; i++)
    {
        (void)remove(paths[i]);
    }
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS

    return true;
}
