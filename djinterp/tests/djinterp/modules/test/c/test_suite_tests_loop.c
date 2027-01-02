/*******************************************************************************
* djinterp [test]                                        test_suite_tests_loop.c
*
* test_suite.h's suite, section 3.17: the developer loop. A run's line of
* marks, a mark a test and 64 a line, before its report; the slowest tests,
* slowest first; a focus tag, the tests it leaves out, and a run that forbids
* it; a watch, which a run inside a test never keeps, and which, kept by a
* program of its own, runs it again after a change; and the flags.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_loop.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // fopen, fopen_s, fputs, remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strstr, strncmp
// djinterp
#include "../../../../../inc/djinterp/c/dtime.h"  // d_sleep_ms
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_create
#if D_TEST_SUITE_HAS_WATCH
#if defined(__linux__)
    // posix
    #include <fcntl.h>     // open, O_WRONLY, O_CREAT, O_TRUNC
    #include <signal.h>    // kill, SIGTERM
    #include <sys/wait.h>  // waitpid
    #include <unistd.h>    // fork, execv, dup2, _exit
#endif  // __linux__
#endif  // D_TEST_SUITE_HAS_WATCH


// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_loop_ran
//   variable: how many inner tests ran.
static D_TESTS_TEST_SUITE_PER_THREAD size_t dj_internal_tests_loop_ran = 0u;

static bool
d_internal_tests_loop_pass(void)
{
    dj_internal_tests_loop_ran++;
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_loop_fail(void)
{
    dj_internal_tests_loop_ran++;
    D_TEST_EXPECT(false);

    return true;
}

static bool
d_internal_tests_loop_skip(void)
{
    dj_internal_tests_loop_ran++;
    D_TEST_SKIP("not here");

    return true;
}

static bool
d_internal_tests_loop_xfail(void)
{
    dj_internal_tests_loop_ran++;
    D_TEST_XFAIL("known");
    D_TEST_EXPECT(false);

    return true;
}

static bool
d_internal_tests_loop_slow40(void)
{
    d_sleep_ms(40u);
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_loop_quick(void)
{
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_loop_slow20(void)
{
    d_sleep_ms(20u);
    D_TEST_EXPECT(true);

    return true;
}

// a pass, a failure, a skip and an expected failure
static const struct dj_test_case_spec
dj_internal_tests_loop_marks_rows[] =
{
    D_TEST_CASE(d_internal_tests_loop_pass, "passes"),
    D_TEST_CASE(d_internal_tests_loop_fail, "fails"),
    D_TEST_CASE(d_internal_tests_loop_skip, "is skipped"),
    D_TEST_CASE(d_internal_tests_loop_xfail, "fails, as expected")
};

static const struct dj_test_block_spec
dj_internal_tests_loop_marks_blocks[] =
{
    { "a", "four ends", dj_internal_tests_loop_marks_rows, 4u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_loop_marks_module =
{
    "marks", "a mark each", dj_internal_tests_loop_marks_blocks, 1u, NULL,
    NULL, NULL
};

// D_TESTS_LOOP_ROW, D_TESTS_LOOP_TEN
//   macros: a passing row named t<_n>, and ten of them.
#define D_TESTS_LOOP_ROW(_n)                                                  \
    { "t" #_n, "passes", &d_internal_tests_loop_pass, 0u, NULL, NULL,         \
      __FILE__, __LINE__ }
#define D_TESTS_LOOP_TEN(_n)                                                  \
    D_TESTS_LOOP_ROW(_n##0), D_TESTS_LOOP_ROW(_n##1),                         \
    D_TESTS_LOOP_ROW(_n##2), D_TESTS_LOOP_ROW(_n##3),                         \
    D_TESTS_LOOP_ROW(_n##4), D_TESTS_LOOP_ROW(_n##5),                         \
    D_TESTS_LOOP_ROW(_n##6), D_TESTS_LOOP_ROW(_n##7),                         \
    D_TESTS_LOOP_ROW(_n##8), D_TESTS_LOOP_ROW(_n##9)

// seventy passes, more than a line of marks holds
static const struct dj_test_case_spec
dj_internal_tests_loop_wide_rows[] =
{
    D_TESTS_LOOP_TEN(1), D_TESTS_LOOP_TEN(2), D_TESTS_LOOP_TEN(3),
    D_TESTS_LOOP_TEN(4), D_TESTS_LOOP_TEN(5), D_TESTS_LOOP_TEN(6),
    D_TESTS_LOOP_TEN(7)
};

static const struct dj_test_block_spec
dj_internal_tests_loop_wide_blocks[] =
{
    { "w", "seventy passes", dj_internal_tests_loop_wide_rows, 70u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_loop_wide_module =
{
    "wide", "two lines of marks", dj_internal_tests_loop_wide_blocks, 1u,
    NULL, NULL, NULL
};

// a block tagged focus, and a block with one test of its own tagged so
static const struct dj_test_case_spec
dj_internal_tests_loop_f_rows[] =
{
    D_TEST_CASE(d_internal_tests_loop_pass, "passes"),
    { "again", "passes", &d_internal_tests_loop_pass, 0u, NULL, NULL,
    __FILE__, __LINE__ }
};

static const struct dj_test_case_spec
dj_internal_tests_loop_g_rows[] =
{
    { "g1", "passes", &d_internal_tests_loop_pass, 0u, NULL, NULL,
    __FILE__, __LINE__ },
    D_TEST_CASE_TAGS(d_internal_tests_loop_quick, "tagged focus",
                     "fast focus"),
    { "g3", "passes", &d_internal_tests_loop_pass, 0u, NULL, NULL,
    __FILE__, __LINE__ }
};

static const struct dj_test_block_spec
dj_internal_tests_loop_focus_blocks[] =
{
    { "f", "tagged focus", dj_internal_tests_loop_f_rows, 2u,
      NULL, NULL, NULL, NULL, "focus" },
    { "g", "one test tagged focus", dj_internal_tests_loop_g_rows, 3u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_loop_focus_module =
{
    "focus", "three tests tagged focus", dj_internal_tests_loop_focus_blocks,
    2u, NULL, NULL, NULL
};

// three tests of three lengths
static const struct dj_test_case_spec
dj_internal_tests_loop_slow_rows[] =
{
    D_TEST_CASE(d_internal_tests_loop_slow40, "takes 40 ms"),
    D_TEST_CASE(d_internal_tests_loop_quick, "takes none"),
    D_TEST_CASE(d_internal_tests_loop_slow20, "takes 20 ms")
};

static const struct dj_test_block_spec
dj_internal_tests_loop_slow_blocks[] =
{
    { "s", "three lengths", dj_internal_tests_loop_slow_rows, 3u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_loop_slow_module =
{
    "slow", "the slowest first", dj_internal_tests_loop_slow_blocks, 1u,
    NULL, NULL, NULL
};

/**
 * @brief Runs a module with flags, the report to a file in the leaf's output
 *        directory, and gives back what it wrote.
 *
 * @param[in]  _module  the module.
 * @param[in]  _flags   the flags; `NULL` last.
 * @param[out] _code    receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_loop_run(
    const struct dj_test_module_spec* _module,
    const char* const*                _flags,
    int*                              _code
)
{
    const struct dj_test_module_spec* modules[1] = { _module };
    char                              path[512]   = {0};
    char                              output[600] = {0};
    char*                             argv[12]    = {NULL};
    int                               argc        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_loop.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";

    // the caller's flags
    for (size_t i = 0; ( (_flags[i]) && (argc < 11) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    dj_internal_tests_loop_ran = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "loop",
                                modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/**
 * @brief How many times a piece of text is in a text.
 *
 * @param[in] _text   the text; `NULL` holds none.
 * @param[in] _piece  the piece.
 * @return how many.
 */
static size_t
d_internal_tests_loop_count(
    const char* _text,
    const char* _piece
)
{
    size_t      count = 0u;
    const char* at    = _text;

    while ( (at) &&
            ( (at = strstr(at, _piece)) != NULL ) )
    {
        count++;
        at += strlen(_piece);
    }

    return count;
}


//==============================================================================
// 2.27  THE DEVELOPER LOOP
//==============================================================================

/*
d_tests_test_suite_loop_marks
  A run's line of marks.
  Tests the following:
  - a mark as each test ends, its heading before them and its report after:
    '.' a pass, 'F' a failure, 's' a skip, 'x' an expected failure
  - a line not full is filled out, so its count stands where a full line's
    does; a full line ends with its count as its last mark is made
  - a run with no report has no marks; a run that asks for none, none
  - the progress functions: a line begun nowhere writes nothing; a mark
    that is not counted takes a column, and no count
*/
bool
d_tests_test_suite_loop_marks(void)
{
    static const char* const dots[]     = { "--progress=dots", NULL };
    static const char* const none[]     = { "--progress=none", NULL };
    struct dj_test_suite_options options;
    struct dj_test_progress      progress;
    char                         line[96] = {0};
    int                          code     = -1;
    char*                        text     = NULL;

    // four ends, a line of four marks, the report after
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_marks_module,
                                     dots,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    (void)snprintf(line,
                   sizeof(line),
                   "== loop ==\n.Fsx%60s  4\n",
                   "");
    D_TEST_EXPECT(strncmp(text,
                          line,
                          strlen(line)) == 0);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(strstr(text, "-- summary --") != NULL);
    free(text);

    // seventy: a full line, then six marks
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_wide_module,
                                     dots,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    (void)snprintf(line,
                   sizeof(line),
                   "%.32s%.32s  64\n",
                   "................................",
                   "................................");
    D_TEST_EXPECT(strstr(text, line) != NULL);
    (void)snprintf(line,
                   sizeof(line),
                   "......%58s  70\n",
                   "");
    D_TEST_EXPECT(strstr(text, line) != NULL);
    free(text);

    // asked for none: none
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_wide_module,
                                     none,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strstr(text, "......") == NULL);
    free(text);

    // the functions: nowhere, then a stream of a report's own
    d_test_suite_options_init(&options);
    options.progress = D_TEST_SUITE_PROGRESS_DOTS;
    options.output   = D_TEST_SUITE_OUTPUT_NONE;
    d_test_progress_begin(&progress,
                          &options);
    D_TEST_EXPECT(progress.file == NULL);
    D_TEST_EXPECT(progress.ostream == NULL);
    d_test_progress_mark(&progress,
                         '.',
                         true);
    D_TEST_EXPECT(progress.tests == 0u);
    options.output = NULL;
    options.color  = D_TEST_SUITE_COLOR_NEVER;
    options.stream = d_tests_test_suite_scratch();
    D_TEST_REQUIRE(options.stream != NULL);
    d_test_progress_begin(&progress,
                          &options);
    d_test_progress_mark(&progress,
                         '.',
                         true);
    d_test_progress_mark(&progress,
                         'F',
                         false);
    d_test_progress_mark(&progress,
                         '\0',
                         true);
    D_TEST_EXPECT(progress.tests == 1u);
    D_TEST_EXPECT(progress.column == 2u);
    d_test_progress_end(&progress);
    D_TEST_EXPECT(progress.column == 0u);
    d_test_progress_end(&progress);
    d_test_progress_begin(NULL,
                          &options);
    d_test_progress_mark(NULL,
                         '.',
                         true);
    d_test_progress_end(NULL);
    (void)fclose(options.stream);

    return true;
}

/*
d_tests_test_suite_loop_durations
  The slowest tests.
  Tests the following:
  - --durations=2 lists the two slowest, slowest first, before the summary,
    and not the third
  - a run that lists them times its tests, untimed as the knob leaves it
  - asked for more than the run timed, it lists those it timed
*/
bool
d_tests_test_suite_loop_durations(void)
{
    static const char* const two[]  = { "--durations=2", NULL };
    static const char* const many[] = { "--durations=9", NULL };
    int                      code   = -1;
    char*                    text   = NULL;

    text = d_internal_tests_loop_run(&dj_internal_tests_loop_slow_module,
                                     two,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);

    const char* const list    = strstr(text,
                                       "-- slowest 2 --");
    const char* const forty   = strstr(text,
                                       "slow/s/d_internal_tests_loop_slow40");
    const char* const twenty  = strstr(text,
                                       "slow/s/d_internal_tests_loop_slow20");
    const char* const summary = strstr(text,
                                       "-- summary --");

    D_TEST_EXPECT(list != NULL);
    D_TEST_EXPECT( (forty)           &&
                   (twenty)          &&
                   (list)            &&
                   (summary)         &&
                   (list < forty)    &&
                   (forty < twenty)  &&
                   (twenty < summary) );
    D_TEST_EXPECT(d_internal_tests_loop_count(
                      text,
                      "slow/s/d_internal_tests_loop_quick") == 0u);
    D_TEST_EXPECT(strstr(text, "  time:    ") != NULL);
    free(text);

    text = d_internal_tests_loop_run(&dj_internal_tests_loop_slow_module,
                                     many,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strstr(text, "-- slowest 3 --") != NULL);
    free(text);

    return true;
}

/*
d_tests_test_suite_loop_focus
  Focus.
  Tests the following:
  - a block tagged focus, and a test tagged so beside others: only those
    three run, the summary says two were left out, and the run passes
  - --no-focus runs all five, says three are tagged, and fails
  - a filter that picks no focused test: focus does nothing
  - a list names only the focused tests; where focus is forbidden, all
*/
bool
d_tests_test_suite_loop_focus(void)
{
    static const char* const plain[]     = { NULL };
    static const char* const forbidden[] = { "--no-focus", NULL };
    static const char* const allowed[]   = { "--no-focus", "--focus", NULL };
    static const char* const unpicked[]  = { "--filter=focus/g/g1", NULL };
    static const char* const listed[]    = { "--list", NULL };
    static const char* const all[]       = { "--list", "--no-focus", NULL };
    int                      code        = -1;
    char*                    text        = NULL;

    // focused: three of five
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     plain,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(dj_internal_tests_loop_ran == 2u);
    D_TEST_EXPECT(strstr(text,
                         "  focus:   2 tests left out: only the tests "
                         "tagged focus ran\n") != NULL);
    D_TEST_EXPECT(strstr(text, "tests:   3 (3 passed") != NULL);
    free(text);

    // forbidden: every test, and a failure
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     forbidden,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_loop_ran == 4u);
    D_TEST_EXPECT(strstr(text,
                         "  focus:   3 tests tagged focus, which this run "
                         "forbids: it fails\n") != NULL);
    D_TEST_EXPECT(strstr(text,
                         "result:  FAILED (focus is forbidden in this "
                         "run)\n") != NULL);
    free(text);

    // allowed again, the later flag winning
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     allowed,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    free(text);

    // a filter picking no focused test
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     unpicked,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(dj_internal_tests_loop_ran == 1u);
    D_TEST_EXPECT(strstr(text, "focus:") == NULL);
    free(text);

    // a list: the focused, or, forbidden, all
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     listed,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "focus/f/d_internal_tests_loop_pass\n"
                         "focus/f/again\n"
                         "focus/g/d_internal_tests_loop_quick\n") == 0);
    free(text);
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_focus_module,
                                     all,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_internal_tests_loop_count(text, "\n") == 5u);
    free(text);

    return true;
}

#if D_TEST_SUITE_HAS_WATCH
#if defined(__linux__)
/**
 * @brief Waits until a file holds a piece of text so many times, or ten
 *        seconds have passed.
 *
 * @param[in] _path   the file.
 * @param[in] _piece  the text.
 * @param[in] _times  how many times.
 * @return `true` when it did.
 */
static bool
d_internal_tests_loop_wait_for(
    const char* _path,
    const char* _piece,
    size_t      _times
)
{
    // each look, 20 ms apart
    for (size_t look = 0; look < 500u; look++)
    {
        char* const  text  = d_tests_test_suite_read_file(_path);
        const size_t found = d_internal_tests_loop_count(text,
                                                         _piece);

        free(text);

        if (found >= _times)
        {
            return true;
        }

        d_sleep_ms(20u);
    }

    return false;
}
#endif  // __linux__
#endif  // D_TEST_SUITE_HAS_WATCH

/*
d_tests_test_suite_loop_watch
  A watch.
  Tests the following:
  - a run inside a test never watches: it returns, as a run with no watch
  - a program of its own (this one, on Linux), watching a directory that
    holds a file, its report and its state file: it runs and waits, its
    own files no change to it; the file changed, it runs again and waits
    again; the state file it was given is the one it keeps
*/
bool
d_tests_test_suite_loop_watch(void)
{
    static const char* const watched[] = { "--watch", NULL };
    int                      code      = -1;
    char*                    text      = NULL;

    // inside a test: the run ends as a run does
    text = d_internal_tests_loop_run(&dj_internal_tests_loop_wide_module,
                                     watched,
                                     &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(strstr(text, "watch:") == NULL);
    free(text);

#if D_TEST_SUITE_HAS_WATCH
#if defined(__linux__)
    {
        char  dir[512]     = {0};
        char  file[600]    = {0};
        char  console[600] = {0};
        char  state[600]   = {0};
        char  report[600]  = {0};
        char  flags[4][700];
        char* argv[8]      = {NULL};
        FILE* out          = NULL;

        // a directory of its own: the watched file, and the run's report
        // and state, which the watch passes over
        (void)d_tests_test_suite_path(dir,
                                      sizeof(dir),
                                      "dtest_watch_dir");
        (void)d_dir_remove_all(dir);
        D_TEST_REQUIRE(d_dir_create(dir,
                                    0700u) == 0);
        (void)snprintf(file, sizeof(file), "%s/watched.txt", dir);
        (void)snprintf(state, sizeof(state), "%s/watch.state", dir);
        (void)snprintf(report, sizeof(report), "%s/report.txt", dir);
        (void)d_tests_test_suite_path(console,
                                      sizeof(console),
                                      "dtest_watch_console.txt");
        (void)remove(console);
        out = fopen(file,
                    "wb");
        D_TEST_REQUIRE(out != NULL);
        (void)fputs("a\n",
                    out);
        (void)fclose(out);
        (void)snprintf(flags[0], sizeof(flags[0]), "--watch=%s", dir);
        (void)snprintf(flags[1], sizeof(flags[1]), "--state=%s", state);
        (void)snprintf(flags[2], sizeof(flags[2]), "--output=%s", report);
        (void)snprintf(flags[3], sizeof(flags[3]), "%s%s",
                       "--filter=test_suite/loop/",
                       "d_tests_test_suite_loop_flags");
        argv[0] = "c_test_suite_tests";
        argv[1] = flags[0];
        argv[2] = flags[1];
        argv[3] = flags[2];
        argv[4] = flags[3];
        argv[5] = "--watch-interval=20";
        argv[6] = "--jobs=1";
        argv[7] = NULL;

        // this program, watching the directory, its console kept
        const pid_t child = fork();

        D_TEST_REQUIRE(child >= 0);

        if (child == 0)
        {
            const int fd = open(console,
                                O_WRONLY | O_CREAT | O_TRUNC,
                                0600);

            if (fd >= 0)
            {
                (void)dup2(fd, 1);
                (void)dup2(fd, 2);
                (void)close(fd);
            }

            (void)execv("/proc/self/exe",
                        argv);
            _exit(127);
        }

        const bool waited  =
            d_internal_tests_loop_wait_for(console,
                                           "watch:   waiting for a change",
                                           1u);

        // the run's own files are no change: still waiting, ten looks on
        d_sleep_ms(200u);
        text = d_tests_test_suite_read_file(console);

        const bool still   = (d_internal_tests_loop_count(
                                  text,
                                  "the run starts again") == 0u);

        free(text);

        // the change: a line more
        out = fopen(file,
                    "ab");

        if (out)
        {
            (void)fputs("b\n",
                        out);
            (void)fclose(out);
        }

        const bool again   =
            d_internal_tests_loop_wait_for(console,
                                           "watch:   waiting for a change",
                                           2u);
        int        status  = 0;

        (void)kill(child,
                   SIGTERM);
        (void)waitpid(child,
                      &status,
                      0);
        text = d_tests_test_suite_read_file(console);
        D_TEST_EXPECT(waited);
        D_TEST_EXPECT(still);
        D_TEST_EXPECT(again);
        D_TEST_EXPECT(d_internal_tests_loop_count(
                          text,
                          "watch:   a change: the run starts again") == 1u);
        free(text);
        text = d_tests_test_suite_read_file(state);
        D_TEST_EXPECT( (text) &&
                       (strstr(text,
                               "test_suite/loop/d_tests_test_suite_loop_"
                               "flags") != NULL) );
        free(text);
        (void)d_dir_remove_all(dir);
        (void)remove(console);
    }
#endif  // __linux__
#endif  // D_TEST_SUITE_HAS_WATCH

    return true;
}

/*
d_tests_test_suite_loop_flags
  The developer loop's flags.
  Tests the following:
  - the defaults are the knobs'
  - --progress= dots and none; another word refused
  - --durations=N from 0 to 1000; 1001 and a word refused
  - --no-focus forbids focus, --focus allows it
  - --watch, --watch=PATHS, --no-watch; --watch= with nothing refused
  - --watch-run=CMD; --watch-interval=MS from 10 to 60000, 9 refused
*/
bool
d_tests_test_suite_loop_flags(void)
{
    struct dj_test_suite_options options;
    char*                        argv[2] = { "tests", NULL };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.progress == D_INTERNAL_TEST_SUITE_PROGRESS);
    D_TEST_EXPECT(options.durations ==
                  (size_t)D_INTERNAL_TEST_SUITE_DURATIONS);
    D_TEST_EXPECT(options.focus_fails ==
                  (D_INTERNAL_TEST_SUITE_FOCUS_FAILS != 0));
    D_TEST_EXPECT(options.watch == (D_INTERNAL_TEST_SUITE_WATCH != 0));
    D_TEST_EXPECT(options.watch_interval_ms ==
                  (unsigned long)D_INTERNAL_TEST_SUITE_WATCH_INTERVAL);
    options.stream = d_tests_test_suite_scratch();

    // a line of marks
    argv[1] = "--progress=dots";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.progress == D_TEST_SUITE_PROGRESS_DOTS);
    argv[1] = "--progress=none";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.progress == D_TEST_SUITE_PROGRESS_NONE);
    argv[1] = "--progress=bar";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    // the slowest
    argv[1] = "--durations=7";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.durations == 7u);
    argv[1] = "--durations=1000";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.durations == 1000u);
    argv[1] = "--durations=0";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.durations == 0u);
    argv[1] = "--durations=1001";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--durations=all";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    // focus
    argv[1] = "--no-focus";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.focus_fails);
    argv[1] = "--focus";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(!options.focus_fails);

    // a watch
    argv[1] = "--watch";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT( (options.watch) &&
                   (strcmp(options.watch_paths, "") == 0) );
    argv[1] = "--watch=src,inc";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT( (options.watch) &&
                   (strcmp(options.watch_paths, "src,inc") == 0) );
    argv[1] = "--watch=";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--no-watch";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(!options.watch);
    argv[1] = "--watch-run=make";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(strcmp(options.watch_run, "make") == 0);
    argv[1] = "--watch-interval=250";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.watch_interval_ms == 250u);
    argv[1] = "--watch-interval=10";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.watch_interval_ms == 10u);
    argv[1] = "--watch-interval=9";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--watch-interval=60001";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    if (options.stream)
    {
        (void)fclose(options.stream);
    }

    return true;
}
