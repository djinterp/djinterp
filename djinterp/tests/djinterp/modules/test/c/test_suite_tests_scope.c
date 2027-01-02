/*******************************************************************************
* djinterp [test]                                       test_suite_tests_scope.c
*
* test_suite.h's suite, section 9: a test's scope (test_scope.h). A test's
* own temporary directory, environment variables, working directory and
* cleanups, each undone as the test ends, run in inner suites; a setup's,
* undone as the run ends; and a directory kept as the run asks.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_scope.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <errno.h>   // ENOENT
#include <stdio.h>   // FILE, fopen, fputs, fclose, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup, d_setenv
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_get_current
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_dir_exists


// what the inner tests saw, for the outer tests to read
//------------------------------------------------------------------------------

// dj_internal_tests_test_suite_scope_seen
//   variable: the directories the inner tests were given, the working
// directory one moved to, and the order its cleanups ran in.
static struct
{
    char first[1200];   // the first test's directory
    char second[1200];  // the second's
    char moved[1200];   // where the moving test was moved to
    char order[8];      // its cleanups, in the order they ran
    int  env_x;         // 1 when the inner test saw X as it set it
    int  in_setup;      // 1 when a test saw the setup's variable
} dj_internal_tests_test_suite_scope_seen;

/**
 * @brief Whether an environment variable has a value, and, if `_value` is
 *        not `NULL`, whether it is that value.
 *
 * @param[in] _name   the variable.
 * @param[in] _value  the value it should have; `NULL` asks for unset.
 * @return `true` when it is as asked.
 */
static bool
d_internal_tests_test_suite_scope_env_is(
    const char* _name,
    const char* _value
)
{
    char*      value = NULL;
    const int  read  = d_getenv_dup(_name,
                                    &value);
    const bool same  = (_value) ? ( (read == 0) &&
                                    (strcmp(value,
                                            _value) == 0) )
                                : (read == ENOENT);

    free(value);

    return same;
}

/**
 * @brief Writes a small file in a directory.
 *
 * @param[in] _dir  the directory.
 * @return `true` when it was written.
 */
static bool
d_internal_tests_test_suite_scope_touch(
    const char* _dir
)
{
    char  path[1300] = {0};
    FILE* file       = NULL;

    (void)snprintf(path,
                   sizeof(path),
                   "%s/inside.txt",
                   _dir);

    // Microsoft's runtime is given fopen_s, as it deprecates fopen
#if D_ENV_COMPILER_MSVC_FAMILY
    if (fopen_s(&file,
                path,
                "wb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(path,
                 "wb");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

    // a file that could not be opened
    if (!file)
    {
        return false;
    }

    const bool wrote = (fputs("x",
                              file) >= 0);

    return ( (fclose(file) == 0) &&
             (wrote) );
}

// the inner tests
//------------------------------------------------------------------------------

static bool
d_internal_tests_test_suite_scope_dir_one(void)
{
    const char* const dir   = d_test_temp_dir();
    const char* const again = d_test_temp_dir();

    D_TEST_REQUIRE(dir != NULL);
    D_TEST_REQUIRE(dir == again);
    D_TEST_REQUIRE(d_dir_exists(dir));
    D_TEST_REQUIRE(d_internal_tests_test_suite_scope_touch(dir));
    (void)snprintf(dj_internal_tests_test_suite_scope_seen.first,
                   sizeof(dj_internal_tests_test_suite_scope_seen.first),
                   "%s",
                   dir);

    return true;
}

static bool
d_internal_tests_test_suite_scope_dir_two(void)
{
    const char* const dir = d_test_temp_dir();

    D_TEST_REQUIRE(dir != NULL);
    (void)snprintf(dj_internal_tests_test_suite_scope_seen.second,
                   sizeof(dj_internal_tests_test_suite_scope_seen.second),
                   "%s",
                   dir);

    return true;
}

static bool
d_internal_tests_test_suite_scope_dir_fails(void)
{
    const char* const dir = d_test_temp_dir();

    D_TEST_REQUIRE(dir != NULL);
    (void)snprintf(dj_internal_tests_test_suite_scope_seen.first,
                   sizeof(dj_internal_tests_test_suite_scope_seen.first),
                   "%s",
                   dir);
    D_TEST_EXPECT(1 + 1 == 3);

    return true;
}

static bool
d_internal_tests_test_suite_scope_env(void)
{
    D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_X",
                                 "set"));
    D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_Y",
                                 "changed"));
    D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_Z",
                                 NULL));
    dj_internal_tests_test_suite_scope_seen.env_x =
        ( (d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_X",
                                                    "set")) &&
          (d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_Z",
                                                    NULL)) ) ? 1 : 0;

    return true;
}

static void
d_internal_tests_test_suite_scope_mark(
    void* _context
)
{
    const size_t length =
        strlen(dj_internal_tests_test_suite_scope_seen.order);

    // one mark a cleanup, in the order they ran
    if (length + 1u < sizeof(dj_internal_tests_test_suite_scope_seen.order))
    {
        dj_internal_tests_test_suite_scope_seen.order[length] =
            *(const char*)_context;
    }

    return;
}

static bool
d_internal_tests_test_suite_scope_moves(void)
{
    static const char a = 'a';
    static const char b = 'b';
    static const char c = 'c';

    const char* const dir = d_test_temp_dir();

    D_TEST_REQUIRE(dir != NULL);
    D_TEST_REQUIRE(d_test_defer(d_internal_tests_test_suite_scope_mark,
                                (void*)&a));
    D_TEST_REQUIRE(d_test_chdir(dir));
    D_TEST_REQUIRE(d_test_defer(d_internal_tests_test_suite_scope_mark,
                                (void*)&b));
    D_TEST_REQUIRE(d_test_defer(d_internal_tests_test_suite_scope_mark,
                                (void*)&c));
    D_TEST_REQUIRE(!d_test_defer(NULL,
                                 NULL));
    D_TEST_REQUIRE(d_dir_get_current(
                       dj_internal_tests_test_suite_scope_seen.moved,
                       sizeof(dj_internal_tests_test_suite_scope_seen.moved))
                   != NULL);

    return true;
}

static bool
d_internal_tests_test_suite_scope_setup(void)
{
    return d_test_setenv("DTEST_SCOPE_SETUP",
                         "on");
}

static bool
d_internal_tests_test_suite_scope_sees(void)
{
    dj_internal_tests_test_suite_scope_seen.in_setup +=
        (d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_SETUP",
                                                  "on")) ? 1 : 0;
    D_TEST_REQUIRE(true);

    return true;
}

/**
 * @brief Runs rows as a module in a quiet inner suite, with a keep_temp and
 *        a block setup of the caller's.
 *
 * @param[in]  _rows     the rows.
 * @param[in]  _count    how many.
 * @param[in]  _keep     D_TEST_SUITE_KEEP_TEMP_*.
 * @param[in]  _setup    the block's setup; may be `NULL`.
 * @param[out] _summary  the counts.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_test_suite_scope_run(
    const struct dj_test_case_spec* _rows,
    size_t                          _count,
    int                             _keep,
    fn_test_hook                    _setup,
    struct dj_test_summary*         _summary
)
{
    struct dj_test_block_spec    block   = {0};
    struct dj_test_module_spec   module  = {0};
    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    int                          code    = 0;

    block.name        = "scope_block";
    block.descriptor  = "the inner block";
    block.tests       = _rows;
    block.count       = _count;
    block.setup       = _setup;
    module.name       = "scope";
    module.descriptor = "the inner module";
    module.blocks     = &block;
    module.count      = 1;

    struct dj_test_suite* const suite =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    // no suite
    if (!suite)
    {
        return NULL;
    }

    d_test_suite_options_init(&options);
    options.stream    = stream;
    options.keep_temp = _keep;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_add_module(suite,
                                  &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     &code,
                                     _summary);
}

// the rows
static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_dirs[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_scope_dir_one,
                "a directory of its own"),
    D_TEST_CASE(d_internal_tests_test_suite_scope_dir_two,
                "another")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_keep[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_scope_dir_fails,
                "a failing test's directory"),
    D_TEST_CASE(d_internal_tests_test_suite_scope_dir_two,
                "a passing test's")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_envs[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_scope_env,
                "variables set and removed")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_cwd[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_scope_moves,
                "a move and three cleanups")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_scope_two[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_scope_sees,
                "the setup's variable, first"),
    D_TEST_CASE(d_internal_tests_test_suite_scope_sees,
                "and second")
};

/*
d_tests_test_suite_scope_dirs
  A test's own temporary directory.
  Tests the following:
  - a test is given one, made empty, the same at each call; another test's
    differs
  - as the run ends, neither is there, nor what was written in one
*/
bool
d_tests_test_suite_scope_dirs(void)
{
    struct dj_test_summary summary = {0};

    memset(&dj_internal_tests_test_suite_scope_seen,
           0,
           sizeof(dj_internal_tests_test_suite_scope_seen));

    char* const report = d_internal_tests_test_suite_scope_run(
                             dj_internal_tests_test_suite_scope_dirs,
                             2,
                             D_TEST_SUITE_KEEP_TEMP_NEVER,
                             NULL,
                             &summary);

    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(dj_internal_tests_test_suite_scope_seen.first[0] != '\0');
    D_TEST_EXPECT(strcmp(dj_internal_tests_test_suite_scope_seen.first,
                         dj_internal_tests_test_suite_scope_seen.second) != 0);
    D_TEST_EXPECT(!d_dir_exists(dj_internal_tests_test_suite_scope_seen.first));
    D_TEST_EXPECT(
        !d_dir_exists(dj_internal_tests_test_suite_scope_seen.second));

    return true;
}

/*
d_tests_test_suite_scope_keep
  A directory kept as the run asks.
  Tests the following:
  - failed keeps the failing test's directory, named in a note, and removes
    the passing test's
  - always keeps both
  - never, the default, keeps neither
*/
bool
d_tests_test_suite_scope_keep(void)
{
    struct dj_test_summary summary = {0};

    memset(&dj_internal_tests_test_suite_scope_seen,
           0,
           sizeof(dj_internal_tests_test_suite_scope_seen));

    char* report = d_internal_tests_test_suite_scope_run(
                       dj_internal_tests_test_suite_scope_keep,
                       2,
                       D_TEST_SUITE_KEEP_TEMP_FAILED,
                       NULL,
                       &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "kept its temporary directory: "));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      dj_internal_tests_test_suite_scope_seen.first));
    free(report);
    D_TEST_EXPECT(d_dir_exists(dj_internal_tests_test_suite_scope_seen.first));
    D_TEST_EXPECT(
        !d_dir_exists(dj_internal_tests_test_suite_scope_seen.second));

    // a kept directory is the reader's to remove; the run's directory it is
    // in goes when the run ends and nothing kept is left in it
    D_TEST_EXPECT(
        d_dir_remove_all(dj_internal_tests_test_suite_scope_seen.first) == 0);

    report = d_internal_tests_test_suite_scope_run(
                 dj_internal_tests_test_suite_scope_keep,
                 2,
                 D_TEST_SUITE_KEEP_TEMP_ALWAYS,
                 NULL,
                 &summary);
    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_EXPECT(d_dir_exists(dj_internal_tests_test_suite_scope_seen.first));
    D_TEST_EXPECT(d_dir_exists(dj_internal_tests_test_suite_scope_seen.second));
    D_TEST_EXPECT(
        d_dir_remove_all(dj_internal_tests_test_suite_scope_seen.first) == 0);
    D_TEST_EXPECT(
        d_dir_remove_all(dj_internal_tests_test_suite_scope_seen.second) == 0);

    report = d_internal_tests_test_suite_scope_run(
                 dj_internal_tests_test_suite_scope_keep,
                 2,
                 D_TEST_SUITE_KEEP_TEMP_NEVER,
                 NULL,
                 &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "kept its temporary"));
    free(report);
    D_TEST_EXPECT(!d_dir_exists(dj_internal_tests_test_suite_scope_seen.first));

    return true;
}

/*
d_tests_test_suite_scope_env
  Environment variables, for a test's length.
  Tests the following:
  - in the test, one unset before is set, one set before is changed, and
    one set before is removed
  - after it, the first is unset again, and the others have their values
    again
*/
bool
d_tests_test_suite_scope_env(void)
{
    struct dj_test_summary summary = {0};

    D_TEST_REQUIRE(d_unsetenv("DTEST_SCOPE_X") == 0);
    D_TEST_REQUIRE(d_setenv("DTEST_SCOPE_Y",
                            "before") == 0);
    D_TEST_REQUIRE(d_setenv("DTEST_SCOPE_Z",
                            "there") == 0);
    dj_internal_tests_test_suite_scope_seen.env_x = 0;

    char* const report = d_internal_tests_test_suite_scope_run(
                             dj_internal_tests_test_suite_scope_envs,
                             1,
                             D_TEST_SUITE_KEEP_TEMP_NEVER,
                             NULL,
                             &summary);

    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(dj_internal_tests_test_suite_scope_seen.env_x == 1);
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_X",
                                                           NULL));
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_Y",
                                                           "before"));
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_Z",
                                                           "there"));
    (void)d_unsetenv("DTEST_SCOPE_Y");
    (void)d_unsetenv("DTEST_SCOPE_Z");

    return true;
}

/*
d_tests_test_suite_scope_unwind
  What a test's child process does before it ends: the changes made after a
count are undone, the last first, and the scope stays open.
  Tests the following:
  - a variable set, one removed and a cleanup are three changes
  - unwinding to the count after the first undoes the cleanup, then the
    removal, and keeps the first
  - a count above what is held undoes nothing
  - the scope still closes, undoing the first, and the cleanup does not run
    again
*/
bool
d_tests_test_suite_scope_unwind(void)
{
    static const char mark = 'u';

    memset(&dj_internal_tests_test_suite_scope_seen,
           0,
           sizeof(dj_internal_tests_test_suite_scope_seen));
    D_TEST_REQUIRE(d_unsetenv("DTEST_SCOPE_U1") == 0);
    D_TEST_REQUIRE(d_setenv("DTEST_SCOPE_U2",
                            "kept") == 0);

    const size_t depth = d_test_scope_open();

    D_TEST_REQUIRE(depth != (size_t)-1);

    const size_t base = d_test_scope_changes();

    D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_U1",
                                 "set"));

    const size_t first = d_test_scope_changes();

    D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_U2",
                                 NULL));
    D_TEST_REQUIRE(d_test_defer(d_internal_tests_test_suite_scope_mark,
                                (void*)&mark));
    D_TEST_EXPECT(first == (base + 1u));
    D_TEST_EXPECT(d_test_scope_changes() == (base + 3u));

    // back to the first change: the cleanup ran, and U2 is back
    d_test_scope_unwind(first);
    D_TEST_EXPECT(d_test_scope_changes() == first);
    D_TEST_EXPECT(strcmp(dj_internal_tests_test_suite_scope_seen.order,
                         "u") == 0);
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_U2",
                                                           "kept"));
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_U1",
                                                           "set"));

    // more than is held: nothing
    d_test_scope_unwind(first + 5u);
    D_TEST_EXPECT(d_test_scope_changes() == first);
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_U1",
                                                           "set"));

    // the close undoes the rest
    (void)d_test_scope_close(depth,
                             false,
                             D_TEST_SUITE_KEEP_TEMP_NEVER);
    D_TEST_EXPECT(d_test_scope_changes() == base);
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_U1",
                                                           NULL));
    D_TEST_EXPECT(strcmp(dj_internal_tests_test_suite_scope_seen.order,
                         "u") == 0);
    (void)d_unsetenv("DTEST_SCOPE_U2");

    return true;
}

/*
d_tests_test_suite_scope_cwd
  The working directory and cleanups, for a test's length.
  Tests the following:
  - in the test, the working directory is the one it moved to
  - after it, the working directory is the one before
  - its cleanups ran the last first, and a NULL cleanup was refused
*/
bool
d_tests_test_suite_scope_cwd(void)
{
    struct dj_test_summary summary   = {0};
    char                   before[1200] = {0};
    char                   after[1200]  = {0};

    memset(&dj_internal_tests_test_suite_scope_seen,
           0,
           sizeof(dj_internal_tests_test_suite_scope_seen));
    D_TEST_REQUIRE(d_dir_get_current(before,
                                     sizeof(before)) != NULL);

    char* const report = d_internal_tests_test_suite_scope_run(
                             dj_internal_tests_test_suite_scope_cwd,
                             1,
                             D_TEST_SUITE_KEEP_TEMP_NEVER,
                             NULL,
                             &summary);

    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_REQUIRE(d_dir_get_current(after,
                                     sizeof(after)) != NULL);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(strcmp(before,
                         after) == 0);
    D_TEST_EXPECT(strcmp(dj_internal_tests_test_suite_scope_seen.moved,
                         before) != 0);
    D_TEST_EXPECT(strcmp(dj_internal_tests_test_suite_scope_seen.order,
                         "cba") == 0);

    return true;
}

/*
d_tests_test_suite_scope_setup
  What a setup changes lasts for the run.
  Tests the following:
  - both tests of a block whose setup set a variable see it
  - after the run, it is unset again
*/
bool
d_tests_test_suite_scope_setup(void)
{
    struct dj_test_summary summary = {0};

    D_TEST_REQUIRE(d_unsetenv("DTEST_SCOPE_SETUP") == 0);
    dj_internal_tests_test_suite_scope_seen.in_setup = 0;

    char* const report = d_internal_tests_test_suite_scope_run(
                             dj_internal_tests_test_suite_scope_two,
                             2,
                             D_TEST_SUITE_KEEP_TEMP_NEVER,
                             d_internal_tests_test_suite_scope_setup,
                             &summary);

    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(dj_internal_tests_test_suite_scope_seen.in_setup == 2);
    D_TEST_EXPECT(d_internal_tests_test_suite_scope_env_is("DTEST_SCOPE_SETUP",
                                                           NULL));

    return true;
}
