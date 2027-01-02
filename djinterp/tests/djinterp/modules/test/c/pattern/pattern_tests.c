/*******************************************************************************
* djinterp [test]                                                pattern_tests.c
*
* Patterns (test_pattern.h): each directive meeting a text and failing it,
* with the lines its result names and its words; the regexes and variables;
* the patterns that cannot be read as patterns; the options and their
* knobs; and the check as a run records it, by a sink: its text, and the
* text's line beside the pattern beneath a failure, the texts given as
* strings, files and a capture. Registered tests, run by
* djinterp_c_test_main's main.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/pattern/pattern_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE pattern
// std
#include <stdio.h>   // printf, fflush, snprintf
#include <string.h>  // strlen, strstr, strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_io.h"  // write_all
#include "../../../../../../inc/djinterp/modules/test/c/test_pattern.h"  // tested
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST


// dj_tests_pattern_out
//   variable: a router's report, the text most tests match.
static const char* const dj_tests_pattern_out =
    "starting\n"
    "ports: 3\n"
    "eth0 up\n"
    "eth1 down\n"
    "eth2 up\n"
    "done\n";

// a text against its patterns, the knobs' options, its result kept
static bool
d_internal_tests_pattern_run(
    const char*                    _text,
    const char*                    _patterns,
    struct dj_test_pattern_result* _result
)
{
    return d_test_pattern_match(_text,
                                strlen(_text),
                                _patterns,
                                strlen(_patterns),
                                NULL,
                                _result);
}

// dj_tests_pattern_seen
//   struct: what the sink was given of a check: its result, its text, and
// its values, when it kept them.
struct dj_tests_pattern_seen
{
    int  calls;
    bool result;
    bool values;
    char text[512];
    char left_text[128];
    char left[256];
    char right_text[160];
    char right[256];
};

// a check, as the sink takes one without values
static void
d_internal_tests_pattern_check(
    void*       _context,
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    struct dj_tests_pattern_seen* const seen =
        (struct dj_tests_pattern_seen*)_context;

    (void)_message;
    (void)_file;
    (void)_line;
    seen->calls++;
    seen->result = _result;
    seen->values = false;
    (void)snprintf(seen->text,
                   sizeof(seen->text),
                   "%s",
                   (_text) ? _text : "");

    return;
}

// a check, as the sink takes one with its values
static void
d_internal_tests_pattern_values(
    void*                              _context,
    bool                               _result,
    const char*                        _text,
    const struct dj_test_check_values* _values,
    const char*                        _file,
    int                                _line
)
{
    struct dj_tests_pattern_seen* const seen =
        (struct dj_tests_pattern_seen*)_context;

    d_internal_tests_pattern_check(_context,
                                   _result,
                                   _text,
                                   NULL,
                                   _file,
                                   _line);

    // the values, each side as shown
    if (_values)
    {
        seen->values = true;
        (void)snprintf(seen->left_text,
                       sizeof(seen->left_text),
                       "%s",
                       (_values->left_text) ? _values->left_text : "");
        (void)snprintf(seen->left,
                       sizeof(seen->left),
                       "%s",
                       (_values->left) ? _values->left : "");
        (void)snprintf(seen->right_text,
                       sizeof(seen->right_text),
                       "%s",
                       (_values->right_text) ? _values->right_text : "");
        (void)snprintf(seen->right,
                       sizeof(seen->right),
                       "%s",
                       (_values->right) ? _values->right : "");
    }

    return;
}

// a sink that keeps what a check gives it, in place of the run's
static const struct dj_test_check_sink*
d_internal_tests_pattern_listen(
    struct dj_test_check_sink*    _sink,
    struct dj_tests_pattern_seen* _seen
)
{
    memset(_sink,
           0,
           sizeof(*_sink));
    memset(_seen,
           0,
           sizeof(*_seen));
    _sink->check        = &d_internal_tests_pattern_check;
    _sink->check_values = &d_internal_tests_pattern_values;
    _sink->context      = _seen;

    return d_test_suite_set_check_sink(_sink);
}

/******************************************************************************
 * directives
 *****************************************************************************/

D_TEST(directives, check, "CHECK: each match after the last, spaces loose")
{
    struct dj_test_pattern_result result;

    D_TEST_EXPECT(d_internal_tests_pattern_run(dj_tests_pattern_out,
                                               "CHECK: ports: 3\n"
                                               "CHECK: eth1\n"
                                               "CHECK: done",
                                               &result));
    D_TEST_EXPECT(result.outcome == D_TEST_PATTERN_HELD);
    D_TEST_EXPECT(result.held == 3u);
    D_TEST_EXPECT(result.why[0] == '\0');

    // out of order: the second searched after the first
    D_TEST_EXPECT(!d_internal_tests_pattern_run(dj_tests_pattern_out,
                                                "CHECK: eth1\n"
                                                "CHECK: ports",
                                                &result));
    D_TEST_EXPECT(result.outcome == D_TEST_PATTERN_FAILED);
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_CHECK);
    D_TEST_EXPECT(result.pattern_line == 2u);
    D_TEST_EXPECT(result.from_line == 4u);
    D_TEST_EXPECT(result.held == 1u);
    D_TEST_EXPECT(strcmp(result.why,
                         "CHECK, line 2 of the patterns, matches nothing in "
                         "the text from line 4 on") == 0);

    // a run of spaces matches any run, and prose lines are passed over
    D_TEST_EXPECT(d_internal_tests_pattern_run("a  \t  b\n",
                                               "// CHECK: a b\n"
                                               "CHECKS are prose; CHECKER: "
                                               "too",
                                               &result));
    D_TEST_EXPECT(result.held == 1u);

    // a carriage return before a newline is no part of a line
    D_TEST_EXPECT(d_internal_tests_pattern_run("a\r\nb\r\n",
                                               "CHECK: a\r\n"
                                               "CHECK-NEXT: b\r\n",
                                               &result));

    return true;
}

D_TEST(directives, next_same, "CHECK-NEXT on the next line, -SAME on its own")
{
    struct dj_test_pattern_result result;

    D_TEST_EXPECT(d_internal_tests_pattern_run(dj_tests_pattern_out,
                                               "CHECK: ports\n"
                                               "CHECK-NEXT: eth0 up\n"
                                               "CHECK-NEXT: eth1",
                                               &result));

    // a NEXT a line too far
    D_TEST_EXPECT(!d_internal_tests_pattern_run(dj_tests_pattern_out,
                                                "CHECK: ports\n"
                                                "CHECK-NEXT: eth1",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_NEXT);
    D_TEST_EXPECT(result.found_line == 4u);
    D_TEST_EXPECT(result.near_line == 3u);
    D_TEST_EXPECT(strcmp(result.why,
                         "CHECK-NEXT, line 2 of the patterns, matches line 4 "
                         "of the text, not the next line, 3") == 0);

    // a NEXT on the match before it's own line
    D_TEST_EXPECT(!d_internal_tests_pattern_run("a b\nc\n",
                                                "CHECK: a\n"
                                                "CHECK-NEXT: b",
                                                &result));
    D_TEST_EXPECT(result.found_line == 1u);
    D_TEST_EXPECT(strstr(result.why,
                         "the line of the match before it") != NULL);

    // SAME: after the match, on its line
    D_TEST_EXPECT(d_internal_tests_pattern_run("a b c\n",
                                               "CHECK: a\n"
                                               "CHECK-SAME: c",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("a b\nc\n",
                                                "CHECK: a\n"
                                                "CHECK-SAME: c",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_SAME);
    D_TEST_EXPECT(result.found_line == 2u);
    D_TEST_EXPECT(strstr(result.why,
                         "not line 1, where the match before it is") != NULL);

    return true;
}

D_TEST(directives, not_dag, "CHECK-NOT between matches, -DAG in any order")
{
    struct dj_test_pattern_result result;

    // a NOT holds between the matches around it, and to the end
    D_TEST_EXPECT(d_internal_tests_pattern_run(dj_tests_pattern_out,
                                               "CHECK: eth0\n"
                                               "CHECK-NOT: down\n"
                                               "CHECK: eth1\n"
                                               "CHECK: eth2\n"
                                               "CHECK-NOT: down",
                                               &result));
    D_TEST_EXPECT(result.held == 5u);
    D_TEST_EXPECT(!d_internal_tests_pattern_run(dj_tests_pattern_out,
                                                "CHECK: eth0\n"
                                                "CHECK-NOT: eth1\n"
                                                "CHECK: eth2",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_NOT);
    D_TEST_EXPECT(result.pattern_line == 2u);
    D_TEST_EXPECT(result.found_line == 4u);
    D_TEST_EXPECT(strcmp(result.why,
                         "CHECK-NOT, line 2 of the patterns, matches line 4 "
                         "of the text") == 0);

    // DAGs in any order, the next directive after the farthest
    D_TEST_EXPECT(d_internal_tests_pattern_run(dj_tests_pattern_out,
                                               "CHECK-DAG: eth2\n"
                                               "CHECK-DAG: eth0\n"
                                               "CHECK-NEXT: done",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run(dj_tests_pattern_out,
                                                "CHECK-DAG: eth2\n"
                                                "CHECK-DAG: eth0\n"
                                                "CHECK: eth1",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_CHECK);

    // two DAGs never take one match
    D_TEST_EXPECT(d_internal_tests_pattern_run("x x\n",
                                               "CHECK-DAG: x\n"
                                               "CHECK-DAG: x",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("x x\n",
                                                "CHECK-DAG: x\n"
                                                "CHECK-DAG: x\n"
                                                "CHECK-DAG: x",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_DAG);
    D_TEST_EXPECT(strstr(result.why,
                         "where its run's other matches are") != NULL);

    return true;
}

D_TEST(directives, empty_count, "CHECK-EMPTY and CHECK-COUNT-n")
{
    struct dj_test_pattern_result result;

    D_TEST_EXPECT(d_internal_tests_pattern_run("a\n\nb\n",
                                               "CHECK: a\n"
                                               "CHECK-EMPTY:\n"
                                               "CHECK-NEXT: b",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("a\nz\n",
                                                "CHECK: a\n"
                                                "CHECK-EMPTY:",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_EMPTY);
    D_TEST_EXPECT(result.near_line == 2u);
    D_TEST_EXPECT(strstr(result.why,
                         "line 2 of the text is not empty") != NULL);
    D_TEST_EXPECT(!d_internal_tests_pattern_run("a\n",
                                                "CHECK: a\n"
                                                "CHECK-EMPTY:",
                                                &result));
    D_TEST_EXPECT(strstr(result.why,
                         "no line follows line 1 of the text") != NULL);

    // COUNT: n matches, each after the one before, and one directive
    D_TEST_EXPECT(d_internal_tests_pattern_run("x\nx\nx\ny\n",
                                               "CHECK-COUNT-3: x\n"
                                               "CHECK-NEXT: y",
                                               &result));
    D_TEST_EXPECT(result.held == 2u);
    D_TEST_EXPECT(!d_internal_tests_pattern_run("x\nx\ny\n",
                                                "CHECK-COUNT-3: x",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_COUNT);
    D_TEST_EXPECT(result.held == 0u);
    D_TEST_EXPECT(strcmp(result.why,
                         "CHECK-COUNT-3, line 1 of the patterns, matches 2 "
                         "times in the text from line 1 on, not 3") == 0);

    return true;
}

D_TEST(directives, label, "CHECK-LABEL cuts the text into pieces")
{
    struct dj_test_pattern_result result;

    D_TEST_EXPECT(d_internal_tests_pattern_run("f1:\n a\nf2:\n b\n",
                                               "CHECK-LABEL: f1:\n"
                                               "CHECK: a\n"
                                               "CHECK-LABEL: f2:\n"
                                               "CHECK-NEXT: b",
                                               &result));
    D_TEST_EXPECT(result.held == 4u);

    // a check keeps to its label's piece
    D_TEST_EXPECT(!d_internal_tests_pattern_run("f1:\n b\nf2:\n a\n",
                                                "CHECK-LABEL: f1:\n"
                                                "CHECK: a\n"
                                                "CHECK-LABEL: f2:",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_CHECK);
    D_TEST_EXPECT(result.pattern_line == 2u);

    // a label not found
    D_TEST_EXPECT(!d_internal_tests_pattern_run("f1:\n",
                                                "CHECK-LABEL: f1:\n"
                                                "CHECK-LABEL: f2:",
                                                &result));
    D_TEST_EXPECT(result.kind == D_TEST_PATTERN_LABEL);
    D_TEST_EXPECT(result.pattern_line == 2u);

    return true;
}

/******************************************************************************
 * regexes
 *****************************************************************************/

D_TEST(regexes, regex_vars, "{{regex}}, [[NAME:regex]] and [[NAME]]")
{
    struct dj_test_pattern_result result;

    D_TEST_EXPECT(d_internal_tests_pattern_run(dj_tests_pattern_out,
                                               "CHECK: ports: {{[0-9]+}}\n"
                                               "CHECK: eth{{(0|7)}} up",
                                               &result));

    // a regex's alternation keeps to its own braces
    D_TEST_EXPECT(d_internal_tests_pattern_run("ab\n",
                                               "CHECK: a{{b|c}}",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("xc\n",
                                                "CHECK: a{{b|c}}",
                                                &result));

    // a variable defined, then used; its group counted past the others'
    D_TEST_EXPECT(d_internal_tests_pattern_run("id 42\nuse 42\n",
                                               "CHECK: id [[N:[0-9]+]]\n"
                                               "CHECK: use [[N]]",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("id 42\nuse 43\n",
                                                "CHECK: id [[N:[0-9]+]]\n"
                                                "CHECK: use [[N]]",
                                                &result));
    D_TEST_EXPECT(d_internal_tests_pattern_run("k=v a7\nv a7\n",
                                               "CHECK: {{(k)}}=[[V:[a-z]]] "
                                               "[[W:[a-z]([0-9])]]\n"
                                               "CHECK: [[V]] [[W]]",
                                               &result));

    // a value matches itself, its special bytes too
    D_TEST_EXPECT(d_internal_tests_pattern_run("set a.b*\nget a.b*\n",
                                               "CHECK: set [[K:[^ ]+]]\n"
                                               "CHECK: get [[K]]",
                                               &result));
    D_TEST_EXPECT(!d_internal_tests_pattern_run("set a.b*\nget axbb\n",
                                                "CHECK: set [[K:[^ ]+]]\n"
                                                "CHECK: get [[K]]",
                                                &result));

    // a regex's brackets inside a variable's: the first ]] outside them
    D_TEST_EXPECT(d_internal_tests_pattern_run("n 12\nm 12\n",
                                               "CHECK: n [[D:[[:digit:]]+]]\n"
                                               "CHECK: m [[D]]",
                                               &result));

    return true;
}

/******************************************************************************
 * bad
 *****************************************************************************/

// patterns that cannot be read, and the words that say why
static bool
d_internal_tests_pattern_bad(
    const char* _patterns,
    int         _kind,
    size_t      _line,
    const char* _words
)
{
    struct dj_test_pattern_result result;

    D_TEST_REQUIRE(!d_internal_tests_pattern_run(dj_tests_pattern_out,
                                                 _patterns,
                                                 &result));
    D_TEST_EXPECT(result.outcome == D_TEST_PATTERN_BAD);
    D_TEST_EXPECT(result.kind == _kind);
    D_TEST_EXPECT(result.pattern_line == _line);
    D_TEST_EXPECT(strstr(result.why,
                         _words) != NULL);

    return true;
}

D_TEST(bad, patterns, "patterns that cannot be read fail, saying why")
{
    D_TEST_EXPECT(d_internal_tests_pattern_bad("nothing here",
                                               D_TEST_PATTERN_NONE,
                                               0u,
                                               "the patterns hold no CHECK "
                                               "directive"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK-NXT: a",
                                               D_TEST_PATTERN_NONE,
                                               1u,
                                               "CHECK-NXT is no directive"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK-NEXT: a",
                                               D_TEST_PATTERN_NEXT,
                                               1u,
                                               "with no match before it"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: a\nCHECK:",
                                               D_TEST_PATTERN_CHECK,
                                               2u,
                                               "holds no pattern"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: a\nCHECK-EMPTY: x",
                                               D_TEST_PATTERN_EMPTY,
                                               2u,
                                               "holds a pattern, and takes "
                                               "none"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK-COUNT-0: a",
                                               D_TEST_PATTERN_COUNT,
                                               1u,
                                               "a count of 0"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: [[N]]",
                                               D_TEST_PATTERN_CHECK,
                                               1u,
                                               "[[N]], which no directive "
                                               "before it defines"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: {{[0-9}}",
                                               D_TEST_PATTERN_CHECK,
                                               1u,
                                               "the regex [0-9:"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: {{abc",
                                               D_TEST_PATTERN_CHECK,
                                               1u,
                                               "{{ with no }} after it"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: [[N:a",
                                               D_TEST_PATTERN_CHECK,
                                               1u,
                                               "[[ with no ]] after it"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK: [[9N:a]]",
                                               D_TEST_PATTERN_CHECK,
                                               1u,
                                               "a name is a letter or _"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK-LABEL: [[N:a]]",
                                               D_TEST_PATTERN_LABEL,
                                               1u,
                                               "which a label cannot"));
    D_TEST_EXPECT(d_internal_tests_pattern_bad("CHECK-NOT: [[N:a]]",
                                               D_TEST_PATTERN_NOT,
                                               1u,
                                               "a pattern that must not "
                                               "match"));

    return true;
}

/******************************************************************************
 * options
 *****************************************************************************/

D_TEST(options, options, "a prefix, strict spaces and whole lines")
{
    struct dj_test_pattern_options options = D_TEST_PATTERN_OPTIONS_INIT;
    struct dj_test_pattern_options filled;
    struct dj_test_pattern_result  result;
    const char* const              text    = "a  b\nab c\n";
    char                           name[32];

    // the knobs' options, by the macro and by the function
    d_test_pattern_options_init(&filled);
    D_TEST_EXPECT(strcmp(filled.prefix,
                         D_CFG_TEST_PATTERN_PREFIX) == 0);
    D_TEST_EXPECT(filled.strict == options.strict);
    D_TEST_EXPECT(filled.whole_lines == options.whole_lines);

    // another prefix: CHECK is prose then
    options.prefix = "EXPECT";
    D_TEST_EXPECT(d_test_pattern_match(text,
                                       strlen(text),
                                       "CHECK: zzz\nEXPECT: a b",
                                       strlen("CHECK: zzz\nEXPECT: a b"),
                                       &options,
                                       &result));
    D_TEST_EXPECT(strcmp(d_test_pattern_name(D_TEST_PATTERN_NEXT,
                                             "EXPECT",
                                             1u,
                                             name,
                                             sizeof(name)),
                         "EXPECT-NEXT") == 0);
    D_TEST_EXPECT(strcmp(d_test_pattern_name(D_TEST_PATTERN_COUNT,
                                             NULL,
                                             4u,
                                             name,
                                             sizeof(name)),
                         "CHECK-COUNT-4") == 0);

    // strict: a space is itself alone
    options.prefix = NULL;
    options.strict = true;
    D_TEST_EXPECT(!d_test_pattern_match(text,
                                        strlen(text),
                                        "CHECK: a b",
                                        strlen("CHECK: a b"),
                                        &options,
                                        &result));
    D_TEST_EXPECT(d_test_pattern_match(text,
                                       strlen(text),
                                       "CHECK: a  b",
                                       strlen("CHECK: a  b"),
                                       &options,
                                       &result));

    // whole lines: "ab" is no line; "ab c" is
    options.strict      = false;
    options.whole_lines = true;
    D_TEST_EXPECT(!d_test_pattern_match(text,
                                        strlen(text),
                                        "CHECK: ab",
                                        strlen("CHECK: ab"),
                                        &options,
                                        &result));
    D_TEST_EXPECT(d_test_pattern_match(text,
                                       strlen(text),
                                       "CHECK: ab c",
                                       strlen("CHECK: ab c"),
                                       &options,
                                       &result));

    // a prefix that is no word
    options.prefix      = "CHE CK";
    options.whole_lines = false;
    D_TEST_EXPECT(!d_test_pattern_match(text,
                                        strlen(text),
                                        "CHECK: a",
                                        strlen("CHECK: a"),
                                        &options,
                                        &result));
    D_TEST_EXPECT(result.outcome == D_TEST_PATTERN_BAD);

    return true;
}

/******************************************************************************
 * check
 *****************************************************************************/

D_TEST(check, words, "the check's text, and its values beneath a failure")
{
    struct dj_test_check_sink           sink;
    struct dj_tests_pattern_seen        seen;
    const struct dj_test_check_sink*    was  = NULL;
    bool                                held = true;

    // a pass: its text alone
    was  = d_internal_tests_pattern_listen(&sink,
                                           &seen);
    held = D_TEST_CHECK_MATCHES(NULL,
                                "out",
                                d_test_text_cstr(dj_tests_pattern_out),
                                d_test_text_cstr("CHECK: eth0 up"));
    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(held);
    D_TEST_EXPECT(seen.calls == 1);
    D_TEST_EXPECT(seen.result);
    D_TEST_EXPECT(strcmp(seen.text,
                         "out matches d_test_text_cstr(\"CHECK: eth0 up\")")
                  == 0);

    // a failure: the fault after its text, the nearest line beside the
    // pattern beneath it
    was  = d_internal_tests_pattern_listen(&sink,
                                           &seen);
    held = D_TEST_CHECK_MATCHES(NULL,
                                "out",
                                d_test_text_cstr("ready: 3 port\n"),
                                d_test_text_cstr("CHECK: ready: {{[0-9]+}} "
                                                 "ports"));
    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(!held);
    D_TEST_EXPECT(!seen.result);
    D_TEST_EXPECT(strstr(seen.text,
                         ": CHECK, line 1 of the patterns, matches nothing "
                         "in the text from line 1 on") != NULL);
    D_TEST_EXPECT(seen.values);
    D_TEST_EXPECT(strcmp(seen.left_text,
                         "line 1 of the text") == 0);
    D_TEST_EXPECT(strcmp(seen.left,
                         "\"ready: 3 port\"") == 0);
    D_TEST_EXPECT(strcmp(seen.right_text,
                         "CHECK, line 1 of the patterns") == 0);
    D_TEST_EXPECT(strcmp(seen.right,
                         "\"ready: {{[0-9]+}} ports\"") == 0);

    // patterns that cannot be read: their line at fault, alone
    was  = d_internal_tests_pattern_listen(&sink,
                                           &seen);
    held = D_TEST_CHECK_MATCHES(NULL,
                                NULL,
                                d_test_text_cstr("a\n"),
                                d_test_text_cstr("CHECK: a\nCHECK-NXT: b"));
    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(!held);
    D_TEST_EXPECT(strstr(seen.text,
                         "d_test_text_cstr(\"a\\n\") matches") == seen.text);
    D_TEST_EXPECT(seen.values);
    D_TEST_EXPECT(strcmp(seen.left_text,
                         "line 2 of the patterns") == 0);
    D_TEST_EXPECT(strcmp(seen.left,
                         "\"CHECK-NXT: b\"") == 0);
    D_TEST_EXPECT(seen.right_text[0] == '\0');

    return true;
}

D_TEST(check, sides, "files and a capture as the text and the patterns")
{
    struct dj_test_check_sink        sink;
    struct dj_tests_pattern_seen     seen;
    const struct dj_test_check_sink* was  = NULL;
    const char* const                dir  = d_test_temp_dir();
    char                             text[512];
    char                             patterns[512];
    char                             missing[512];
    bool                             held = false;

    D_TEST_REQUIRE(dir != NULL);
    (void)snprintf(text,
                   sizeof(text),
                   "%s/router.log",
                   dir);
    (void)snprintf(patterns,
                   sizeof(patterns),
                   "%s/router.chk",
                   dir);
    (void)snprintf(missing,
                   sizeof(missing),
                   "%s/none.chk",
                   dir);
    D_TEST_REQUIRE(d_file_write_all(text,
                                    dj_tests_pattern_out,
                                    strlen(dj_tests_pattern_out)) == 0);
    D_TEST_REQUIRE(d_file_write_all(patterns,
                                    "CHECK: ports: [[N:[0-9]+]]\n"
                                    "CHECK-NEXT: eth0 up\n",
                                    strlen("CHECK: ports: [[N:[0-9]+]]\n"
                                           "CHECK-NEXT: eth0 up\n")) == 0);

    // both files, by the spec form
    D_TEST_EXPECT_MATCHES(d_test_text_file(text),
                          d_test_text_file(patterns));

    // a file that cannot be read fails, saying so
    was  = d_internal_tests_pattern_listen(&sink,
                                           &seen);
    held = D_TEST_CHECK_MATCHES(NULL,
                                "log",
                                d_test_text_file(text),
                                d_test_text_file(missing));
    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(!held);
    D_TEST_EXPECT(strstr(seen.text,
                         "the patterns' file") != NULL);
    D_TEST_EXPECT(!seen.values);

    // no text at all
    was  = d_internal_tests_pattern_listen(&sink,
                                           &seen);
    held = D_TEST_CHECK_MATCHES(NULL,
                                "nothing",
                                d_test_text_cstr(NULL),
                                d_test_text_file(patterns));
    (void)d_test_suite_set_check_sink(was);
    D_TEST_EXPECT(!held);
    D_TEST_EXPECT(strstr(seen.text,
                         ": no text") != NULL);

    // what the test printed, captured
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT));
    printf("ports: 2\neth0 up\neth1 up\n");
    (void)fflush(stdout);
    D_TEST_EXPECT_MATCHES(d_test_captured(D_TEST_STDOUT),
                          d_test_text_cstr("CHECK: ports: [[N:[0-9]+]]\n"
                                           "CHECK-NOT: down\n"
                                           "CHECK: eth1 up"));

    return true;
}
