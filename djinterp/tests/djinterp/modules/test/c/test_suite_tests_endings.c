/*******************************************************************************
* djinterp [test]                                     test_suite_tests_endings.c
*
* test_suite.h's suite, section 10: a test's output and how an expression
* ends. A test captures what it writes to the standard output and error, and
* compares it; an ending check runs an expression in a child process, a
* fork or the program run again, and judges whether it exited, with which
* code, or ended by a signal.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_endings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <signal.h>  // SIGABRT
#include <stdio.h>   // printf, fprintf, fputs, fflush, snprintf, fopen,
                     // fopen_s
#include <stdlib.h>  // abort, exit, free
#include <string.h>  // strcmp
#if !defined(_WIN32)
    #include <unistd.h>  // close
#endif  // !defined(_WIN32)


// the inner tests' helpers
//------------------------------------------------------------------------------

// exits with a code, saying so on stderr first
static int
d_internal_tests_test_suite_end_exit(
    int _code
)
{
    fprintf(stderr,
            "leaving with %d\n",
            _code);
    exit(_code);
}

// aborts, after a line on stdout, flushed, since an abort loses what is not
static int
d_internal_tests_test_suite_end_abort(void)
{
    fputs("about to abort\n",
          stdout);
    (void)fflush(stdout);
    abort();
}

// returns, as an expression that does not end the process does
static int
d_internal_tests_test_suite_end_none(void)
{
    return 0;
}

#if !defined(_WIN32)
// returns after closing each descriptor past the standard three, the pipe
// its child tells the parent on among them
static int
d_internal_tests_test_suite_end_untold(void)
{
    for (int fd = 3; fd < 1024; fd++)
    {
        (void)close(fd);
    }

    return 0;
}
#endif  // !defined(_WIN32)

/**
 * @brief Writes a small file in a directory, by the C library's own fopen;
 *        Microsoft's runtime is given fopen_s, since it deprecates fopen
 *        (C4996), which /sdl makes an error.
 *
 * @param[in] _dir   the directory.
 * @param[in] _name  the file's name.
 * @param[in] _text  what it holds.
 * @return `true` when it was written.
 */
static bool
d_internal_tests_test_suite_end_put(
    const char* _dir,
    const char* _name,
    const char* _text
)
{
    char  path[1300] = {0};
    FILE* file       = NULL;

    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
                   _dir,
                   _name);
#if defined(_MSC_VER)
    // fopen_s answers with the reason; the stream is NULL on failure
    if (fopen_s(&file,
                path,
                "wb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(path,
                 "wb");
#endif  // _MSC_VER

    // no file
    if (!file)
    {
        return false;
    }

    (void)fputs(_text,
                file);

    return (fclose(file) == 0);
}

/**
 * @brief Reads a small file in a directory whole.
 *
 * @param[in] _dir   the directory.
 * @param[in] _name  the file's name.
 * @return its text, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_test_suite_end_get(
    const char* _dir,
    const char* _name
)
{
    char path[1300] = {0};

    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
                   _dir,
                   _name);

    return d_tests_test_suite_read_file(path);
}

// writes, in the test's directory as its child has it, that directory's
// name, then exits
static int
d_internal_tests_test_suite_end_writes(void)
{
    const char* const dir = d_test_temp_dir();

    exit( ( (dir) &&
            (d_internal_tests_test_suite_end_put(dir,
                                                 "seen",
                                                 dir)) ) ? 0 : 5 );
}

// the inner tests
//------------------------------------------------------------------------------

static bool
d_internal_tests_test_suite_end_captures(void)
{
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT | D_TEST_STDERR));
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT));
    printf("out %d\n",
           1);
    fputs("err\n",
          stderr);
    D_TEST_REQUIRE_TEXT(d_test_captured(D_TEST_STDOUT),
                        d_test_text_cstr("out 1\n"));
    D_TEST_REQUIRE_TEXT(d_test_captured(D_TEST_STDERR),
                        d_test_text_cstr("err\n"));
    printf("more\n");
    D_TEST_REQUIRE_TEXT(d_test_captured(D_TEST_STDOUT),
                        d_test_text_cstr("out 1\nmore\n"));

    return true;
}

static bool
d_internal_tests_test_suite_end_holds(void)
{
    D_TEST_REQUIRE_EXIT(3,
                        d_internal_tests_test_suite_end_exit(3));
    D_TEST_REQUIRE_TEXT(d_test_ending_output(D_TEST_STDERR),
                        d_test_text_cstr("leaving with 3\n"));
    D_TEST_REQUIRE_EXIT(D_TEST_ENDS_ANY,
                        d_internal_tests_test_suite_end_exit(9));
    D_TEST_REQUIRE_SIGNAL(SIGABRT,
                          d_internal_tests_test_suite_end_abort());
    D_TEST_REQUIRE_TEXT(d_test_ending_output(D_TEST_STDOUT),
                        d_test_text_cstr("about to abort\n"));
    D_TEST_REQUIRE_SIGNAL(D_TEST_ENDS_ANY,
                          d_internal_tests_test_suite_end_abort());
#if !defined(_WIN32)
    // a pipe the expression closed: the child's end alone is judged, and
    // its stderr says why
    D_TEST_REQUIRE_EXIT(0,
                        d_internal_tests_test_suite_end_untold());
    D_TEST_REQUIRE_TEXT(d_test_ending_output(D_TEST_STDERR),
                        d_test_text_cstr("dtest: the child could not tell "
                                         "its parent how its expression "
                                         "went\n"));
#endif  // !defined(_WIN32)

    return true;
}

static bool
d_internal_tests_test_suite_end_dirs(void)
{
    const char* const dir  = d_test_temp_dir();
    char*             seen = NULL;
    bool              same = false;

    D_TEST_REQUIRE(dir != NULL);
    D_TEST_REQUIRE(d_internal_tests_test_suite_end_put(dir,
                                                       "before",
                                                       "here"));
    D_TEST_REQUIRE_EXIT(0,
                        d_internal_tests_test_suite_end_writes());
    seen = d_internal_tests_test_suite_end_get(dir,
                                               "seen");
    same = ( (seen) &&
             (strcmp(seen,
                     dir) == 0) );
    free(seen);
    D_TEST_REQUIRE(same);

    return true;
}

static bool
d_internal_tests_test_suite_end_fails(void)
{
    (void)D_TEST_EXPECT_EXIT(1,
                             d_internal_tests_test_suite_end_none());
    (void)D_TEST_EXPECT_EXIT(1,
                             d_internal_tests_test_suite_end_exit(2));
    (void)D_TEST_EXPECT_SIGNAL(SIGABRT,
                               d_internal_tests_test_suite_end_exit(0));
    (void)D_TEST_EXPECT_EXIT(0,
                             d_internal_tests_test_suite_end_abort());

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_test_suite_end_capture_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_end_captures,
                "captures both streams")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_end_hold_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_end_holds,
                "endings that are as asked")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_end_dir_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_end_dirs,
                "a child's directory is its test's")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_end_fail_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_end_fails,
                "endings that are not")
};

/*
d_tests_test_suite_endings_capture
  A test's output, captured.
  Tests the following:
  - what a test writes to stdout and stderr is kept, each apart, and compared
    as a text, growing as the test writes more
  - capturing a stream twice in a scope keeps the first capture
  - outside the test's scope, a stream is not captured: no text
*/
bool
d_tests_test_suite_endings_capture(void)
{
    struct dj_test_summary summary = {0};
    int                    code    = 0;
    char* const            report  = d_tests_test_suite_run_row(
                                         dj_internal_tests_test_suite_end_capture_rows,
                                         NULL,
                                         &summary,
                                         &code);

    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(summary.checks == 5);
    D_TEST_EXPECT(d_test_captured(D_TEST_STDOUT).text == NULL);

    return true;
}

/*
d_tests_test_suite_endings_hold
  Ending checks that hold.
  Tests the following:
  - an exit with the code asked for, and with any code
  - an abort, as SIGABRT asked for, and as any signal
  - what the child wrote to stderr and stdout is the ending's output
  - an expression that closes the pipe its child tells on is judged by its
    end alone, and its child says so on stderr (not on Windows, whose
    handles it cannot close so)
  - a fork, or the program run again (--child=exec, and Windows): run
    again, the checks before its own give their verdicts and outputs as the
    parent had them
*/
bool
d_tests_test_suite_endings_hold(void)
{
    struct dj_test_summary summary = {0};
    int                    code    = 0;
    char* const            report  = d_tests_test_suite_run_row(
                                         dj_internal_tests_test_suite_end_hold_rows,
                                         NULL,
                                         &summary,
                                         &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests_failed == 0);
#if defined(_WIN32)
    D_TEST_EXPECT(summary.checks == 6);
#else
    D_TEST_EXPECT(summary.checks == 8);
#endif  // _WIN32
    free(report);

    return true;
}

/*
d_tests_test_suite_endings_dir
  An ending's child and its test's directory.
  Tests the following:
  - the directory the child's test has is the parent's test's, fork or the
    program run again: what the child writes there, the parent finds
  - the files the test wrote before the check stay, the program run again
    writing them again
*/
bool
d_tests_test_suite_endings_dir(void)
{
    struct dj_test_summary summary = {0};
    int                    code    = 0;
    char* const            report  = d_tests_test_suite_run_row(
                                         dj_internal_tests_test_suite_end_dir_rows,
                                         NULL,
                                         &summary,
                                         &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(summary.checks == 4);
    free(report);

    return true;
}

/*
d_tests_test_suite_endings_fail
  Ending checks that fail, and what each says.
  Tests the following:
  - an expression that returned: "it returned"
  - an exit with another code: "it exited with 2"
  - an exit where a signal was asked for: "it exited with 0"
  - a signal where an exit was asked for: "it ended with signal 6"; on
    Windows an abort reads so too, with SIGABRT's number there
*/
bool
d_tests_test_suite_endings_fail(void)
{
    struct dj_test_summary summary = {0};
    int                    code    = 0;
    char                   text[48] = {0};
    char* const            report  = d_tests_test_suite_run_row(
                                         dj_internal_tests_test_suite_end_fail_rows,
                                         NULL,
                                         &summary,
                                         &code);

    (void)snprintf(text,
                   sizeof(text),
                   "it ended with signal %d",
                   SIGABRT);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 4);
    D_TEST_EXPECT(summary.checks_failed == 4);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "it returned"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "it exited with 2"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "it exited with 0"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              text));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_test_suite_end_none() exits with 1"));
    free(report);

    return true;
}
