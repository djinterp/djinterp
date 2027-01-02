/*******************************************************************************
* djinterp [test]                                       test_suite_tests_probe.c
*
* test_suite.h's suite, section 24, and test_probe.h: capability probes.
* DTest's own probes and their answers; a test's own probe, asked once in a
* run and found by name; the run's forced answers, the deny list over the
* assume list; and the tests a probe keeps from running, by a requires: tag
* on them or their block, or by D_TEST_REQUIRES_PROBE, unsupported before
* their hooks run, or failed for a name no probe has where the run says so;
* and --list-probes.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_probe.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, remove
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen


// D_INTERNAL_TESTS_PROBE_CLANG, D_INTERNAL_TESTS_PROBE_WINDOWS
//   constants: what compiled this unit, and what it is for, as the probes
// should say.
#if defined(__clang__)
    #define D_INTERNAL_TESTS_PROBE_CLANG 1
#else
    #define D_INTERNAL_TESTS_PROBE_CLANG 0
#endif
#if defined(_WIN32)
    #define D_INTERNAL_TESTS_PROBE_WINDOWS 1
#else
    #define D_INTERNAL_TESTS_PROBE_WINDOWS 0
#endif

// the probes
//------------------------------------------------------------------------------

// dj_internal_tests_probe_asks
//   variable: how many times each test probe's question ran.
static unsigned dj_internal_tests_probe_asks[2] = {0u, 0u};

// a capability that is here
static bool
d_internal_tests_probe_here(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    (void)_context;
    dj_internal_tests_probe_asks[0]++;
    (void)snprintf(_why,
                   _size,
                   "%s",
                   "it is here");

    return true;
}

// a capability that is not, saying nothing of why
static bool
d_internal_tests_probe_gone(
    void*  _context,
    char*  _why,
    size_t _size
)
{
    (void)_context;
    (void)_why;
    (void)_size;
    dj_internal_tests_probe_asks[1]++;

    return false;
}

D_TEST_PROBE(d_tests_probe_here, d_internal_tests_probe_here, NULL,
             "a capability that is here")
D_TEST_PROBE(d_tests_probe_gone, d_internal_tests_probe_gone, NULL,
             "a capability that is not")

// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_probe_ran, dj_internal_tests_probe_hooks
//   variables: the inner tests that ran their bodies, and their block's
// before_each runs.
static unsigned dj_internal_tests_probe_ran   = 0u;
static unsigned dj_internal_tests_probe_hooks = 0u;

static bool
d_internal_tests_probe_before(void)
{
    dj_internal_tests_probe_hooks++;

    return true;
}

static bool
d_internal_tests_probe_body(void)
{
    dj_internal_tests_probe_ran++;
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_probe_asked(void)
{
    D_TEST_REQUIRES_PROBE(d_tests_probe_gone);
    dj_internal_tests_probe_ran++;
    D_TEST_EXPECT(false);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_probe_rows[] =
{
    D_TEST_CASE_TAGS(d_internal_tests_probe_body, "it holds",
                     "requires:d_tests_probe_here"),
    { "d_internal_tests_probe_gone_tag", "it does not",
      d_internal_tests_probe_body, 0u, "requires:d_tests_probe_gone", NULL,
      __FILE__, __LINE__ },
    { "d_internal_tests_probe_not_gone", "it does not, as asked",
      d_internal_tests_probe_body, 0u, "fast requires:!d_tests_probe_gone",
      NULL,
      __FILE__,
      __LINE__ },
    { "d_internal_tests_probe_not_here", "it holds, asked not to",
      d_internal_tests_probe_body, 0u, "requires:!d_tests_probe_here",
      NULL,
      __FILE__,
      __LINE__ },
    D_TEST_CASE(d_internal_tests_probe_asked, "asked in its body"),
    { "d_internal_tests_probe_typo", "a name no probe has",
      d_internal_tests_probe_body, 0u, "requires:d_tests_probe_typo", NULL,
      __FILE__, __LINE__ }
};

static const struct dj_test_case_spec
dj_internal_tests_probe_kept_rows[] =
{
    D_TEST_CASE(d_internal_tests_probe_body, "its block asks")
};

static const struct dj_test_block_spec
dj_internal_tests_probe_blocks[] =
{
    { "asks", "tests that ask", dj_internal_tests_probe_rows, 6u,
      NULL, NULL, d_internal_tests_probe_before, NULL, NULL },
    { "kept", "a block that asks", dj_internal_tests_probe_kept_rows, 1u,
      NULL, NULL, d_internal_tests_probe_before, NULL,
      "requires:d_tests_probe_gone" }
};

static const struct dj_test_module_spec
dj_internal_tests_probe_module =
{
    "probed", "the inner module", dj_internal_tests_probe_blocks, 2u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_probe_modules[] = { &dj_internal_tests_probe_module };

/**
 * @brief Runs the inner module with a flag, the report to a scratch file,
 *        every answer forgotten first, and gives back what it wrote.
 *
 * @param[in]  _flag  a flag, or `NULL`.
 * @param[out] _code  receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_probe_run(
    const char* _flag,
    int*        _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[6]     = {NULL};

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_probe.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[0] = "tests";
    argv[1] = output;
    argv[2] = "--color=never";
    argv[3] = "--no-table";
    argv[4] = (char*)((_flag) ? _flag : "--timing");
    dj_internal_tests_probe_asks[0] = 0u;
    dj_internal_tests_probe_asks[1] = 0u;
    dj_internal_tests_probe_ran     = 0u;
    dj_internal_tests_probe_hooks   = 0u;
    (void)d_test_probes_configure(NULL,
                                  NULL,
                                  false);
    d_test_probes_forget();
    *_code = d_test_run_modules(5,
                                argv,
                                "probed",
                                dj_internal_tests_probe_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_probe_built_in
  DTest's own probes.
  Tests the following:
  - every one is found by name, the first d_test_probe_next gives, in the
    documented order, and answers yes or no with a reason
  - the build's facts answer as the build is: what it is for, what
    compiled it, a pointer's width and the byte order
  - here: a file and a link can be made in the temporary directory, which
    tells case apart, and a process can fork, on Linux
*/
bool
d_tests_test_suite_probe_built_in(void)
{
    static const char* const names[] =
    {
        "threads",  "fork",     "isolate",  "ipv4",  "ipv6",  "symlinks",
        "case_sensitive_fs",    "temp_dir", "root",  "terminal",
        "debugger", "windows",  "posix",    "linux", "macos", "bsd",
        "gcc",      "clang",    "msvc",     "x86",   "x86_64", "arm",
        "arm64",    "32bit",    "64bit",    "little_endian", "big_endian"
    };
    const struct dj_test_probe* one   = d_test_probe_next(NULL);
    const unsigned int          word  = 1u;
    const bool                  low   = (*(const unsigned char*)&word == 1u);

    (void)d_test_probes_configure(NULL,
                                  NULL,
                                  false);
    d_test_probes_forget();

    // each in order, answering with a reason
    for (size_t i = 0u; i < sizeof(names) / sizeof(names[0]); i++)
    {
        const char* why = NULL;

        D_TEST_REQUIRE(one != NULL);
        D_TEST_EXPECT(strcmp(one->name,
                             names[i]) == 0);
        D_TEST_EXPECT(d_test_probe_find(names[i]) == one);

        const int answer = d_test_probe_answer(names[i],
                                               &why);

        D_TEST_EXPECT( (answer == D_TEST_PROBE_YES) ||
                       (answer == D_TEST_PROBE_NO) );
        D_TEST_EXPECT( (why != NULL) &&
                       (why[0] != '\0') );
        D_TEST_EXPECT( (one->brief != NULL) &&
                       (one->source == D_TEST_PROBE_ASKED) );
        one = d_test_probe_next(one);
    }

    D_TEST_EXPECT(d_test_probe_holds("64bit") == (sizeof(void*) == 8u));
    D_TEST_EXPECT(d_test_probe_holds("32bit") == (sizeof(void*) == 4u));
    D_TEST_EXPECT(d_test_probe_holds("little_endian") == low);
    D_TEST_EXPECT(d_test_probe_holds("big_endian") == !low);
    D_TEST_EXPECT(d_test_probe_holds("!big_endian") == low);
    D_TEST_EXPECT(d_test_probe_holds("clang") ==
                  (D_INTERNAL_TESTS_PROBE_CLANG != 0));
    D_TEST_EXPECT(d_test_probe_holds("windows") ==
                  (D_INTERNAL_TESTS_PROBE_WINDOWS != 0));
    D_TEST_EXPECT(d_test_probe_holds("isolate") ==
                  (D_TEST_SUITE_HAS_ISOLATE != 0));
    D_TEST_EXPECT(d_test_probe_holds("temp_dir"));
#if defined(__linux__)
    D_TEST_EXPECT(d_test_probe_holds("linux"));
    D_TEST_EXPECT(d_test_probe_holds("posix"));
    D_TEST_EXPECT(d_test_probe_holds("fork"));
    D_TEST_EXPECT(d_test_probe_holds("threads"));
    D_TEST_EXPECT(d_test_probe_holds("symlinks"));
    D_TEST_EXPECT(d_test_probe_holds("case_sensitive_fs"));
    D_TEST_EXPECT(!d_test_probe_holds("macos"));
#endif  // __linux__

    return true;
}

/*
d_tests_test_suite_probe_own
  A test's own probe.
  Tests the following:
  - D_TEST_PROBE enters it as the program starts: found by name, after
    DTest's own in d_test_probe_next's order
  - its question runs once, however often it is asked, until the answers
    are forgotten; a question that says nothing gets a reason
  - d_test_probe_add refuses a second probe of a name, DTest's own among
    them, and a name that is not one; holds a probe made at run time
*/
bool
d_tests_test_suite_probe_own(void)
{
    static struct dj_test_probe late  = { "d_tests_probe_late", NULL,
                                          d_internal_tests_probe_here, NULL,
                                          NULL, 0, 0, { 0 }, false };
    struct dj_test_probe        twin  = { "d_tests_probe_here", NULL, NULL,
                                          NULL, NULL, 0, 0, { 0 }, false };
    struct dj_test_probe        own   = { "ipv6", NULL, NULL, NULL, NULL, 0,
                                          0, { 0 }, false };
    struct dj_test_probe        bad   = { "a b", NULL, NULL, NULL, NULL, 0,
                                          0, { 0 }, false };
    const char*                 why   = NULL;
    bool                        after = false;

    (void)d_test_probes_configure(NULL,
                                  NULL,
                                  false);
    d_test_probes_forget();
    dj_internal_tests_probe_asks[0] = 0u;
    dj_internal_tests_probe_asks[1] = 0u;

    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_here") ==
                  &d_tests_probe_here_probe);

    // after DTest's own, as entered
    for (const struct dj_test_probe* one = d_test_probe_next(NULL);
         one;
         one = d_test_probe_next(one))
    {
        after = (one == &d_tests_probe_here_probe) ? true : after;
    }

    D_TEST_EXPECT(after);
    D_TEST_EXPECT(d_test_probe_holds("d_tests_probe_here"));
    D_TEST_EXPECT(d_test_probe_holds("d_tests_probe_here"));
    D_TEST_EXPECT(!d_test_probe_holds("d_tests_probe_gone"));
    D_TEST_EXPECT(d_test_probe_answer("d_tests_probe_gone",
                                      &why) == D_TEST_PROBE_NO);
    D_TEST_EXPECT( (why) &&
                   (strcmp(why,
                           "it does not hold") == 0) );
    D_TEST_EXPECT( (dj_internal_tests_probe_asks[0] == 1u) &&
                   (dj_internal_tests_probe_asks[1] == 1u) );

    d_test_probes_forget();
    D_TEST_EXPECT(d_test_probe_holds("d_tests_probe_here"));
    D_TEST_EXPECT(dj_internal_tests_probe_asks[0] == 2u);

    D_TEST_EXPECT(!d_test_probe_add(&twin));
    D_TEST_EXPECT(!d_test_probe_add(&own));
    D_TEST_EXPECT(!d_test_probe_add(&bad));
    D_TEST_EXPECT(!d_test_probe_add(NULL));
    D_TEST_EXPECT(d_test_probe_add(&d_tests_probe_here_probe));
    D_TEST_EXPECT(d_test_probe_add(&late));
    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_late") == &late);
    D_TEST_EXPECT(d_test_probe_holds("d_tests_probe_late"));
    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_nothing") == NULL);

    return true;
}

/*
d_tests_test_suite_probe_forced
  The run's forced answers.
  Tests the following:
  - the assume list holds a probe to hold and the deny list not to, before
    its question runs, said as their source and reason
  - the deny list wins where both name a probe
  - a name no probe has answers as the lists say, else no
  - the same lists keep the answers; other lists forget them
*/
bool
d_tests_test_suite_probe_forced(void)
{
    const char* why = NULL;

    d_test_probes_forget();
    D_TEST_REQUIRE(d_test_probes_configure("d_tests_probe_gone gpu",
                                           "d_tests_probe_here, gpu, root",
                                           false));
    dj_internal_tests_probe_asks[0] = 0u;
    dj_internal_tests_probe_asks[1] = 0u;

    D_TEST_EXPECT(d_test_probe_holds("d_tests_probe_gone"));
    D_TEST_EXPECT(!d_test_probe_holds("d_tests_probe_here"));
    D_TEST_EXPECT(!d_test_probe_holds("root"));
    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_gone")->source ==
                  D_TEST_PROBE_ASSUMED);
    D_TEST_EXPECT(d_test_probe_answer("d_tests_probe_here",
                                      &why) == D_TEST_PROBE_NO);
    D_TEST_EXPECT( (why) &&
                   (strcmp(why,
                           "--deny names it") == 0) );
    D_TEST_EXPECT( (dj_internal_tests_probe_asks[0] == 0u) &&
                   (dj_internal_tests_probe_asks[1] == 0u) );
    D_TEST_EXPECT(!d_test_probe_holds("gpu"));
    D_TEST_EXPECT(!d_test_probe_holds("d_tests_probe_unknown"));
    D_TEST_EXPECT(d_test_probe_answer("d_tests_probe_unknown",
                                      &why) == D_TEST_PROBE_NO);
    D_TEST_EXPECT( (why) &&
                   (strcmp(why,
                           "no probe of that name") == 0) );

    D_TEST_REQUIRE(d_test_probes_configure("d_tests_probe_gone gpu",
                                           "d_tests_probe_here, gpu, root",
                                           true));
    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_gone")->source ==
                  D_TEST_PROBE_ASSUMED);

    D_TEST_REQUIRE(d_test_probes_configure("gpu",
                                           NULL,
                                           false));
    D_TEST_EXPECT(d_test_probe_holds("gpu"));
    D_TEST_EXPECT(d_test_probe_find("d_tests_probe_gone")->answer ==
                  D_TEST_PROBE_UNASKED);
    D_TEST_EXPECT(!d_test_probe_holds("d_tests_probe_gone"));
    D_TEST_EXPECT(dj_internal_tests_probe_asks[1] == 1u);

    D_TEST_REQUIRE(d_test_probes_configure(NULL,
                                           NULL,
                                           false));

    return true;
}

/*
d_tests_test_suite_probe_tests
  The tests a probe keeps from running.
  Tests the following:
  - a requires: tag on a test or its block, or D_TEST_REQUIRES_PROBE, that
    does not hold makes the test unsupported, its reason the probe's; with
    a tag, before its block's before_each, and its body does not run
  - requires:!NAME holds where the probe does not
  - a name no probe has is unsupported, or fails with --unknown-probe=fail
  - --assume and --deny change which run; each probe is asked once a run
*/
bool
d_tests_test_suite_probe_tests(void)
{
    int   code   = 0;
    char* report = d_internal_tests_probe_run(NULL,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(dj_internal_tests_probe_ran == 2u);
    D_TEST_EXPECT(dj_internal_tests_probe_hooks == 3u);
    D_TEST_EXPECT( (dj_internal_tests_probe_asks[0] == 1u) &&
                   (dj_internal_tests_probe_asks[1] == 1u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_probe_gone_tag: unsupported: "
                      "requires d_tests_probe_gone: it does not hold"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_probe_not_here: unsupported: "
                      "requires !d_tests_probe_here: it is here"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_probe_asked: unsupported: "
                      "requires d_tests_probe_gone: it does not hold"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_probe_typo: unsupported: requires "
                      "d_tests_probe_typo: no probe of that name"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[PASS] d_internal_tests_probe_not_gone"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "5 unsupported"));
    free(report);

    report = d_internal_tests_probe_run("--unknown-probe=fail",
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[FAIL] d_internal_tests_probe_typo"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "4 unsupported"));
    free(report);

    report = d_internal_tests_probe_run("--assume=d_tests_probe_gone",
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_probe_ran == 4u);
    D_TEST_EXPECT(dj_internal_tests_probe_asks[1] == 0u);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[PASS] d_internal_tests_probe_gone_tag"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_probe_not_gone: unsupported: "
                      "requires !d_tests_probe_gone: --assume names it"));
    free(report);

    report = d_internal_tests_probe_run("--deny=d_tests_probe_here",
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "[PASS] d_internal_tests_probe_not_here"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "unsupported: requires d_tests_probe_here: --deny "
                      "names it"));
    free(report);

    return true;
}

/*
d_tests_test_suite_probe_list
  --list-probes.
  Tests the following:
  - it prints each probe's name, answer and reason, DTest's own and the
    test's, and a name a list holds that no probe has
  - it runs no test
*/
bool
d_tests_test_suite_probe_list(void)
{
    char  here[96] = {0};
    char  gone[96] = {0};
    char  temp[96] = {0};
    int   code     = 0;
    char* report   = d_internal_tests_probe_run("--list-probes",
                                                &code);

    (void)snprintf(here,
                   sizeof(here),
                   "%-18s %-8s %s",
                   "d_tests_probe_here",
                   "yes",
                   "it is here");
    (void)snprintf(gone,
                   sizeof(gone),
                   "%-18s %-8s %s",
                   "d_tests_probe_gone",
                   "no",
                   "it does not hold");
    (void)snprintf(temp,
                   sizeof(temp),
                   "\n%-18s %-8s %s",
                   "temp_dir",
                   "yes",
                   "a file was made");

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT( (dj_internal_tests_probe_ran == 0u) &&
                   (dj_internal_tests_probe_hooks == 0u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "== probes =="));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              temp));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              here));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              gone));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "[PASS]"));
    free(report);

    return true;
}
