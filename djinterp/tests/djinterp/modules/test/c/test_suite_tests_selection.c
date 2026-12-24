/*******************************************************************************
* djinterp [test]                                   test_suite_tests_selection.c
*
* test_suite.h's suite, section 12: which tests a run takes and in what
* order. The filter's patterns (parts, globs, commas and '-'), the flags and
* their knobs, a spec run that lists its tests and runs none, the shuffled
* order a seed gives and that a run says, and an imperative suite, which
* filters and lists the tests its code opens but keeps their order.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_selection.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcmp, strchr, strcmp, strlen, strncmp
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// D_TESTS_TEST_SUITE_SEL_DIR
//   constant: where the inner runs write their reports.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_TEST_SUITE_SEL_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_SEL_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// the inner tests: each says it ran, in order
//------------------------------------------------------------------------------

// dj_internal_tests_sel_ran
//   variable: the inner tests that ran, by number, in the order they ran.
static int dj_internal_tests_sel_ran[16];

// dj_internal_tests_sel_count
//   variable: how many have run.
static size_t dj_internal_tests_sel_count = 0u;

// says that inner test _n ran
static bool
d_internal_tests_sel_mark(
    int _n
)
{
    if (dj_internal_tests_sel_count < 16u)
    {
        dj_internal_tests_sel_ran[dj_internal_tests_sel_count++] = _n;
    }

    D_TEST_REQUIRE(true);

    return true;
}

static bool
d_internal_tests_sel_a1(void)
{
    return d_internal_tests_sel_mark(1);
}

static bool
d_internal_tests_sel_a2(void)
{
    return d_internal_tests_sel_mark(2);
}

static bool
d_internal_tests_sel_a3(void)
{
    return d_internal_tests_sel_mark(3);
}

static bool
d_internal_tests_sel_b1(void)
{
    return d_internal_tests_sel_mark(4);
}

static bool
d_internal_tests_sel_b2(void)
{
    return d_internal_tests_sel_mark(5);
}

static bool
d_internal_tests_sel_b3(void)
{
    return d_internal_tests_sel_mark(6);
}

static const struct dj_test_case_spec
dj_internal_tests_sel_a_rows[] =
{
    D_TEST_CASE(d_internal_tests_sel_a1, "the first of block a"),
    D_TEST_CASE(d_internal_tests_sel_a2, "the second of block a"),
    D_TEST_CASE(d_internal_tests_sel_a3, "the third of block a")
};

static const struct dj_test_case_spec
dj_internal_tests_sel_b_rows[] =
{
    D_TEST_CASE(d_internal_tests_sel_b1, "the first of block b"),
    D_TEST_CASE(d_internal_tests_sel_b2, "the second of block b"),
    D_TEST_CASE(d_internal_tests_sel_b3, "the third of block b")
};

static const struct dj_test_block_spec
dj_internal_tests_sel_blocks[] =
{
    { "a", "block a", dj_internal_tests_sel_a_rows, 3u,
      NULL, NULL, NULL, NULL },
    { "b", "block b", dj_internal_tests_sel_b_rows, 3u,
      NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_sel_module =
{
    "sel", "the inner module", dj_internal_tests_sel_blocks, 2u, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_sel_modules[] = { &dj_internal_tests_sel_module };

/**
 * @brief Runs the inner module with flags, its report to a file in the leaf's
 *        output directory, and gives back what it wrote.
 *
 * @param[in]  _flags  the flags, after the program's name; `NULL` last.
 * @param[out] _code   receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_sel_run(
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
                   D_TESTS_TEST_SUITE_SEL_DIR,
                   "dtest_selection.txt");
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

    dj_internal_tests_sel_count = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "selection",
                                dj_internal_tests_sel_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_selection_filter
  The filter's patterns.
  Tests the following:
  - no filter, or an empty one, picks every test
  - a pattern without '*' or '?' is a part of the path, anywhere in it
  - one with them is a glob the whole path must match: '*' any run of
    characters, '/' too, and '?' any one
  - commas separate patterns, any of which picks; empty ones say nothing
  - '-' before a pattern leaves out what it matches, whatever picks it, and a
    filter of such patterns alone keeps every other test
*/
bool
d_tests_test_suite_selection_filter(void)
{
    D_TEST_EXPECT(d_test_selects(NULL, "m/b/t"));
    D_TEST_EXPECT(d_test_selects("", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("b/t", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("/b/", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("x", "m/b/t"));

    // globs, over the whole path
    D_TEST_EXPECT(d_test_selects("m/*", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("*/t", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("*", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("m/?/t", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("*b*", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("b*", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("m/?", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("m*t", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("**/t", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("*/x", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("*ab*ab", "xababab"));

    // lists, and patterns that leave out
    D_TEST_EXPECT(d_test_selects("x,b/t", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("x,y", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("x,,b", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("-b/t", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("-x", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("m,-*/t", "m/b/t"));
    D_TEST_EXPECT(!d_test_selects("-*/t,m", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("m,-x", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("-", "m/b/t"));
    D_TEST_EXPECT(d_test_selects(",", "m/b/t"));
    D_TEST_EXPECT(d_test_selects("m", NULL) == false);
    D_TEST_EXPECT(d_test_selects("*", NULL));

    return true;
}

/*
d_tests_test_suite_selection_flags
  The flags and their knobs.
  Tests the following:
  - list starts off; shuffle and seed start from D_CFG_TEST_SHUFFLE and
    D_CFG_TEST_SEED, off and 0 in a build that sets none
  - --list, --shuffle and --no-shuffle set them, a later flag over an earlier
  - --seed takes 0 to 4294967295; an empty one, a sign, a letter or a seed
    past the most is refused
*/
bool
d_tests_test_suite_selection_flags(void)
{
    struct dj_test_suite_options options = {0};
    FILE* const                  stream  = d_tests_test_suite_scratch();
    char*                        on[5]   = { "tests", "--list", "--shuffle",
                                             "--seed=4294967295",
                                             "--no-shuffle" };
    static const char* const     bad[]   = { "--seed=", "--seed=-1",
                                             "--seed=4294967296",
                                             "--seed=12x",
                                             "--seed=99999999999999999999" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(!options.list);
    D_TEST_EXPECT(options.shuffle == (D_INTERNAL_TEST_SUITE_SHUFFLE != 0));
    D_TEST_EXPECT(options.seed == (uint32_t)D_INTERNAL_TEST_SUITE_SEED);
#if ( (D_CFG_TEST_SHUFFLE == 0) && (D_CFG_TEST_SEED == 0) )
    D_TEST_EXPECT(!options.shuffle);
    D_TEST_EXPECT(options.seed == 0u);
#endif

    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             4,
                                             on) == 0);
    D_TEST_EXPECT(options.list);
    D_TEST_EXPECT(options.shuffle);
    D_TEST_EXPECT(options.seed == 4294967295u);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             5,
                                             on) == 0);
    D_TEST_EXPECT(!options.shuffle);

    // each bad seed refused, the usage to the scratch stream
    options.stream = stream;

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        char* argv[2] = { "tests", (char*)bad[i] };

        options.seed = 7u;
        D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                                 2,
                                                 argv) == -1);
        D_TEST_EXPECT(options.seed == 7u);
    }

    if (stream)
    {
        fclose(stream);
    }

    return true;
}

/*
d_tests_test_suite_selection_list
  A spec run that lists its tests.
  Tests the following:
  - --list names each test, module/block/test a line, in the order the run
    would take them, with no heading and no report, and runs none
  - the filter picks what it names, a pattern that leaves out included
  - the run passes, whatever its tests would do
*/
bool
d_tests_test_suite_selection_list(void)
{
    static const char* const all[]    = { "--list", NULL };
    static const char* const picked[] = { "--list",
                                          "--filter=sel/a/*,-*a2,b3", NULL };
    int                      code     = -1;
    char*                    text     = d_internal_tests_sel_run(all,
                                                                 &code);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(strcmp(text,
                         "sel/a/d_internal_tests_sel_a1\n"
                         "sel/a/d_internal_tests_sel_a2\n"
                         "sel/a/d_internal_tests_sel_a3\n"
                         "sel/b/d_internal_tests_sel_b1\n"
                         "sel/b/d_internal_tests_sel_b2\n"
                         "sel/b/d_internal_tests_sel_b3\n") == 0);
    D_TEST_EXPECT(dj_internal_tests_sel_count == 0u);
    free(text);

    text = d_internal_tests_sel_run(picked,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "sel/a/d_internal_tests_sel_a1\n"
                         "sel/a/d_internal_tests_sel_a3\n"
                         "sel/b/d_internal_tests_sel_b3\n") == 0);
    D_TEST_EXPECT(dj_internal_tests_sel_count == 0u);
    free(text);

    return true;
}

/*
d_tests_test_suite_selection_order
  The order a seed gives.
  Tests the following:
  - each count's order holds every number once
  - seed 0 leaves them as written; the same seed and scope give the same
    order every time; a NULL order is ignored
  - for seed 1 and scope "s", eight things take the order both faces take
    (the C++ face's suite checks the same numbers)
  - a seed the options give is the run's; with none, one from 1 to 99999
*/
bool
d_tests_test_suite_selection_order(void)
{
    static const size_t known[8] = { 7u, 6u, 3u, 0u, 4u, 1u, 2u, 5u };
    size_t              order[40];
    size_t              again[40];
    bool                every   = true;
    bool                same    = true;
    bool                written = true;
    bool                moved   = false;

    // each count's order: a permutation, and the same twice
    for (size_t count = 0; count <= 40u; count++)
    {
        bool seen[40] = {false};

        d_test_order(order,
                     count,
                     12345u,
                     "m/b");
        d_test_order(again,
                     count,
                     12345u,
                     "m/b");

        for (size_t i = 0; i < count; i++)
        {
            every = ( (every)             &&
                      (order[i] < count)  &&
                      (!seen[order[i]]) );
            seen[(order[i] < count) ? order[i] : 0] = true;
            same  = ( (same) &&
                      (order[i] == again[i]) );
            moved = ( (moved) ||
                      (order[i] != i) );
        }
    }

    D_TEST_EXPECT(every);
    D_TEST_EXPECT(same);
    D_TEST_EXPECT(moved);

    d_test_order(order,
                 40u,
                 0u,
                 "m/b");

    for (size_t i = 0; i < 40u; i++)
    {
        written = ( (written) &&
                    (order[i] == i) );
    }

    D_TEST_EXPECT(written);
    d_test_order(NULL,
                 4u,
                 1u,
                 "s");

    // the order both faces take
    d_test_order(order,
                 8u,
                 1u,
                 "s");
    D_TEST_EXPECT(memcmp(order,
                         known,
                         sizeof(known)) == 0);

    // the seed
    D_TEST_EXPECT(d_test_seed(42u) == 42u);
    D_TEST_EXPECT(d_test_seed(4294967295u) == 4294967295u);
    D_TEST_EXPECT( (d_test_seed(0u) >= 1u) &&
                   (d_test_seed(0u) <= 99999u) );

    return true;
}

/*
d_tests_test_suite_selection_shuffle
  A shuffled spec run.
  Tests the following:
  - it says its seed before its first test, and how to run that order again
  - it runs every test once, in the order --list --shuffle names for the
    same seed, which is not the written one for this seed
  - a repeated run takes the next seed for each run
  - --no-shuffle runs them as written
*/
bool
d_tests_test_suite_selection_shuffle(void)
{
    static const char* const listed[]  = { "--list", "--shuffle",
                                           "--seed=3", NULL };
    static const char* const run[]     = { "--shuffle", "--seed=3", NULL };
    static const char* const twice[]   = { "--shuffle", "--seed=3",
                                           "--repeat=2", NULL };
    static const char* const written[] = { "--shuffle", "--seed=3",
                                           "--no-shuffle", NULL };
    static const char* const names[6]  = {
        "d_internal_tests_sel_a1", "d_internal_tests_sel_a2",
        "d_internal_tests_sel_a3", "d_internal_tests_sel_b1",
        "d_internal_tests_sel_b2", "d_internal_tests_sel_b3" };
    int                      code      = -1;
    char*                    list      = d_internal_tests_sel_run(listed,
                                                                  &code);
    char*                    text      = NULL;
    bool                     in_order  = true;
    bool                     as_listed = true;
    const char*              at        = list;

    D_TEST_REQUIRE(list != NULL);
    text = d_internal_tests_sel_run(run,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "shuffled with seed 3 (--seed=3 runs this order "
                      "again)"));
    D_TEST_EXPECT(dj_internal_tests_sel_count == 6u);

    // each test ran in the place the list names it
    for (size_t i = 0; ( (i < dj_internal_tests_sel_count) && (at) ); i++)
    {
        const char* const name = names[dj_internal_tests_sel_ran[i] - 1];
        const char* const line = strchr(at,
                                        '\n');

        as_listed = ( (as_listed)                           &&
                      (line)                                &&
                      ((size_t)(line - at) > strlen(name))  &&
                      (strncmp(line - strlen(name),
                               name,
                               strlen(name)) == 0) );
        in_order  = ( (in_order) &&
                      (dj_internal_tests_sel_ran[i] == (int)i + 1) );
        at        = (line) ? (line + 1) : NULL;
    }

    D_TEST_EXPECT(as_listed);
    D_TEST_EXPECT(!in_order);
    free(text);
    free(list);

    text = d_internal_tests_sel_run(twice,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "shuffled with seed 3 "));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "shuffled with seed 4 "));
    D_TEST_EXPECT(dj_internal_tests_sel_count == 12u);
    free(text);

    text = d_internal_tests_sel_run(written,
                                    &code);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(!d_tests_test_suite_contains(text,
                                               "shuffled"));
    in_order = (dj_internal_tests_sel_count == 6u);

    for (size_t i = 0; i < dj_internal_tests_sel_count; i++)
    {
        in_order = ( (in_order) &&
                     (dj_internal_tests_sel_ran[i] == (int)i + 1) );
    }

    D_TEST_EXPECT(in_order);
    free(text);

    return true;
}

/*
d_tests_test_suite_selection_imperative
  An imperative suite.
  Tests the following:
  - the filter leaves out a test its code opens: what it checks, a failure
    too, counts nothing, and the report does not show it
  - with list on, the report is the tests it opened, a path a line, those
    left out not named, and the run passes
  - with shuffle on, its tests keep their order and the summary says so
*/
bool
d_tests_test_suite_selection_imperative(void)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    FILE*                        stream  = NULL;
    int                          code    = -1;
    char*                        report  = NULL;
    struct dj_test_suite*        suite   =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    D_TEST_REQUIRE(suite != NULL);
    d_test_suite_options_init(&options);
    options.stream = stream;
    options.filter = "-left_out";
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_test_suite_module(suite, "imp"));
    D_TEST_REQUIRE(d_test_suite_block(suite, "blk"));
    D_TEST_REQUIRE(d_test_suite_test(suite, "kept"));
    (void)D_TEST_CHECK(suite, true);
    D_TEST_REQUIRE(d_test_suite_test(suite, "left_out"));
    (void)D_TEST_CHECK(suite, false);
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(summary.tests == 1);
    D_TEST_EXPECT(summary.checks_failed == 0);
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "left_out"));
    free(report);

    // a list, in place of the report
    suite = d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                     &stream);
    D_TEST_REQUIRE(suite != NULL);
    options.stream = stream;
    options.list   = true;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_test_suite_module(suite, "imp"));
    D_TEST_REQUIRE(d_test_suite_block(suite, "blk"));
    D_TEST_REQUIRE(d_test_suite_test(suite, "kept"));
    (void)D_TEST_CHECK(suite, false);
    D_TEST_REQUIRE(d_test_suite_test(suite, "left_out"));
    D_TEST_REQUIRE(d_test_suite_test(suite, "also"));
    (void)D_TEST_CHECK(suite, true);
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(strcmp(report,
                         "imp/blk/kept\nimp/blk/also\n") == 0);
    free(report);

    // a shuffle asked of it
    suite = d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                     &stream);
    D_TEST_REQUIRE(suite != NULL);
    options.stream  = stream;
    options.list    = false;
    options.filter  = NULL;
    options.shuffle = true;
    d_test_suite_set_options(suite,
                             &options);
    D_TEST_REQUIRE(d_test_suite_test(suite, "one"));
    (void)D_TEST_CHECK(suite, true);
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "order:   as the code opens "
                                              "its tests"));
    free(report);

    return true;
}
