/*******************************************************************************
* djinterp [test]                                       test_suite_tests_shard.c
*
* test_suite.h's suite, section 3.18: shards and lists. A shard's text, K/N;
* the shards of a run sharing its tests out by hash, in turn and by the state
* file's times, each test to one; Bazel's variables and the file it asks a
* runner that shards to touch; a sharded run's report and its count of the
* other shards' tests; a list as JSON; the filter's path:PATH; and an
* imperative suite's tests, shared as the code opens them.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_shard.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcmp, strcmp, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_setenv
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_write_all


// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_shard_ran
//   variable: how many inner tests ran.
static D_TESTS_TEST_SUITE_PER_THREAD size_t dj_internal_tests_shard_ran = 0u;

static bool
d_internal_tests_shard_pass(void)
{
    dj_internal_tests_shard_ran++;
    D_TEST_EXPECT(true);

    return true;
}

// D_TESTS_SHARD_ROW, D_TESTS_SHARD_TEN
//   macros: a passing row named _name, at its place; and ten of them, t<_n>0
// to t<_n>9.
#define D_TESTS_SHARD_ROW(_name)                                              \
    { _name, "passes", &d_internal_tests_shard_pass, 0u, NULL, NULL,          \
      __FILE__, __LINE__ }
#define D_TESTS_SHARD_TEN(_n)                                                 \
    D_TESTS_SHARD_ROW("t" #_n "0"), D_TESTS_SHARD_ROW("t" #_n "1"),           \
    D_TESTS_SHARD_ROW("t" #_n "2"), D_TESTS_SHARD_ROW("t" #_n "3"),           \
    D_TESTS_SHARD_ROW("t" #_n "4"), D_TESTS_SHARD_ROW("t" #_n "5"),           \
    D_TESTS_SHARD_ROW("t" #_n "6"), D_TESTS_SHARD_ROW("t" #_n "7"),           \
    D_TESTS_SHARD_ROW("t" #_n "8"), D_TESTS_SHARD_ROW("t" #_n "9")

// thirty passes, in two blocks
static const struct dj_test_case_spec
dj_internal_tests_shard_a_rows[] =
{
    D_TESTS_SHARD_TEN(1), D_TESTS_SHARD_TEN(2)
};

static const struct dj_test_case_spec
dj_internal_tests_shard_b_rows[] =
{
    D_TESTS_SHARD_TEN(3)
};

static const struct dj_test_block_spec
dj_internal_tests_shard_blocks[] =
{
    { "a", "twenty passes", dj_internal_tests_shard_a_rows, 20u,
      NULL, NULL, NULL, NULL, NULL },
    { "b", "ten passes", dj_internal_tests_shard_b_rows, 10u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_shard_module =
{
    "split", "thirty passes", dj_internal_tests_shard_blocks, 2u, NULL,
    NULL, NULL
};

// one test with a name JSON must escape, tags, and a place given by hand
static const struct dj_test_case_spec
dj_internal_tests_shard_json_rows[] =
{
    { "q\"uote", "a \\ back\tslash", &d_internal_tests_shard_pass, 250u,
      "fast slow,fast", NULL, "rows\\here.c", 7u }
};

static const struct dj_test_block_spec
dj_internal_tests_shard_json_blocks[] =
{
    { "j", "one test", dj_internal_tests_shard_json_rows, 1u,
      NULL, NULL, NULL, NULL, "net" }
};

static const struct dj_test_module_spec
dj_internal_tests_shard_json_module =
{
    "json", "an escaped name", dj_internal_tests_shard_json_blocks, 1u,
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
d_internal_tests_shard_run(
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
                                  "dtest_shard.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--no-shard-env";

    // the caller's flags
    for (size_t i = 0; ( (_flags[i]) && (argc < 11) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    dj_internal_tests_shard_ran = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "shard",
                                modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/**
 * @brief How many lines of a text hold a piece of text.
 *
 * @param[in] _text   the text; `NULL` holds none.
 * @param[in] _piece  the piece.
 * @return how many.
 */
static size_t
d_internal_tests_shard_count(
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

/**
 * @brief Whether the console, captured, was told a piece of text: the
 *        standard error, or the standard output where it is the console.
 *
 * @param[in] _piece  the piece.
 * @return `true` when either captured stream holds it.
 */
static bool
d_internal_tests_shard_said(
    const char* _piece
)
{
    const int    streams[2] = { D_TEST_STDOUT, D_TEST_STDERR };
    const size_t length     = strlen(_piece);

    for (size_t s = 0; s < 2u; s++)
    {
        const struct dj_test_text got = d_test_captured(streams[s]);

        for (size_t i = 0; ( (got.text) &&
                             (i + length <= got.length) ); i++)
        {
            if (memcmp(got.text + i,
                       _piece,
                       length) == 0)
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief Readies a shard of three, K of them, by a way, with no Bazel's.
 *
 * @param[out] _shard  receives the shard.
 * @param[in]  _text   K/N.
 * @param[in]  _by     D_TEST_SUITE_SHARD_BY_*.
 * @return d_test_shard_begin's answer.
 */
static int
d_internal_tests_shard_begin(
    struct dj_test_shard** _shard,
    const char*            _text,
    int                    _by
)
{
    struct dj_test_suite_options options;

    d_test_suite_options_init(&options);
    options.shard     = _text;
    options.shard_by  = _by;
    options.shard_env = false;

    return d_test_shard_begin(_shard,
                              &options);
}

/**
 * @brief Shares twelve paths, m/b/t0 to m/b/t11, out among three shards, by
 *        a way, with a state's times or none, and says each path's shard.
 *
 * @param[in]  _by     D_TEST_SUITE_SHARD_BY_*.
 * @param[in]  _state  the times, or `NULL`.
 * @param[out] _owner  receives each path's shard, from 0, or 3 when none
 *                     took it, or 4 when more than one did.
 * @return `false` when a shard could not be made.
 */
static bool
d_internal_tests_shard_twelve(
    int                         _by,
    const struct dj_test_state* _state,
    size_t*                     _owner
)
{
    static const char* const texts[3] = { "1/3", "2/3", "3/3" };
    char                     path[32] = {0};

    for (size_t i = 0; i < 12u; i++)
    {
        _owner[i] = 3u;
    }

    // each shard plans over the same twelve, and says which it takes
    for (size_t k = 0; k < 3u; k++)
    {
        struct dj_test_shard* shard = NULL;

        if ( (d_internal_tests_shard_begin(&shard,
                                           texts[k],
                                           _by) != 0) ||
             (!shard) )
        {
            return false;
        }

        for (size_t i = 0; i < 12u; i++)
        {
            (void)snprintf(path, sizeof(path), "m/b/t%lu", (unsigned long)i);
            (void)d_test_shard_add(shard,
                                   path);
        }

        (void)d_test_shard_plan(shard,
                                _state);

        for (size_t i = 0; i < 12u; i++)
        {
            (void)snprintf(path, sizeof(path), "m/b/t%lu", (unsigned long)i);

            if (d_test_shard_takes(shard,
                                   path))
            {
                _owner[i] = (_owner[i] == 3u) ? k : 4u;
            }
        }

        d_test_shard_free(shard);
    }

    return true;
}


//==============================================================================
// 2.28  SHARDS AND LISTS
//==============================================================================

/*
d_tests_test_suite_shard_parse
  A shard's text.
  Tests the following:
  - K/N, from 1, K no more than N, N at most D_TEST_SUITE_SHARD_MOST
  - NULL, "", a sign, a space, a missing part, 0 and K past N are refused
  - a shard of one, or none, is the whole run: no shard is made
  - a refused text ends the run, said
*/
bool
d_tests_test_suite_shard_parse(void)
{
    static const char* const bad[] =
    {
        "", "1", "/3", "1/", "0/3", "4/3", "-1/3", "+1/3", "1 /3", "1/3 ",
        "1/100001", "a/b", "1/3/4"
    };
    struct dj_test_shard*    shard = NULL;
    size_t                   k     = 0u;
    size_t                   n     = 0u;

    D_TEST_REQUIRE(d_test_shard_parse("2/4", &k, &n));
    D_TEST_REQUIRE( (k == 2u) &&
                    (n == 4u) );
    D_TEST_REQUIRE(d_test_shard_parse("1/1", NULL, NULL));
    D_TEST_REQUIRE(d_test_shard_parse("100000/100000", &k, &n));
    D_TEST_REQUIRE(k == 100000u);
    D_TEST_REQUIRE(!d_test_shard_parse(NULL, &k, &n));

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        D_TEST_REQUIRE(!d_test_shard_parse(bad[i], &k, &n));
    }

    // the whole run: no shard, one of one
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                NULL,
                                                D_TEST_SUITE_SHARD_BY_HASH) ==
                   0);
    D_TEST_REQUIRE(shard == NULL);
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                "1/1",
                                                D_TEST_SUITE_SHARD_BY_HASH) ==
                   0);
    D_TEST_REQUIRE(shard == NULL);
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT | D_TEST_STDERR));
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                "5/4",
                                                D_TEST_SUITE_SHARD_BY_HASH) ==
                   -1);
    D_TEST_REQUIRE(shard == NULL);
    D_TEST_REQUIRE(d_internal_tests_shard_said("shard:   5/4 is not K/N"));
    D_TEST_REQUIRE(d_test_shard_takes(NULL, "m/b/t"));
    D_TEST_REQUIRE(d_test_shard_describe(NULL, NULL, 0u) == 5u);
    d_test_shard_free(NULL);

    return true;
}

/*
d_tests_test_suite_shard_split
  Shards sharing a run's tests out.
  Tests the following:
  - by hash, by order and by time, three shards take each of twelve tests
    once between them
  - dealt in turn, as written, each takes four: t0, t3, t6 and t9 the first's
  - by hash, a test keeps its shard as other tests come and go
  - a run's three shards list its thirty tests once between them, and run
    them once between them, each run counting the others' tests
*/
bool
d_tests_test_suite_shard_split(void)
{
    static const char* const ways[3] = { "--shard-by=hash", "--shard-by=order",
                                         "--shard-by=time" };
    static const char* const texts[3] = { "--shard=1/3", "--shard=2/3",
                                          "--shard=3/3" };
    const char*              flags[4] = { NULL, NULL, "--list", NULL };
    size_t                   owner[12] = {0};
    struct dj_test_shard*    shard     = NULL;
    size_t                   ran       = 0u;
    int                      code      = -1;

    // each way: each test to one shard
    for (int by = 0; by < 3; by++)
    {
        D_TEST_REQUIRE(d_internal_tests_shard_twelve(by,
                                                     NULL,
                                                     owner));

        for (size_t i = 0; i < 12u; i++)
        {
            D_TEST_REQUIRE(owner[i] < 3u);
            D_TEST_REQUIRE( (by != D_TEST_SUITE_SHARD_BY_ORDER) ||
                            (owner[i] == (i % 3u)) );
        }
    }

    // by hash, a shard's answer is the path's alone
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                "2/3",
                                                D_TEST_SUITE_SHARD_BY_HASH) ==
                   0);
    D_TEST_REQUIRE(d_test_shard_takes(shard, "m/b/t1") ==
                   (owner[1] == 1u));
    D_TEST_REQUIRE(d_test_shard_takes(shard, "m/b/t1") ==
                   (owner[1] == 1u));
    d_test_shard_free(shard);

    // a run's lists, and its runs: each test once
    for (size_t w = 0; w < 2u; w++)
    {
        size_t listed = 0u;

        for (size_t k = 0; k < 3u; k++)
        {
            flags[0]       = ways[w];
            flags[1]       = texts[k];
            flags[2]       = "--list";
            char* const at = d_internal_tests_shard_run(
                                 &dj_internal_tests_shard_module,
                                 flags,
                                 &code);

            D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
            listed += d_internal_tests_shard_count(at,
                                                   "split/");
            free(at);
        }

        D_TEST_REQUIRE(listed == 30u);
    }

    for (size_t k = 0; k < 3u; k++)
    {
        flags[0]       = ways[1];
        flags[1]       = texts[k];
        flags[2]       = NULL;
        char* const at = d_internal_tests_shard_run(
                             &dj_internal_tests_shard_module,
                             flags,
                             &code);

        D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
        D_TEST_REQUIRE(dj_internal_tests_shard_ran == 10u);
        D_TEST_REQUIRE(d_tests_test_suite_contains(
                           at,
                           "by order: 20 tests are the other shards'"));
        ran += dj_internal_tests_shard_ran;
        free(at);
    }

    D_TEST_REQUIRE(ran == 30u);

    return true;
}

/*
d_tests_test_suite_shard_time
  Shards by the state file's times.
  Tests the following:
  - the longest first, each to the shard with the least so far: a test as
    long as the rest together has its shard to itself
  - a test with no time is taken as long as the timed ones on average
  - with no state, or no time in it, by hash, and the shard says why
  - a run by time with a state file times its tests, so the file keeps them
*/
bool
d_tests_test_suite_shard_time(void)
{
    static const char  times[] =
        "djinterp-test-state 2\n"
        "passed 900000000 m/b/t0\n"
        "passed 100000000 m/b/t1\n"
        "passed 100000000 m/b/t2\n"
        "passed 100000000 m/b/t3\n"
        "passed 100000000 m/b/t4\n"
        "passed 100000000 m/b/t5\n"
        "passed 100000000 m/b/t6\n"
        "passed 100000000 m/b/t7\n"
        "passed 100000000 m/b/t8\n"
        "passed 100000000 m/b/t9\n"
        "passed 0 m/b/t10\n";
    char                  path[512] = {0};
    char                  how[128]  = {0};
    size_t                owner[12] = {0};
    size_t                with[3]   = {0};
    struct dj_test_state* state     = NULL;
    struct dj_test_shard* shard     = NULL;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_shard.state");
    D_TEST_REQUIRE(d_file_write_all(path,
                                    times,
                                    sizeof(times) - 1u) == 0);
    state = d_test_state_load(path);
    D_TEST_REQUIRE(state != NULL);

    // t0, 900 ms, alone; the eleven others, 100 ms each, five and six
    D_TEST_REQUIRE(d_internal_tests_shard_twelve(D_TEST_SUITE_SHARD_BY_TIME,
                                                 state,
                                                 owner));

    for (size_t i = 0; i < 12u; i++)
    {
        D_TEST_REQUIRE(owner[i] < 3u);
        with[owner[i]]++;
    }

    D_TEST_REQUIRE(with[owner[0]] == 1u);
    D_TEST_REQUIRE( (with[0] + with[1] + with[2]) == 12u );

    // by time, said; with no state, by hash, said why
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                "1/3",
                                                D_TEST_SUITE_SHARD_BY_TIME) ==
                   0);
    (void)d_test_shard_add(shard, "m/b/t0");
    (void)d_test_shard_plan(shard, state);
    (void)d_test_shard_describe(shard, how, sizeof(how));
    D_TEST_REQUIRE(strcmp(how, "1 of 3, by time") == 0);
    d_test_shard_free(shard);
    D_TEST_REQUIRE(d_internal_tests_shard_begin(&shard,
                                                "1/3",
                                                D_TEST_SUITE_SHARD_BY_TIME) ==
                   0);
    (void)d_test_shard_add(shard, "m/b/t0");
    (void)d_test_shard_plan(shard, NULL);
    (void)d_test_shard_describe(shard, how, sizeof(how));
    D_TEST_REQUIRE(strcmp(how, "1 of 3, by hash (no times)") == 0);
    d_test_shard_free(shard);

    d_test_state_free(state);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_shard_bazel
  Bazel's shard variables.
  Tests the following:
  - a run that names no shard takes TEST_TOTAL_SHARDS and TEST_SHARD_INDEX,
    from 0, and touches TEST_SHARD_STATUS_FILE
  - the run's own shard wins over Bazel's; the file is touched all the same
  - with shard_env off, Bazel's are left alone, and the file too
  - variables that name no shard end the run
*/
bool
d_tests_test_suite_shard_bazel(void)
{
    struct dj_test_suite_options options;
    struct dj_test_shard*        shard     = NULL;
    char                         path[512] = {0};
    char                         how[64]   = {0};
    char*                        touched   = NULL;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_shard.status");
    (void)remove(path);
    D_TEST_REQUIRE(d_setenv("TEST_TOTAL_SHARDS", "4") == 0);
    D_TEST_REQUIRE(d_setenv("TEST_SHARD_INDEX", "1") == 0);
    D_TEST_REQUIRE(d_setenv("TEST_SHARD_STATUS_FILE", path) == 0);
    d_test_suite_options_init(&options);
    options.shard     = NULL;
    options.shard_env = true;

    // Bazel's: the second of four, the file touched
    D_TEST_REQUIRE(d_test_shard_begin(&shard, &options) == 0);
    D_TEST_REQUIRE(shard != NULL);
    (void)d_test_shard_describe(shard, how, sizeof(how));
    D_TEST_REQUIRE(strcmp(how, "2 of 4, by hash") == 0);
    d_test_shard_free(shard);
    touched = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(touched != NULL);
    free(touched);
    (void)remove(path);

    // the run's own wins
    options.shard = "3/5";
    D_TEST_REQUIRE(d_test_shard_begin(&shard, &options) == 0);
    (void)d_test_shard_describe(shard, how, sizeof(how));
    D_TEST_REQUIRE(strcmp(how, "3 of 5, by hash") == 0);
    d_test_shard_free(shard);
    touched = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(touched != NULL);
    free(touched);
    (void)remove(path);

    // left alone
    options.shard     = NULL;
    options.shard_env = false;
    D_TEST_REQUIRE(d_test_shard_begin(&shard, &options) == 0);
    D_TEST_REQUIRE(shard == NULL);
    touched = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(touched == NULL);

    // naming no shard, said
    options.shard_env = true;
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT | D_TEST_STDERR));
    D_TEST_REQUIRE(d_setenv("TEST_SHARD_INDEX", "4") == 0);
    D_TEST_REQUIRE(d_test_shard_begin(&shard, &options) == -1);
    D_TEST_REQUIRE(d_internal_tests_shard_said(
                       "TEST_TOTAL_SHARDS=4 and TEST_SHARD_INDEX=4 name no "
                       "shard"));
    D_TEST_REQUIRE(d_setenv("TEST_SHARD_INDEX", "x") == 0);
    D_TEST_REQUIRE(d_test_shard_begin(&shard, &options) == -1);
    D_TEST_REQUIRE(shard == NULL);

    (void)d_setenv("TEST_TOTAL_SHARDS", "");
    (void)d_setenv("TEST_SHARD_INDEX", "");
    (void)d_setenv("TEST_SHARD_STATUS_FILE", "");
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_shard_json
  A list as JSON.
  Tests the following:
  - one document: its first line, a test a line with a comma after each but
    the last, and its last line
  - a test's object: its path, module, block, name, descriptor, tags (its
    own and its block's, each once), limit, and its place, the file and line
    its row gives; quotes, backslashes and control characters escaped
  - a row a macro writes has its place: this file, and a line
  - a shard's JSON list holds its own tests only; a list of none is a
    document still
*/
bool
d_tests_test_suite_shard_json(void)
{
    static const char* const json[] = { "--list=json", NULL };
    static const char* const none[] = { "--list=json", "--filter=nothing",
                                        NULL };
    static const char* const part[] = { "--list=json", "--shard=1/3",
                                        "--shard-by=order", NULL };
    int                      code   = -1;
    char*                    text   = NULL;
    char*                    object = NULL;

    object = d_test_list_json("m", "b", "t[1]", "says \"hi\"", "a,b a", 0u,
                              "f.c", 12u);
    D_TEST_REQUIRE(object != NULL);
    D_TEST_REQUIRE(strcmp(object,
                          "{\"path\": \"m/b/t[1]\", \"module\": \"m\", "
                          "\"block\": \"b\", \"name\": \"t[1]\", "
                          "\"descriptor\": \"says \\\"hi\\\"\", \"tags\": "
                          "[\"a\", \"b\"], \"timeout_ms\": 0, \"file\": "
                          "\"f.c\", \"line\": 12}") == 0);
    free(object);

    // the document, escaped
    text = d_internal_tests_shard_run(&dj_internal_tests_shard_json_module,
                                      json,
                                      &code);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_REQUIRE(strcmp(text,
                          D_TEST_SUITE_LIST_JSON_HEAD "\n"
                          "{\"path\": \"json/j/q\\\"uote\", \"module\": "
                          "\"json\", \"block\": \"j\", \"name\": "
                          "\"q\\\"uote\", \"descriptor\": \"a \\\\ back"
                          "\\u0009slash\", \"tags\": [\"net\", \"fast\", "
                          "\"slow\"], \"timeout_ms\": 250, \"file\": "
                          "\"rows\\\\here.c\", \"line\": 7}\n"
                          D_TEST_SUITE_LIST_JSON_TAIL "\n") == 0);
    free(text);

    // none, and a shard's: commas between, none after the last
    text = d_internal_tests_shard_run(&dj_internal_tests_shard_module,
                                      none,
                                      &code);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE( (text) &&
                    (strcmp(text,
                            D_TEST_SUITE_LIST_JSON_HEAD "\n"
                            D_TEST_SUITE_LIST_JSON_TAIL "\n") == 0) );
    free(text);
    text = d_internal_tests_shard_run(&dj_internal_tests_shard_module,
                                      part,
                                      &code);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(d_internal_tests_shard_count(text, "{\"path\"") == 10u);
    D_TEST_REQUIRE(d_internal_tests_shard_count(
                       text,
                       "test_suite_tests_shard.c\", \"line\": ") == 10u);
    D_TEST_REQUIRE(d_internal_tests_shard_count(text, "},\n") == 9u);
    D_TEST_REQUIRE(d_internal_tests_shard_count(text, "}\n]}\n") == 1u);
    D_TEST_REQUIRE(d_tests_test_suite_contains(text, "\"split/a/t10\""));
    D_TEST_REQUIRE(d_tests_test_suite_contains(text, "\"split/a/t13\""));
    D_TEST_REQUIRE(!d_tests_test_suite_contains(text, "\"split/a/t11\""));
    free(text);

    return true;
}

/*
d_tests_test_suite_shard_path
  The filter's pattern path:PATH.
  Tests the following:
  - it picks the test whose path is PATH exactly, not one PATH is a part of
  - after '-', it leaves that test out alone
  - with other patterns, as any pattern
*/
bool
d_tests_test_suite_shard_path(void)
{
    D_TEST_REQUIRE(d_test_selects("path:m/b/t1", "m/b/t1"));
    D_TEST_REQUIRE(!d_test_selects("path:m/b/t1", "m/b/t10"));
    D_TEST_REQUIRE(!d_test_selects("path:m/b/t1", "xm/b/t1"));
    D_TEST_REQUIRE(!d_test_selects("path:m/b", "m/b/t1"));
    D_TEST_REQUIRE(d_test_selects("-path:m/b/t1", "m/b/t10"));
    D_TEST_REQUIRE(!d_test_selects("-path:m/b/t1", "m/b/t1"));
    D_TEST_REQUIRE(d_test_selects("path:m/b/t2,path:m/b/t1", "m/b/t1"));
    D_TEST_REQUIRE(d_test_selects("m/b/t1", "m/b/t10"));
    D_TEST_REQUIRE(d_test_selects("path:m/b/t1[0]", "m/b/t1[0]"));

    return true;
}

/**
 * @brief Lists an imperative suite's tests as JSON, for
 *        d_tests_test_suite_shard_imperative.
 *
 * @return whether the list was as it should be.
 */
static
bool
d_internal_tests_shard_listed(void)
{
    struct dj_test_suite_options options;
    struct dj_test_summary       summary = {0};
    FILE*                        stream  = NULL;
    int                          code    = -1;
    char*                        at      = NULL;
    bool                         same    = false;
    struct dj_test_suite* const  suite   =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    D_TEST_REQUIRE(suite != NULL);
    d_test_suite_options_init(&options);
    options.show        = D_TEST_SUITE_SHOW_TESTS;
    options.stream      = stream;
    options.list        = true;
    options.list_format = D_TEST_SUITE_LIST_JSON;
    options.filter      = "-left";
    options.shard_env   = false;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_module(suite, "m");
    (void)d_test_suite_tags(suite, "slow");
    (void)d_test_suite_block(suite, "b");

    if (d_test_suite_test(suite, "i0"))
    {
        (void)d_test_suite_describe(suite, "the \"first\"");
        (void)d_test_suite_tags(suite, "net slow");
        D_TEST_CHECK(suite, true);
    }

    if (d_test_suite_test(suite, "left"))
    {
        D_TEST_CHECK(suite, true);
    }

    if (d_test_suite_test(suite, "i1"))
    {
        D_TEST_CHECK(suite, true);
    }

    at = d_tests_test_suite_report(suite,
                                   stream,
                                   &code,
                                   &summary);
    same = ( (at != NULL) &&
             (strcmp(at,
                     D_TEST_SUITE_LIST_JSON_HEAD "\n"
                     "{\"path\": \"m/b/i0\", \"module\": \"m\", "
                     "\"block\": \"b\", \"name\": \"i0\", "
                     "\"descriptor\": \"the \\\"first\\\"\", "
                     "\"tags\": [\"slow\", \"net\"], \"timeout_ms\": 0, "
                     "\"file\": null, \"line\": null},\n"
                     "{\"path\": \"m/b/i1\", \"module\": \"m\", "
                     "\"block\": \"b\", \"name\": \"i1\", "
                     "\"descriptor\": \"\", \"tags\": [\"slow\"], "
                     "\"timeout_ms\": 0, \"file\": null, "
                     "\"line\": null}\n"
                     D_TEST_SUITE_LIST_JSON_TAIL "\n") == 0) );
    free(at);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(same);

    return true;
}

/*
d_tests_test_suite_shard_imperative
  An imperative suite's shards.
  Tests the following:
  - dealt in turn as the code opens its tests: the first, third and fifth
    of six to the first of two, the others to the second
  - by time, with no plan, by hash, and the shard says why
  - each shard counts the tests left to the other
  - a list as JSON names the tests it opened, each with its descriptor and
    tags and no place, and leaves out the tests the filter leaves out
*/
bool
d_tests_test_suite_shard_imperative(void)
{
    static const char* const names[6] = { "i0", "i1", "i2", "i3", "i4",
                                          "i5" };
    static const char* const parts[2] = { "1/2", "2/2" };
    static const int         ways[2]  = { D_TEST_SUITE_SHARD_BY_ORDER,
                                          D_TEST_SUITE_SHARD_BY_TIME };
    size_t                   ran      = 0u;

    for (size_t w = 0; w < 2u; w++)
    {
        ran = 0u;

        for (size_t k = 0; k < 2u; k++)
        {
            struct dj_test_suite_options options;
            struct dj_test_summary       summary = {0};
            FILE*                        stream  = NULL;
            int                          code    = -1;
            struct dj_test_suite* const  suite   =
                d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                         &stream);

            D_TEST_REQUIRE(suite != NULL);
            d_test_suite_options_init(&options);
            options.show      = D_TEST_SUITE_SHOW_TESTS;
            options.stream    = stream;
            options.shard     = parts[k];
            options.shard_by  = ways[w];
            options.shard_env = false;
            d_test_suite_set_options(suite,
                                     &options);
            (void)d_test_suite_module(suite, "m");
            (void)d_test_suite_block(suite, "b");

            for (size_t i = 0; i < 6u; i++)
            {
                if (d_test_suite_test(suite,
                                      names[i]))
                {
                    D_TEST_CHECK(suite, true);
                }
            }

            char* const at = d_tests_test_suite_report(suite,
                                                       stream,
                                                       &code,
                                                       &summary);

            D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
            D_TEST_REQUIRE( (summary.tests +
                             summary.tests_other_shards) == 6u );
            D_TEST_REQUIRE( (ways[w] != D_TEST_SUITE_SHARD_BY_ORDER) ||
                            ( (summary.tests == 3u)           &&
                              (d_tests_test_suite_contains(
                                   at,
                                   (k == 0u) ? "i0" : "i1"))  &&
                              (!d_tests_test_suite_contains(
                                   at,
                                   (k == 0u) ? "i1" : "i0")) ) );
            D_TEST_REQUIRE( (ways[w] != D_TEST_SUITE_SHARD_BY_TIME) ||
                            (d_tests_test_suite_contains(
                                 at,
                                 "by hash (tests the code opens)")) );
            ran += summary.tests;
            free(at);
        }

        D_TEST_REQUIRE(ran == 6u);
    }

    return d_internal_tests_shard_listed();
}

/*
d_tests_test_suite_shard_flags
  The flags.
  Tests the following:
  - --shard=K/N, --no-shard, --shard-by=hash, order or time, --shard-env and
    --no-shard-env, and --list=text or json, read into the options
  - a shard that is not K/N, a way that is none of the three, and a list's
    format that is neither are refused
*/
bool
d_tests_test_suite_shard_flags(void)
{
    struct dj_test_suite_options options;
    char*                        good[] = { "tests", "--shard=2/7",
                                            "--shard-by=time",
                                            "--no-shard-env",
                                            "--list=json", NULL };
    char*                        off[]  = { "tests", "--shard=2/7",
                                            "--no-shard", "--shard-env",
                                            "--list=text", NULL };
    char*                        bad[4][3] =
    {
        { "tests", "--shard=8/7", NULL },
        { "tests", "--shard-by=size", NULL },
        { "tests", "--list=xml", NULL },
        { "tests", "--shard=", NULL }
    };
    FILE* const                  quiet  = d_tests_test_suite_scratch();

    d_test_suite_options_init(&options);
    options.stream = quiet;
    D_TEST_REQUIRE(d_test_suite_options_parse(&options, 5, good) == 0);
    D_TEST_REQUIRE(strcmp(options.shard, "2/7") == 0);
    D_TEST_REQUIRE(options.shard_by == D_TEST_SUITE_SHARD_BY_TIME);
    D_TEST_REQUIRE(!options.shard_env);
    D_TEST_REQUIRE(options.list);
    D_TEST_REQUIRE(options.list_format == D_TEST_SUITE_LIST_JSON);
    d_test_suite_options_init(&options);
    options.stream = quiet;
    D_TEST_REQUIRE(d_test_suite_options_parse(&options, 5, off) == 0);
    D_TEST_REQUIRE(options.shard == NULL);
    D_TEST_REQUIRE(options.shard_env);
    D_TEST_REQUIRE(options.list_format == D_TEST_SUITE_LIST_TEXT);

    for (size_t i = 0; i < 4u; i++)
    {
        d_test_suite_options_init(&options);
        options.stream = quiet;
        D_TEST_REQUIRE(d_test_suite_options_parse(&options, 2, bad[i]) == -1);
    }

    if (quiet)
    {
        (void)fclose(quiet);
    }

    return true;
}
