/*******************************************************************************
* djinterp [test]                                      test_suite_tests_memory.c
*
* test_suite.h's suite, section 13: what a run remembers between runs. The
* state file's text, read back and written again; a file that is not one,
* left alone; a rerun of last time's failures; those failures run first; the
* lines a run keeps for tests it did not end; the flags; and an imperative
* suite, which leaves out what a rerun does not take.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_memory.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // fopen, fopen_s, fputs, remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// D_TESTS_TEST_SUITE_MEM_DIR
//   constant: where the inner runs write their reports and state files.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_TEST_SUITE_MEM_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_MEM_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// the inner tests: each says it ran, in order; two fail when asked
//------------------------------------------------------------------------------

// dj_internal_tests_mem_ran
//   variable: the inner tests that ran, by number, in the order they ran.
static int dj_internal_tests_mem_ran[16];

// dj_internal_tests_mem_count
//   variable: how many have run.
static size_t dj_internal_tests_mem_count = 0u;

// dj_internal_tests_mem_fail
//   variable: whether a2 and b2 fail.
static bool dj_internal_tests_mem_fail = false;

// dj_internal_tests_mem_flaky
//   variable: how often a1 has run; it fails on its first run of a pair.
static size_t dj_internal_tests_mem_flaky = 0u;

// says that inner test _n ran, passing unless it is told to fail
static bool
d_internal_tests_mem_mark(
    int  _n,
    bool _fails
)
{
    if (dj_internal_tests_mem_count < 16u)
    {
        dj_internal_tests_mem_ran[dj_internal_tests_mem_count++] = _n;
    }

    D_TEST_EXPECT(!_fails);

    return true;
}

static bool
d_internal_tests_mem_a1(void)
{
    return d_internal_tests_mem_mark(1,
                                     false);
}

static bool
d_internal_tests_mem_a2(void)
{
    return d_internal_tests_mem_mark(2,
                                     dj_internal_tests_mem_fail);
}

static bool
d_internal_tests_mem_b1(void)
{
    return d_internal_tests_mem_mark(3,
                                     false);
}

static bool
d_internal_tests_mem_b2(void)
{
    return d_internal_tests_mem_mark(4,
                                     dj_internal_tests_mem_fail);
}

static bool
d_internal_tests_mem_flip(void)
{
    return d_internal_tests_mem_mark(5,
                                     ((dj_internal_tests_mem_flaky++ % 2u) ==
                                      0u));
}

static const struct dj_test_case_spec
dj_internal_tests_mem_a_rows[] =
{
    D_TEST_CASE(d_internal_tests_mem_a1, "passes"),
    D_TEST_CASE(d_internal_tests_mem_a2, "fails when asked")
};

static const struct dj_test_case_spec
dj_internal_tests_mem_b_rows[] =
{
    D_TEST_CASE(d_internal_tests_mem_b1, "passes"),
    D_TEST_CASE(d_internal_tests_mem_b2, "fails when asked")
};

static const struct dj_test_case_spec
dj_internal_tests_mem_flip_rows[] =
{
    D_TEST_CASE(d_internal_tests_mem_flip, "fails, then passes")
};

static const struct dj_test_block_spec
dj_internal_tests_mem_blocks[] =
{
    { "a", "block a", dj_internal_tests_mem_a_rows, 2u,
      NULL, NULL, NULL, NULL },
    { "b", "block b", dj_internal_tests_mem_b_rows, 2u,
      NULL, NULL, NULL, NULL }
};

static const struct dj_test_block_spec
dj_internal_tests_mem_flip_blocks[] =
{
    { "f", "block f", dj_internal_tests_mem_flip_rows, 1u,
      NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_mem_module =
{
    "mem", "the inner module", dj_internal_tests_mem_blocks, 2u, NULL, NULL
};

static const struct dj_test_module_spec
dj_internal_tests_mem_flip_module =
{
    "flip", "a flaky module", dj_internal_tests_mem_flip_blocks, 1u, NULL,
    NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_mem_modules[] = { &dj_internal_tests_mem_module };

static const struct dj_test_module_spec* const
dj_internal_tests_mem_flip_modules[] = { &dj_internal_tests_mem_flip_module };

// the inner tests' paths, as a state file names them
#define D_TESTS_MEM_A1 "mem/a/d_internal_tests_mem_a1"
#define D_TESTS_MEM_A2 "mem/a/d_internal_tests_mem_a2"
#define D_TESTS_MEM_B1 "mem/b/d_internal_tests_mem_b1"
#define D_TESTS_MEM_B2 "mem/b/d_internal_tests_mem_b2"

/**
 * @brief A file's path in the leaf's output directory.
 *
 * @param[out] _path  receives it.
 * @param[in]  _size  its room.
 * @param[in]  _name  the file's name.
 */
static void
d_internal_tests_mem_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    (void)snprintf(_path,
                   _size,
                   "%s/%s",
                   D_TESTS_TEST_SUITE_MEM_DIR,
                   _name);

    return;
}

/**
 * @brief Writes a file whole.
 *
 * @param[in] _path  the file.
 * @param[in] _text  what it holds.
 * @return `true` when written.
 */
static bool
d_internal_tests_mem_write(
    const char* _path,
    const char* _text
)
{
    FILE* file = NULL;

#if defined(_MSC_VER)
    // fopen_s answers with the reason; fopen is deprecated there (C4996)
    if (fopen_s(&file,
                _path,
                "wb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(_path,
                 "wb");
#endif  // _MSC_VER

    if (!file)
    {
        return false;
    }

    (void)fputs(_text,
                file);

    return (fclose(file) == 0);
}

/**
 * @brief Runs modules with a state file and flags, the report to a file in
 *        the leaf's output directory, and gives back what it wrote.
 *
 * @param[in]  _modules  the modules: one.
 * @param[in]  _state    the state file's path.
 * @param[in]  _flags    the flags, after --state; `NULL` last.
 * @param[out] _code     receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_mem_run(
    const struct dj_test_module_spec* const* _modules,
    const char*                              _state,
    const char* const*                       _flags,
    int*                                     _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char  state[600]  = {0};
    char* argv[12]    = {NULL};
    int   argc        = 0;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    (void)snprintf(state,
                   sizeof(state),
                   "--state=%s",
                   _state);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = state;

    // the caller's flags
    for (size_t i = 0; ( (_flags[i]) && (argc < 11) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    dj_internal_tests_mem_count = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "memory",
                                _modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/**
 * @brief Whether the inner tests ran in an order, and no others.
 *
 * @param[in] _order  the tests' numbers.
 * @param[in] _count  how many.
 * @return `true` when they did.
 */
static bool
d_internal_tests_mem_ran(
    const int* _order,
    size_t     _count
)
{
    bool same = (dj_internal_tests_mem_count == _count);

    for (size_t i = 0; ( (same) && (i < _count) ); i++)
    {
        same = (dj_internal_tests_mem_ran[i] == _order[i]);
    }

    return same;
}

/*
d_tests_test_suite_memory_file
  The state file, through its own functions.
  Tests the following:
  - a file that does not exist is a state with no test in it
  - a test's result and time are kept, and saving writes the first line,
    then a line a test, sorted by path, a backslash and a line feed escaped
  - read back, each line's result and time are as written, and the
    failures are counted; a failure under a path is found from the path, a
    module's, a block's or the test's, and not from a longer name
  - a failure given to a state stays; an untimed result keeps the time; a
    result that is not one is ignored; NULL is taken everywhere
*/
bool
d_tests_test_suite_memory_file(void)
{
    char                  path[512] = {0};
    double                ns        = -1.0;
    char*                 text      = NULL;
    struct dj_test_state* state     = NULL;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory.state");
    (void)remove(path);
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);
    D_TEST_EXPECT(d_test_state_failures(state) == 0u);
    D_TEST_EXPECT(d_test_state_last(state, "m/b/t", &ns) ==
                  D_TEST_STATE_NONE);
    D_TEST_EXPECT(ns == 0.0);

    d_test_state_record(state, "m/b/z", D_TEST_STATE_PASSED, 25.0);
    d_test_state_record(state, "m/b/a", D_TEST_STATE_FAILED, 1500.0);
    d_test_state_record(state, "m/c/s", D_TEST_STATE_SKIPPED, 0.0);
    d_test_state_record(state, "m/c/back\\slash\nline", D_TEST_STATE_PASSED,
                        7.0);
    d_test_state_record(state, "m/b/odd", 9, 1.0);
    d_test_state_record(state, "m/b/a", D_TEST_STATE_PASSED, 900.0);
    d_test_state_record(NULL, "x", D_TEST_STATE_PASSED, 1.0);
    d_test_state_record(state, NULL, D_TEST_STATE_PASSED, 1.0);
    D_TEST_EXPECT(d_test_state_failures(state) == 0u);
    D_TEST_EXPECT(d_test_state_save(state));
    d_test_state_free(state);

    text = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "djinterp-test-state 1\n"
                         "failed 900 m/b/a\n"
                         "passed 25 m/b/z\n"
                         "passed 7 m/c/back\\\\slash\\nline\n"
                         "skipped 0 m/c/s\n") == 0);
    free(text);

    // read back
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);
    D_TEST_EXPECT(d_test_state_failures(state) == 1u);
    D_TEST_EXPECT(d_test_state_last(state, "m/b/a", &ns) ==
                  D_TEST_STATE_FAILED);
    D_TEST_EXPECT(ns == 900.0);
    D_TEST_EXPECT(d_test_state_last(state, "m/c/back\\slash\nline", &ns) ==
                  D_TEST_STATE_PASSED);
    D_TEST_EXPECT(ns == 7.0);
    D_TEST_EXPECT(d_test_state_last(state, "m/c/s", NULL) ==
                  D_TEST_STATE_SKIPPED);
    D_TEST_EXPECT(d_test_state_failed_at(state, "m"));
    D_TEST_EXPECT(d_test_state_failed_at(state, "m/b"));
    D_TEST_EXPECT(d_test_state_failed_at(state, "m/b/a"));
    D_TEST_EXPECT(!d_test_state_failed_at(state, "m/c"));
    D_TEST_EXPECT(!d_test_state_failed_at(state, "m/b/z"));
    D_TEST_EXPECT(!d_test_state_failed_at(state, "m/b/"));
    D_TEST_EXPECT(!d_test_state_failed_at(state, "m/b/a/x"));
    D_TEST_EXPECT(!d_test_state_failed_at(state, "m/"));

    // a new result, the old one still read; untimed keeps the time
    d_test_state_record(state, "m/b/a", D_TEST_STATE_PASSED, 0.0);
    D_TEST_EXPECT(d_test_state_failed_at(state, "m/b/a"));
    D_TEST_EXPECT(d_test_state_save(state));
    d_test_state_free(state);
    text = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "\npassed 900 m/b/a\n"));
    free(text);
    (void)remove(path);

    // NULL everywhere
    D_TEST_EXPECT(d_test_state_load(NULL) == NULL);
    D_TEST_EXPECT(d_test_state_load("") == NULL);
    D_TEST_EXPECT(!d_test_state_save(NULL));
    D_TEST_EXPECT(d_test_state_failures(NULL) == 0u);
    D_TEST_EXPECT(!d_test_state_failed_at(NULL, "m"));
    D_TEST_EXPECT(d_test_state_last(NULL, "m", &ns) == D_TEST_STATE_NONE);
    D_TEST_EXPECT(d_test_state_listen(NULL, NULL) == D_TEST_VERDICT_PASS);
    d_test_state_free(NULL);

    return true;
}

/*
d_tests_test_suite_memory_refuses
  A file that is not a state file.
  Tests the following:
  - text that is not one, one a newer version wrote, a line with no path or
    a result that is not one, is not read
  - an empty file is a state with no test, and a CR before each LF is read
  - a run whose state file cannot be read runs no test, ends with an error,
    and leaves the file as it was
*/
bool
d_tests_test_suite_memory_refuses(void)
{
    static const char* const bad[]   = {
        "hello\n",
        "djinterp-test-state 2\n",
        "djinterp-test-state 1\npassed 3\n",
        "djinterp-test-state 1\npassed 3 \n",
        "djinterp-test-state 1\nwon 3 m/b/t\n",
        "djinterp-test-state 1\npassed x m/b/t\n" };
    static const char* const flags[] = { NULL };
    char                     path[512] = {0};
    int                      code      = -1;
    char*                    text      = NULL;
    struct dj_test_state*    state     = NULL;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory_bad.state");

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        D_TEST_REQUIRE(d_internal_tests_mem_write(path,
                                                  bad[i]));
        state = d_test_state_load(path);
        D_TEST_EXPECT(state == NULL);
        d_test_state_free(state);
    }

    D_TEST_REQUIRE(d_internal_tests_mem_write(path,
                                              ""));
    state = d_test_state_load(path);
    D_TEST_EXPECT( (state != NULL) &&
                   (d_test_state_failures(state) == 0u) );
    d_test_state_free(state);
    D_TEST_REQUIRE(d_internal_tests_mem_write(
                       path,
                       "djinterp-test-state 1\r\nfailed 4 m/b/t\r\n\r\n"));
    state = d_test_state_load(path);
    D_TEST_EXPECT( (state != NULL) &&
                   (d_test_state_failed_at(state, "m/b/t")) );
    d_test_state_free(state);

    // a run leaves a file it cannot read alone
    D_TEST_REQUIRE(d_internal_tests_mem_write(path,
                                              "my notes\n"));
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    flags,
                                    &code);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_ERROR);
    D_TEST_EXPECT(dj_internal_tests_mem_count == 0u);
    free(text);
    text = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT( (text != NULL) &&
                   (strcmp(text,
                           "my notes\n") == 0) );
    free(text);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_memory_rerun
  A rerun of last time's failures.
  Tests the following:
  - a run with a state file writes each test's result there
  - --rerun-failed runs only the tests that failed, says so before its first
    test, and passes when they now pass; the file then holds every test,
    the ones it did not run as they were
  - with no failure in the file, it runs every test, and says why
  - --list --rerun-failed names only the failures
*/
bool
d_tests_test_suite_memory_rerun(void)
{
    static const char* const none[]   = { NULL };
    static const char* const rerun[]  = { "--rerun-failed", NULL };
    static const char* const listed[] = { "--rerun-failed", "--list", NULL };
    static const int         failed[] = { 2, 4 };
    static const int         every[]  = { 1, 2, 3, 4 };
    char                     path[512] = {0};
    int                      code      = -1;
    char*                    text      = NULL;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory_rerun.state");
    (void)remove(path);
    dj_internal_tests_mem_fail = true;
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    none,
                                    &code);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_internal_tests_mem_ran(every, 4u));
    free(text);
    text = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "failed 0 " D_TESTS_MEM_A2));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "passed 0 " D_TESTS_MEM_B1));
    free(text);

    // the list a rerun would run
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    listed,
                                    &code);
    D_TEST_EXPECT( (text != NULL) &&
                   (strcmp(text,
                           D_TESTS_MEM_A2 "\n" D_TESTS_MEM_B2 "\n") == 0) );
    D_TEST_EXPECT(dj_internal_tests_mem_count == 0u);
    free(text);

    // the failures alone, now passing
    dj_internal_tests_mem_fail = false;
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    rerun,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_internal_tests_mem_ran(failed, 2u));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "rerunning the 2 tests that failed last time"));
    free(text);
    text = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT( (text != NULL) &&
                   (strcmp(text,
                           "djinterp-test-state 1\n"
                           "passed 0 " D_TESTS_MEM_A1 "\n"
                           "passed 0 " D_TESTS_MEM_A2 "\n"
                           "passed 0 " D_TESTS_MEM_B1 "\n"
                           "passed 0 " D_TESTS_MEM_B2 "\n") == 0) );
    free(text);

    // nothing failed: every test
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    rerun,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_internal_tests_mem_ran(every, 4u));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "no test failed last time"));
    free(text);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_memory_first
  Last time's failures run first.
  Tests the following:
  - --failed-first runs a block holding a failure before the rest, and the
    failure first within it, and says so before its first test
  - the others keep the run's order; --list --failed-first names the same
    order
  - --no-failed-first runs them as written; with no failure in the file
    the order is the run's own
*/
bool
d_tests_test_suite_memory_first(void)
{
    static const char* const first[]   = { "--failed-first", NULL };
    static const char* const listed[]  = { "--failed-first", "--list",
                                           NULL };
    static const char* const written[] = { "--failed-first",
                                           "--no-failed-first", NULL };
    static const int         b2_first[] = { 4, 3, 1, 2 };
    static const int         every[]    = { 1, 2, 3, 4 };
    char                     path[512]  = {0};
    int                      code       = -1;
    char*                    text       = NULL;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory_first.state");
    dj_internal_tests_mem_fail = false;
    D_TEST_REQUIRE(d_internal_tests_mem_write(
                       path,
                       "djinterp-test-state 1\n"
                       "passed 0 " D_TESTS_MEM_A1 "\n"
                       "failed 0 " D_TESTS_MEM_B2 "\n"));
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    listed,
                                    &code);
    D_TEST_EXPECT( (text != NULL) &&
                   (strcmp(text,
                           D_TESTS_MEM_B2 "\n" D_TESTS_MEM_B1 "\n"
                           D_TESTS_MEM_A1 "\n" D_TESTS_MEM_A2 "\n") == 0) );
    free(text);

    // the list changed nothing: the run takes the same order
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    first,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_internal_tests_mem_ran(b2_first, 4u));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "running first the 1 test that failed last time"));
    free(text);

    // b2 passed, so nothing is first now
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    first,
                                    &code);
    D_TEST_EXPECT(d_internal_tests_mem_ran(every, 4u));
    D_TEST_EXPECT( (text != NULL) &&
                   (!d_tests_test_suite_contains(text,
                                                 "running first")) );
    free(text);

    D_TEST_REQUIRE(d_internal_tests_mem_write(
                       path,
                       "djinterp-test-state 1\n"
                       "failed 0 " D_TESTS_MEM_B2 "\n"));
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    written,
                                    &code);
    D_TEST_EXPECT(d_internal_tests_mem_ran(every, 4u));
    free(text);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_memory_kept
  The lines a run keeps for tests it did not end.
  Tests the following:
  - a test the run stopped before keeps its line, failed as it was, and a
    test the filter leaves out keeps its line too
  - a test that failed in any run of a repeated run stays failed
  - a timed run writes each test's time
*/
bool
d_tests_test_suite_memory_kept(void)
{
    static const char* const stop[]   = { "--stop-on-failure", NULL };
    static const char* const filter[] = { "--filter=a1", NULL };
    static const char* const twice[]  = { "--repeat=2", "--timing", NULL };
    static const int         stopped[] = { 1, 2 };
    char                     path[512] = {0};
    int                      code      = -1;
    char*                    text      = NULL;
    double                   ns        = 0.0;
    struct dj_test_state*    state     = NULL;

    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory_kept.state");
    dj_internal_tests_mem_fail = true;
    D_TEST_REQUIRE(d_internal_tests_mem_write(
                       path,
                       "djinterp-test-state 1\n"
                       "failed 5 " D_TESTS_MEM_B1 "\n"));
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    stop,
                                    &code);
    D_TEST_EXPECT(d_internal_tests_mem_ran(stopped, 2u));
    free(text);
    text = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT( (text != NULL) &&
                   (strcmp(text,
                           "djinterp-test-state 1\n"
                           "passed 0 " D_TESTS_MEM_A1 "\n"
                           "failed 0 " D_TESTS_MEM_A2 "\n"
                           "failed 5 " D_TESTS_MEM_B1 "\n") == 0) );
    free(text);

    dj_internal_tests_mem_fail = false;
    text = d_internal_tests_mem_run(dj_internal_tests_mem_modules,
                                    path,
                                    filter,
                                    &code);
    free(text);
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);
    D_TEST_EXPECT(d_test_state_last(state, D_TESTS_MEM_A2, NULL) ==
                  D_TEST_STATE_FAILED);
    D_TEST_EXPECT(d_test_state_last(state, D_TESTS_MEM_B1, &ns) ==
                  D_TEST_STATE_FAILED);
    D_TEST_EXPECT(ns == 5.0);
    d_test_state_free(state);
    (void)remove(path);

    // a failure in the first run of two holds
    dj_internal_tests_mem_flaky = 0u;
    text = d_internal_tests_mem_run(dj_internal_tests_mem_flip_modules,
                                    path,
                                    twice,
                                    &code);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_mem_count == 2u);
    free(text);
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);
    D_TEST_EXPECT(d_test_state_last(state, "flip/f/d_internal_tests_mem_flip",
                                    &ns) == D_TEST_STATE_FAILED);
    D_TEST_EXPECT(ns > 0.0);
    d_test_state_free(state);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_memory_flags
  The flags and their knob.
  Tests the following:
  - state and rerun_failed start off; failed_first starts from
    D_CFG_TEST_FAILED_FIRST, off in a build that sets none
  - --state=PATH, --rerun-failed and --failed-first set them, and their
    --no- forms turn them off
  - --state with no path, or with "-", is refused
*/
bool
d_tests_test_suite_memory_flags(void)
{
    struct dj_test_suite_options options = {0};
    FILE* const                  stream  = d_tests_test_suite_scratch();
    char*                        on[4]   = { "tests", "--state=x.state",
                                             "--rerun-failed",
                                             "--failed-first" };
    char*                        off[3]  = { "tests", "--no-rerun-failed",
                                             "--no-failed-first" };
    static const char* const     bad[]   = { "--state=", "--state=-" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.state == NULL);
    D_TEST_EXPECT(!options.rerun_failed);
    D_TEST_EXPECT(options.failed_first ==
                  (D_INTERNAL_TEST_SUITE_FAILED_FIRST != 0));
#if (D_CFG_TEST_FAILED_FIRST == 0)
    D_TEST_EXPECT(!options.failed_first);
#endif

    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             4,
                                             on) == 0);
    D_TEST_EXPECT( (options.state != NULL) &&
                   (strcmp(options.state,
                           "x.state") == 0) );
    D_TEST_EXPECT(options.rerun_failed);
    D_TEST_EXPECT(options.failed_first);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             3,
                                             off) == 0);
    D_TEST_EXPECT(!options.rerun_failed);
    D_TEST_EXPECT(!options.failed_first);

    // each refused, the usage to the scratch stream
    options.stream = stream;

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        char* argv[2] = { "tests", (char*)bad[i] };

        options.state = NULL;
        D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                                 2,
                                                 argv) == -1);
        D_TEST_EXPECT(options.state == NULL);
    }

    if (stream)
    {
        fclose(stream);
    }

    return true;
}

/*
d_tests_test_suite_memory_imperative
  An imperative suite with a state bound by hand.
  Tests the following:
  - a suite binds one state; a second, or NULL, is refused
  - with rerun_failed, a test the state does not say failed is left out, as
    a filter leaves one out, and the one that failed runs
  - the suite keeps the results it ends in the state, which the caller
    saves, an untimed one with the time it had; a test it left out keeps
    its line
*/
bool
d_tests_test_suite_memory_imperative(void)
{
    char                         path[512] = {0};
    int                          code      = -1;
    char*                        report    = NULL;
    struct dj_test_suite_options options   = {0};
    struct dj_test_state*        state     = NULL;
    struct dj_test_suite* const  suite     = d_test_suite_new();

    D_TEST_REQUIRE(suite != NULL);
    d_internal_tests_mem_path(path,
                              sizeof(path),
                              "dtest_memory_imp.state");
    D_TEST_REQUIRE(d_internal_tests_mem_write(path,
                                              "djinterp-test-state 1\n"
                                              "passed 3 imp/blk/good\n"
                                              "failed 4 imp/blk/bad\n"));
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);
    d_test_suite_options_init(&options);
    options.show         = D_TEST_SUITE_SHOW_TESTS;
    options.stream       = d_tests_test_suite_scratch();
    options.rerun_failed = true;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_EXPECT(!d_test_suite_remember(suite, NULL));
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT(d_test_suite_remember(suite, state));
    D_TEST_EXPECT(!d_test_suite_remember(suite, state));
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_REQUIRE(d_test_suite_module(suite, "imp"));
    D_TEST_REQUIRE(d_test_suite_block(suite, "blk"));
    D_TEST_REQUIRE(d_test_suite_test(suite, "good"));
    (void)D_TEST_CHECK(suite, false);
    D_TEST_REQUIRE(d_test_suite_test(suite, "bad"));
    (void)D_TEST_CHECK(suite, true);
    report = d_tests_test_suite_report(suite,
                                       options.stream,
                                       &code,
                                       NULL);
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report, "bad"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report, "good"));
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    free(report);

    D_TEST_EXPECT(d_test_state_save(state));
    d_test_state_free(state);
    report = d_tests_test_suite_read_file(path);
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT( (report != NULL) &&
                   (strcmp(report,
                           "djinterp-test-state 1\n"
                           "passed 4 imp/blk/bad\n"
                           "passed 3 imp/blk/good\n") == 0) );
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    free(report);
    (void)remove(path);

    return true;
}
