/*******************************************************************************
* djinterp [test]                                     test_suite_tests_fixture.c
*
* test_suite.h's suite, section 23, and test_fixture.h: named fixtures. A
* fixture set up when first asked for in its scope and torn down as it ends,
* its value shared within the scope; the scopes of a test, a block, a module
* and the run; a fixture's setup asking for another; and the unresolved
* tests a failed setup, a missing name, a fixture that needs itself and one
* that asks for a narrower one make, as the options' hook_failure says.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_fixture.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, remove
#include <stdlib.h>  // free
#include <string.h>  // memset


// the fixtures
//------------------------------------------------------------------------------

// dj_internal_tests_fixture_ups
//   variable: each fixture's setups, then its teardowns.
static unsigned dj_internal_tests_fixture_ups[5]   = {0u};
static unsigned dj_internal_tests_fixture_downs[5] = {0u};

// a module's connection: its value an int
static bool
d_internal_tests_fixture_conn_up(
    void** _value,
    void*  _context
)
{
    static int conn = 0;

    (void)_context;
    dj_internal_tests_fixture_ups[0]++;
    conn    = 7;
    *_value = &conn;

    return true;
}

static void
d_internal_tests_fixture_conn_down(
    void* _value,
    void* _context
)
{
    (void)_value;
    (void)_context;
    dj_internal_tests_fixture_downs[0]++;

    return;
}

// a test's record, which asks for the connection
static bool
d_internal_tests_fixture_row_up(
    void** _value,
    void*  _context
)
{
    void* conn = NULL;

    dj_internal_tests_fixture_ups[1]++;

    // its connection, or no row
    if (!d_test_fixture_use("d_tests_fixture_conn",
                            &conn))
    {
        return false;
    }

    *_value = _context;

    return (*(const int*)conn == 7);
}

static void
d_internal_tests_fixture_row_down(
    void* _value,
    void* _context
)
{
    (void)_value;
    (void)_context;
    dj_internal_tests_fixture_downs[1]++;

    return;
}

// a block's broken service
static bool
d_internal_tests_fixture_broken_up(
    void** _value,
    void*  _context
)
{
    (void)_value;
    (void)_context;
    dj_internal_tests_fixture_ups[2]++;

    return false;
}

// a fixture that needs itself
static bool
d_internal_tests_fixture_loop_up(
    void** _value,
    void*  _context
)
{
    (void)_context;
    dj_internal_tests_fixture_ups[3]++;

    return d_test_fixture_use("d_tests_fixture_loop",
                              _value);
}

// a module fixture that asks for a test's
static bool
d_internal_tests_fixture_wide_up(
    void** _value,
    void*  _context
)
{
    (void)_context;
    dj_internal_tests_fixture_ups[4]++;

    return d_test_fixture_use("d_tests_fixture_row",
                              _value);
}

D_TEST_FIXTURE(d_tests_fixture_conn, D_TEST_FIXTURE_MODULE,
               d_internal_tests_fixture_conn_up,
               d_internal_tests_fixture_conn_down, NULL)
D_TEST_FIXTURE(d_tests_fixture_row, D_TEST_FIXTURE_TEST,
               d_internal_tests_fixture_row_up,
               d_internal_tests_fixture_row_down, (void*)"row")
D_TEST_FIXTURE(d_tests_fixture_broken, D_TEST_FIXTURE_BLOCK,
               d_internal_tests_fixture_broken_up, NULL, NULL)
D_TEST_FIXTURE(d_tests_fixture_loop, D_TEST_FIXTURE_TEST,
               d_internal_tests_fixture_loop_up, NULL, NULL)
D_TEST_FIXTURE(d_tests_fixture_wide, D_TEST_FIXTURE_MODULE,
               d_internal_tests_fixture_wide_up, NULL, NULL)

// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_fixture_seen
//   variable: what the inner tests found.
static const void* dj_internal_tests_fixture_seen[2] = {NULL, NULL};

static bool
d_internal_tests_fixture_first(void)
{
    D_TEST_USE(d_tests_fixture_row);
    dj_internal_tests_fixture_seen[0] =
        D_TEST_FIXTURE_VALUE(d_tests_fixture_row);
    D_TEST_EXPECT(dj_internal_tests_fixture_seen[0] != NULL);

    return true;
}

static bool
d_internal_tests_fixture_second(void)
{
    D_TEST_USE(d_tests_fixture_row);
    D_TEST_USE(d_tests_fixture_conn);
    dj_internal_tests_fixture_seen[1] =
        D_TEST_FIXTURE_VALUE(d_tests_fixture_conn);
    D_TEST_EXPECT(dj_internal_tests_fixture_ups[0] == 1u);

    return true;
}

static bool
d_internal_tests_fixture_broken_once(void)
{
    D_TEST_USE(d_tests_fixture_broken);
    D_TEST_EXPECT(false);

    return true;
}

static bool
d_internal_tests_fixture_broken_twice(void)
{
    D_TEST_USE(d_tests_fixture_broken);

    return true;
}

static bool
d_internal_tests_fixture_missing(void)
{
    D_TEST_USE(d_tests_fixture_nothing);

    return true;
}

static bool
d_internal_tests_fixture_itself(void)
{
    D_TEST_USE(d_tests_fixture_loop);

    return true;
}

static bool
d_internal_tests_fixture_narrower(void)
{
    D_TEST_USE(d_tests_fixture_wide);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_fixture_rows[] =
{
    D_TEST_CASE(d_internal_tests_fixture_first, "a test fixture"),
    D_TEST_CASE(d_internal_tests_fixture_second, "it again, a module's too"),
    D_TEST_CASE(d_internal_tests_fixture_broken_once, "a failed setup"),
    D_TEST_CASE(d_internal_tests_fixture_broken_twice, "it again, not rerun"),
    D_TEST_CASE(d_internal_tests_fixture_missing, "no such fixture"),
    D_TEST_CASE(d_internal_tests_fixture_itself, "a fixture needs itself"),
    D_TEST_CASE(d_internal_tests_fixture_narrower, "a narrower fixture")
};

static const struct dj_test_block_spec
dj_internal_tests_fixture_blocks[] =
{
    { "uses", "tests that ask", dj_internal_tests_fixture_rows, 7u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_fixture_module =
{
    "fixtured", "the inner module", dj_internal_tests_fixture_blocks, 1u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_fixture_modules[] = { &dj_internal_tests_fixture_module };

/**
 * @brief Runs the inner module, a hook's failure as given, the report to a
 *        scratch file, and gives back what it wrote.
 *
 * @param[in]  _hook  the --hook-failure flag.
 * @param[out] _code  receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_fixture_run(
    const char* _hook,
    int*        _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[6]     = {NULL};

    (void)snprintf(path,
                   sizeof(path),
                   "%s/dtest_fixture.txt",
#if defined(D_TEST_OUTPUT_DIR)
                   D_TEST_OUTPUT_DIR
#else
                   "."
#endif  // D_TEST_OUTPUT_DIR
                   );
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[0] = "tests";
    argv[1] = output;
    argv[2] = "--color=never";
    argv[3] = "--no-table";
    argv[4] = (char*)_hook;
    memset(dj_internal_tests_fixture_ups,
           0,
           sizeof(dj_internal_tests_fixture_ups));
    memset(dj_internal_tests_fixture_downs,
           0,
           sizeof(dj_internal_tests_fixture_downs));
    *_code = d_test_run_modules(5,
                                argv,
                                "fixtured",
                                dj_internal_tests_fixture_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_fixture_scopes
  Fixtures in their scopes.
  Tests the following:
  - a test fixture is set up for each test that asks, and torn down as it
    ends; a module's, once in its module, shared, and torn down as it ends
  - a fixture's setup asks for another of a wider scope
  - a fixture is found by name, and is entered once; another of its name is
    refused, as is one of no name or no scope
*/
bool
d_tests_test_suite_fixture_scopes(void)
{
    struct dj_test_fixture twin  = { "d_tests_fixture_row",
                                     D_TEST_FIXTURE_TEST, NULL, NULL, NULL,
                                     NULL, NULL, NULL, 0, false };
    struct dj_test_fixture bad   = { "", D_TEST_FIXTURE_TEST, NULL, NULL,
                                     NULL, NULL, NULL, NULL, 0, false };
    struct dj_test_fixture wild  = { "d_tests_fixture_wild", 9, NULL, NULL,
                                     NULL, NULL, NULL, NULL, 0, false };
    int                    code  = 0;
    char* const            report = d_internal_tests_fixture_run(
                                        "--hook-failure=skip",
                                        &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT( (dj_internal_tests_fixture_ups[1] == 2u) &&
                   (dj_internal_tests_fixture_downs[1] == 2u) );
    D_TEST_EXPECT( (dj_internal_tests_fixture_ups[0] == 1u) &&
                   (dj_internal_tests_fixture_downs[0] == 1u) );
    D_TEST_EXPECT(dj_internal_tests_fixture_seen[0] != NULL);
    D_TEST_EXPECT(*(const int*)dj_internal_tests_fixture_seen[1] == 7);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] d_internal_tests_"
                                              "fixture_second"));
    free(report);

    D_TEST_EXPECT(d_test_fixture_find("d_tests_fixture_conn") ==
                  &d_tests_fixture_conn_fixture);
    D_TEST_EXPECT(d_test_fixture_find("d_tests_fixture_nothing") == NULL);
    D_TEST_EXPECT(d_test_fixture_add(&d_tests_fixture_conn_fixture));
    D_TEST_EXPECT(!d_test_fixture_add(&twin));
    D_TEST_EXPECT(!d_test_fixture_add(&bad));
    D_TEST_EXPECT(!d_test_fixture_add(&wild));
    D_TEST_EXPECT(!d_test_fixture_add(NULL));
    D_TEST_EXPECT(d_test_fixture_value("d_tests_fixture_conn") == NULL);

    return true;
}

/*
d_tests_test_suite_fixture_unresolved
  Unresolved tests.
  Tests the following:
  - a failed setup makes its test UNRESOLVED, skipped, its reason the
    fixture's; a later test of its scope finds the failure without a second
    setup
  - so does a name no fixture has, a fixture that needs itself, and one
    whose setup asks for a narrower fixture
  - the summary counts them apart; with --hook-failure=fail they fail
*/
bool
d_tests_test_suite_fixture_unresolved(void)
{
    int   code   = 0;
    char* report = d_internal_tests_fixture_run("--hook-failure=skip",
                                                &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(dj_internal_tests_fixture_ups[2] == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[UNRESOLVED] d_internal_tests_fixture_broken_once: "
                      "unresolved: fixture d_tests_fixture_broken's setup "
                      "failed"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[UNRESOLVED] d_internal_tests_fixture_broken_twice"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "unresolved: no fixture named d_tests_fixture_nothing"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "unresolved: fixture d_tests_fixture_loop needs "
                      "itself"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "unresolved: the module fixture d_tests_fixture_wide "
                      "cannot use the test fixture d_tests_fixture_row"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "; 5 unresolved"));
    free(report);

    report = d_internal_tests_fixture_run("--hook-failure=fail",
                                          &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[FAIL] d_internal_tests_fixture_broken_once"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "; 5 unresolved"));
    free(report);

    return true;
}
