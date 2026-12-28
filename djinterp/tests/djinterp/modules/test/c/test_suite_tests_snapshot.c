/*******************************************************************************
* djinterp [test]                                    test_suite_tests_snapshot.c
*
* test_suite.h's suite, section 19, and test_snapshot.h: snapshots. The
* redaction rules, the path's template, and what each mode does with a
* snapshot that is missing, the same, or different.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_snapshot.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, FILE
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the inner suites
//------------------------------------------------------------------------------

// dj_internal_tests_snapshot_template
//   variable: the inner suites' template, in the test's own directory.
static D_TESTS_TEST_SUITE_PER_THREAD char
    dj_internal_tests_snapshot_template[600] = {0};

/**
 * @brief Runs an inner suite whose one test checks one snapshot, or two
 *        unnamed and one named, in a mode.
 *
 * @param[in]  _mode     D_TEST_SNAPSHOT_*.
 * @param[in]  _update   the update mode.
 * @param[in]  _text     the text.
 * @param[out] _summary  the counts.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_snapshot_run(
    int                     _mode,
    bool                    _update,
    const char*             _text,
    struct dj_test_summary* _summary
)
{
    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite* const  s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    // no suite
    if (!s)
    {
        return NULL;
    }

    d_test_suite_options_init(&options);
    options.stream          = stream;
    options.snapshot        = _mode;
    options.update          = _update;
    options.snapshot_path   = dj_internal_tests_snapshot_template;
    options.snapshot_redact = "#=N";
    d_test_suite_set_options(s,
                             &options);
    (void)d_test_suite_module(s, "shots");
    (void)d_test_suite_block(s, "pages");
    (void)d_test_suite_test(s, "page");
    (void)D_TEST_CHECK_SNAPSHOT(s, _text);
    (void)D_TEST_CHECK_SNAPSHOT(s, "second\n");
    (void)D_TEST_CHECK_SNAPSHOT_NAMED(s, "named\n", "summary");

    return d_tests_test_suite_report(s,
                                     stream,
                                     NULL,
                                     _summary);
}

/*
d_tests_test_suite_snapshot_redact
  Redaction.
  Tests the following:
  - # takes every digit, @ every hex digit, ? one character, * the shortest
    run within a line that lets the rest match, \ the next character itself
  - rules are separated by ';' or newlines, and \; is a ';' in one
  - a rule with no '=' is passed over
  - rules added are applied after the given ones, until cleared
*/
bool
d_tests_test_suite_snapshot_redact(void)
{
    char* text = d_test_snapshot_redacted("took 15 ms at 0x7ffd; id a1-b2\n"
                                          "x=1;y",
                                          "# ms=T;0x@=ADDR\nid *-?2=ID;"
                                          "x\\=#\\;=X;nothing");

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "took T at ADDR; ID\nXy") == 0);
    free(text);

    D_TEST_REQUIRE(d_test_snapshot_redact("@", "HEX"));
    D_TEST_EXPECT(!d_test_snapshot_redact("", "none"));
    text = d_test_snapshot_redacted("cafe 12 beef",
                                    "#=N");
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text, "HEX N HEX") == 0);
    free(text);
    d_test_snapshot_redact_clear();
    text = d_test_snapshot_redacted("cafe",
                                    NULL);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text, "cafe") == 0);
    free(text);
    D_TEST_EXPECT(d_test_snapshot_redacted(NULL, "#=N") == NULL);

    return true;
}

/*
d_tests_test_suite_snapshot_path
  The path's template.
  Tests the following:
  - {dir} is the source's directory, "." for none; {file} its name, its
    extension dropped; {module}, {block}, {test} and {name} the names, a
    name the test's where none is given
  - a character a file name cannot hold is made '_'
  - a placeholder it does not know is kept; a path too long is 0
*/
bool
d_tests_test_suite_snapshot_path(void)
{
    char path[256] = {0};

    D_TEST_EXPECT(d_test_snapshot_path(NULL,
                                       "src/a/t.c",
                                       "m",
                                       "b",
                                       "t",
                                       NULL,
                                       path,
                                       sizeof(path)) != 0u);
    D_TEST_EXPECT(strcmp(path, "src/a/snapshots/m.b.t.snap") == 0);
    (void)d_test_snapshot_path("{dir}/{file}/{test}-{name}{x}",
                               "t.c",
                               NULL,
                               NULL,
                               "a/b:c",
                               "n?",
                               path,
                               sizeof(path));
    D_TEST_EXPECT(strcmp(path, "./t/a_b_c-n_{x}") == 0);
    D_TEST_EXPECT(d_test_snapshot_path(NULL,
                                       "t.c",
                                       "m",
                                       "b",
                                       "t",
                                       NULL,
                                       path,
                                       8u) == 0u);

    return true;
}

/*
d_tests_test_suite_snapshot_modes
  The modes.
  Tests the following:
  - check fails a missing snapshot, saying how to have one
  - new writes a missing one and passes; then check passes it, redacted
  - pending writes NAME.new beside one that differs, and fails with the
    difference; the snapshot is left as it was
  - rewrite, and --update in check, rewrite it and fail as updated
  - a second unnamed snapshot is NAME-2; a named one keeps its name
*/
bool
d_tests_test_suite_snapshot_modes(void)
{
    struct dj_test_summary summary = {0};
    const char* const      dir     = d_test_temp_dir();
    char                   path[600]  = {0};
    char*                  report  = NULL;
    char*                  stored  = NULL;

    D_TEST_REQUIRE(dir != NULL);
    (void)snprintf(dj_internal_tests_snapshot_template,
                   sizeof(dj_internal_tests_snapshot_template),
                   "%s/{module}.{block}.{name}.snap",
                   dir);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/shots.pages.page.snap",
                   dir);

    report = d_internal_tests_snapshot_run(D_TEST_SNAPSHOT_CHECK,
                                           false,
                                           "run 1\n",
                                           &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks_failed == 3u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "no snapshot yet"));
    free(report);

    report = d_internal_tests_snapshot_run(D_TEST_SNAPSHOT_NEW,
                                           false,
                                           "run 1\n",
                                           &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks_failed == 0u);
    free(report);
    stored = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(stored != NULL);
    D_TEST_EXPECT(strcmp(stored, "run N\n") == 0);
    free(stored);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/shots.pages.page-2.snap",
                   dir);
    stored = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT(stored != NULL);
    free(stored);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/shots.pages.summary.snap",
                   dir);
    stored = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT(stored != NULL);
    free(stored);

    report = d_internal_tests_snapshot_run(D_TEST_SNAPSHOT_CHECK,
                                           false,
                                           "run 2\n",
                                           &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks_failed == 0u);
    free(report);

    report = d_internal_tests_snapshot_run(D_TEST_SNAPSHOT_PENDING,
                                           false,
                                           "other\n",
                                           &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "page.snap.new"));
    free(report);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/shots.pages.page.snap.new",
                   dir);
    stored = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(stored != NULL);
    D_TEST_EXPECT(strcmp(stored, "other\n") == 0);
    free(stored);

    report = d_internal_tests_snapshot_run(D_TEST_SNAPSHOT_CHECK,
                                           true,
                                           "other\n",
                                           &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.checks_failed == 1u) &&
                   (summary.checks_updated == 1u) );
    free(report);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/shots.pages.page.snap",
                   dir);
    stored = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(stored != NULL);
    D_TEST_EXPECT(strcmp(stored, "other\n") == 0);
    free(stored);

    return true;
}
