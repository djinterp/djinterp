/*******************************************************************************
* djinterp [test]                                        test_suite_tests_each.c
*
* test_suite.h's suite, section 18, and test_each.h: tests that take their
* cases from a table. The sources (a table, a named table, a range, a
* product), each case a test of its own or every case in one test, and a
* loop inside a test, its checks labelled.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_each.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, remove
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the sources
//------------------------------------------------------------------------------

// dj_internal_tests_each_pair
//   struct: a case of the inner tests' table.
struct dj_internal_tests_each_pair
{
    int a;
    int b;
    int sum;
};

static const struct dj_internal_tests_each_pair
dj_internal_tests_each_pairs[] =
{
    { 1, 2, 3 },
    { 2, 2, 4 },
    { -1, 1, 1 }
};

static const char* const dj_internal_tests_each_words[] = { "a", "b" };

/**
 * @brief Names a word's case by the word.
 */
static int
d_internal_tests_each_word_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
)
{
    (void)_source;
    (void)_index;

    return snprintf(_buffer,
                    _size,
                    "%s",
                    *(const char* const*)_case);
}

D_TEST_TABLE(dj_internal_tests_each_adds, dj_internal_tests_each_pairs);
D_TEST_TABLE_NAMED(dj_internal_tests_each_named,
                   dj_internal_tests_each_words,
                   d_internal_tests_each_word_name);
D_TEST_RANGE(dj_internal_tests_each_down, 4, -4, -4);
D_TEST_RANGE(dj_internal_tests_each_none, 1, 0, 1);

static const struct dj_test_each* const
dj_internal_tests_each_parts[] =
{
    &dj_internal_tests_each_down,
    &dj_internal_tests_each_named
};

D_TEST_PRODUCT(dj_internal_tests_each_pairs_of, dj_internal_tests_each_parts);

// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_each_seen
//   variable: the cases the inner tests ran, a bit each.
static unsigned dj_internal_tests_each_seen = 0u;

// adds each pair; the third case's sum is wrong
static bool
d_internal_tests_each_add(void)
{
    const struct dj_internal_tests_each_pair* const pair =
        D_TEST_PARAM(struct dj_internal_tests_each_pair);

    dj_internal_tests_each_seen |= (1u << d_test_param_index());
    D_TEST_EXPECT(pair->a + pair->b == pair->sum);

    return true;
}

// returns false for its second case, with no check of its own
static bool
d_internal_tests_each_quiet(void)
{
    return (d_test_param_index() != 1u);
}

// never run: a table with no case
static bool
d_internal_tests_each_empty(void)
{
    D_TEST_EXPECT(false);

    return true;
}

static const struct dj_test_case_spec dj_internal_tests_each_rows[] =
{
    D_TEST_CASE_EACH(d_internal_tests_each_add,
                     "adds each pair",
                     dj_internal_tests_each_adds),
    D_TEST_CASE_EACH(d_internal_tests_each_quiet,
                     "quiet but for one",
                     dj_internal_tests_each_named),
    D_TEST_CASE_EACH(d_internal_tests_each_empty,
                     "no cases",
                     dj_internal_tests_each_none)
};

static const struct dj_test_block_spec dj_internal_tests_each_blocks[] =
{
    { "cases", "rows with tables", dj_internal_tests_each_rows, 3u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec dj_internal_tests_each_module =
{
    "tabled", "the inner module", dj_internal_tests_each_blocks, 1u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_each_modules[] = { &dj_internal_tests_each_module };

/**
 * @brief Runs the inner module with flags, the report to a scratch file,
 *        and gives back what it wrote.
 *
 * @param[in]  _flags  the flags; `NULL` last.
 * @param[out] _code   receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_each_run(
    const char* const* _flags,
    int*               _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[12]    = {NULL};
    int   argc        = 0;

    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
#if defined(D_TEST_OUTPUT_DIR)
                   D_TEST_OUTPUT_DIR,
#else
                   ".",
#endif  // D_TEST_OUTPUT_DIR
                   "dtest_each.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--no-table";

    for (size_t i = 0; ( (_flags[i]) && (argc < 11) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    dj_internal_tests_each_seen = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "each",
                                dj_internal_tests_each_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_each_sources
  The sources and their cases.
  Tests the following:
  - a table counts its elements, gives each in place, and names it by its
    index; a named table by its function
  - a range counts its values from first to last by its step, either way,
    and a step that leads away has none
  - a product counts its parts' counts multiplied, gives a case's parts,
    the last part changing fastest, and names it by its parts' names
  - outside a case, the case is NULL, its index 0 and its name ""
*/
bool
d_tests_test_suite_each_sources(void)
{
    struct dj_test_each_cursor cursor = d_test_each_cursor(
                                            &dj_internal_tests_each_pairs_of,
                                            false);
    char                       name[D_TEST_EACH_NAME_MAX] = {0};

    D_TEST_EXPECT(d_test_each_count(&dj_internal_tests_each_adds) == 3u);
    D_TEST_EXPECT(d_test_each_at(&dj_internal_tests_each_adds,
                                 1u,
                                 NULL,
                                 0u) ==
                  &dj_internal_tests_each_pairs[1]);
    D_TEST_EXPECT(d_test_each_at(&dj_internal_tests_each_adds,
                                 3u,
                                 NULL,
                                 0u) == NULL);
    (void)d_test_each_case_name(&dj_internal_tests_each_adds,
                                &dj_internal_tests_each_pairs[2],
                                2u,
                                name,
                                sizeof(name));
    D_TEST_EXPECT(strcmp(name, "2") == 0);
    (void)d_test_each_case_name(&dj_internal_tests_each_named,
                                &dj_internal_tests_each_words[1],
                                1u,
                                name,
                                sizeof(name));
    D_TEST_EXPECT(strcmp(name, "b") == 0);
    D_TEST_EXPECT(d_test_each_count(&dj_internal_tests_each_down) == 3u);
    D_TEST_EXPECT(d_test_each_count(&dj_internal_tests_each_none) == 0u);
    D_TEST_EXPECT(d_test_each_count(&dj_internal_tests_each_pairs_of) == 6u);
    D_TEST_REQUIRE(d_test_each_seek(&cursor, 3u));
    D_TEST_EXPECT(d_test_param_part_int(0u) == 0);
    D_TEST_EXPECT(strcmp(*D_TEST_PARAM_PART(1u, const char*), "b") == 0);
    D_TEST_EXPECT(strcmp(d_test_param_name(), "0-b") == 0);
    D_TEST_EXPECT(d_test_param_part(2u) == NULL);
    D_TEST_EXPECT(!d_test_each_seek(&cursor, 6u));
    d_test_each_close(&cursor);
    D_TEST_EXPECT(d_test_param() == NULL);
    D_TEST_EXPECT(d_test_param_index() == 0u);
    D_TEST_EXPECT(strcmp(d_test_param_name(), "") == 0);

    return true;
}

/*
d_tests_test_suite_each_tests
  Each case a test of its own, the default.
  Tests the following:
  - a row runs once for each case, each a test named name[case], passing
    and failing alone
  - a case that returns false fails with a check of its own
  - a table with no case is one test, skipped: no cases
  - the filter and the list name a case's test by name[case]
*/
bool
d_tests_test_suite_each_tests(void)
{
    static const char* const plain[] = { NULL };
    static const char* const one[]   = { "--filter=add[1]", NULL };
    static const char* const list[]  = { "--list", NULL };
    int                      code    = 0;
    char*                    report  = d_internal_tests_each_run(plain,
                                                                &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_each_seen == 7u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] d_internal_tests_each_"
                                              "add[0]"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_each_"
                                              "add[2]"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_each_"
                                              "quiet[b]"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[SKIP] d_internal_tests_each_"
                                              "empty: no cases"));
    free(report);

    report = d_internal_tests_each_run(one,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(dj_internal_tests_each_seen == 2u);
    free(report);

    report = d_internal_tests_each_run(list,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "tabled/cases/d_internal_"
                                              "tests_each_quiet[a]\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "tabled/cases/d_internal_"
                                              "tests_each_empty\n"));
    free(report);

    return true;
}

/*
d_tests_test_suite_each_loop
  Every case in one test, --each=loop.
  Tests the following:
  - a row is one test, its cases run in turn
  - a failed check says which case it failed in, "case NAME"
  - a case that returns false fails with a check of its own, labelled
*/
bool
d_tests_test_suite_each_loop(void)
{
    static const char* const loop[] = { "--each=loop", NULL };
    int                      code   = 0;
    char* const              report = d_internal_tests_each_run(loop,
                                                                &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_each_seen == 7u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_each_"
                                              "add\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "pair->a + pair->b == pair->sum"
                                              " - case 2"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "the case returned false - "
                                              "case b"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "add[0]"));
    free(report);

    return true;
}

/*
d_tests_test_suite_each_for
  A loop inside a test, D_TEST_FOR_EACH.
  Tests the following:
  - each case is entered in turn, its index and name the case's
  - a check made in it is labelled with the cases entered, outermost first
  - break goes on to the next case; after the loop no case is entered
*/
bool
d_tests_test_suite_each_for(void)
{
    struct dj_test_summary      summary = {0};
    FILE*                       stream  = NULL;
    size_t                      ran     = 0;
    struct dj_test_suite* const s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "loops"));

    D_TEST_FOR_EACH(struct dj_internal_tests_each_pair,
                    pair,
                    dj_internal_tests_each_adds)
    {
        ran++;
        D_TEST_EXPECT(pair == &dj_internal_tests_each_pairs[
                                 d_test_param_index()]);

        D_TEST_FOR_EACH(dj_test_int, value, dj_internal_tests_each_down)
        {
            (void)D_TEST_CHECK(s, ( (*value != 0) ||
                                    (pair->a != 2) ));
        }

        // break moves on to the next case
        if (pair->a == 1)
        {
            break;
        }
    }

    D_TEST_EXPECT(ran == 3u);
    D_TEST_EXPECT(d_test_param() == NULL);

    char* const report = d_tests_test_suite_report(s,
                                                   stream,
                                                   NULL,
                                                   &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "- case 1/0"));
    free(report);

    return true;
}
