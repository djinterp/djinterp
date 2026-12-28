/*******************************************************************************
* djinterp [test]                                        test_suite_tests_jobs.c
*
* test_suite.h's suite, section 25, and test_jobs.h: a run's tests side by
* side. How many jobs a run takes and why it takes one; the flags; and, where
* worker processes are built, a run in a pool and with a child for each test:
* the same verdicts as one at a time, a crash and a test past its limit
* ending one test each, a serial test, a teardown's failure, a stop, and the
* report in the run's order or as the tests end; and, where worker threads
* are built, a run in threads: the same verdicts, each thread's own state,
* the process's things refused to a test beside others and a serial test's to
* use, and a run asking for leak checks moved to worker processes.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_jobs.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf, remove
#include <stdlib.h>  // free, abort
#include <string.h>  // strcmp, strstr


// D_INTERNAL_TESTS_JOBS_INSIDE
//   constant: 1 where a run inside a test takes worker processes: forks,
// which Windows has none of; its workers are the program run again, which a
// run inside a test cannot take. 0 elsewhere.
#if ( D_TEST_SUITE_HAS_JOBS &&                                                \
      !defined(_WIN32) )
    #define D_INTERNAL_TESTS_JOBS_INSIDE 1
#else
    #define D_INTERNAL_TESTS_JOBS_INSIDE 0
#endif  // the platform forks

// D_INTERNAL_TESTS_JOBS_NONE
//   constant: why a test of worker processes run inside it skips.
#if D_TEST_SUITE_HAS_JOBS
    #define D_INTERNAL_TESTS_JOBS_NONE                                         \
        "a run inside a test takes no worker processes on Windows"
#else
    #define D_INTERNAL_TESTS_JOBS_NONE "no worker processes in this build"
#endif  // D_TEST_SUITE_HAS_JOBS

// D_INTERNAL_TESTS_JOBS_PID
//   macro: the process's id, for the notes that say which process ran a
// test; where a run inside a test takes worker processes, never on Windows.
#if D_TEST_SUITE_HAS_JOBS
    #if !defined(_WIN32)
        // std
        #include <time.h>    // nanosleep, struct timespec
        // posix
        #include <unistd.h>  // getpid

        #define D_INTERNAL_TESTS_JOBS_PID() ((long)getpid())
    #endif  // !_WIN32
#endif  // D_TEST_SUITE_HAS_JOBS

/*
d_tests_test_suite_jobs_count
  How many jobs a run takes.
  Tests the following:
  - the machine has a core at least
  - one job by default, and no reason; no options, one
  - four asked: four, a pool, where a run inside a test takes worker
    processes; else one, with a reason (on Windows, that it is inside a
    test)
  - the machine's cores asked: as many, at most 256; 300 asked: 256
  - a listing, a list of probes and --break take one, saying why
  - threads: four where they are built; else one, saying why; under
    LeakSanitizer, worker processes where a run inside a test takes them,
    else one, saying why either way
  - threads with leak checks or isolation: worker processes where a run
    inside a test takes them, else one, saying why either way
*/
bool
d_tests_test_suite_jobs_count(void)
{
    struct dj_test_suite_options options;
    char                         why[160] = {0};
    int                          mode     = -1;
    const size_t                 cores    = d_test_cores();
    // under LeakSanitizer, a thread run takes worker processes
    const bool                   moved    =
        ( (D_TEST_SUITE_HAS_JOB_THREADS) &&
          (d_test_leak_checker() == D_TEST_LEAK_LSAN) );

    D_TEST_EXPECT(cores >= 1u);

    // one, by default
    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.jobs == 1u);
    D_TEST_EXPECT(d_test_jobs(&options,
                              &mode,
                              why,
                              sizeof(why)) == 1u);
    D_TEST_EXPECT(why[0] == '\0');
    D_TEST_EXPECT(d_test_jobs(NULL,
                              NULL,
                              NULL,
                              0u) == 1u);

    // four
    options.jobs = 4u;

    if (D_INTERNAL_TESTS_JOBS_INSIDE)
    {
        D_TEST_EXPECT(d_test_jobs(&options,
                                  &mode,
                                  why,
                                  sizeof(why)) == 4u);
        D_TEST_EXPECT( (mode == D_TEST_JOBS_POOL) &&
                       (why[0] == '\0') );

        // the cores, and more than the most
        options.jobs = D_TEST_JOBS_CORES;
        D_TEST_EXPECT(d_test_jobs(&options,
                                  NULL,
                                  NULL,
                                  0u) == ( (cores > 256u) ? 256u : cores ));
        options.jobs = 300u;
        D_TEST_EXPECT(d_test_jobs(&options,
                                  NULL,
                                  NULL,
                                  0u) == 256u);
        options.jobs = 4u;
    }
    else
    {
        D_TEST_EXPECT(d_test_jobs(&options,
                                  &mode,
                                  why,
                                  sizeof(why)) == 1u);
        D_TEST_EXPECT(why[0] != '\0');
        D_TEST_EXPECT( (!D_TEST_SUITE_HAS_JOBS) ||
                       (strstr(why, "inside a test") != NULL) );
    }

    // a listing, the probes' list and the debugger take one, saying why
    options.list = true;
    D_TEST_EXPECT(d_test_jobs(&options,
                              NULL,
                              why,
                              sizeof(why)) == 1u);
    D_TEST_EXPECT(strstr(why, "listing") != NULL);
    options.list        = false;
    options.list_probes = true;
    D_TEST_EXPECT(d_test_jobs(&options,
                              NULL,
                              why,
                              sizeof(why)) == 1u);
    D_TEST_EXPECT(why[0] != '\0');
    options.list_probes = false;
    options.break_on    = D_TEST_SUITE_BREAK_ALWAYS;
    D_TEST_EXPECT(d_test_jobs(&options,
                              NULL,
                              why,
                              sizeof(why)) == 1u);
    D_TEST_EXPECT(strstr(why, "--break") != NULL);
    options.break_on = D_TEST_SUITE_BREAK_NEVER;

    // threads, built or not; under LeakSanitizer, worker processes
    options.jobs_mode = D_TEST_JOBS_THREAD;
    D_TEST_EXPECT(d_test_jobs(&options,
                              &mode,
                              why,
                              sizeof(why)) ==
                  ( ( (D_TEST_SUITE_HAS_JOB_THREADS) &&
                      ( (!moved) ||
                        (D_INTERNAL_TESTS_JOBS_INSIDE) ) ) ? 4u : 1u ));
    D_TEST_EXPECT( (D_TEST_SUITE_HAS_JOB_THREADS) ||
                   (strstr(why, "thread") != NULL) );
    D_TEST_EXPECT( (!moved) ||
                   (strstr(why, "LeakSanitizer") != NULL) );
    D_TEST_EXPECT(mode == ( ( (moved) &&
                              (D_INTERNAL_TESTS_JOBS_INSIDE) )
                                ? D_TEST_JOBS_POOL
                                : D_TEST_JOBS_THREAD ));

    // what threads cannot keep apart: worker processes, or one job
    options.leak_check = true;
    mode               = -1;

    if (D_TEST_SUITE_HAS_JOB_THREADS)
    {
        D_TEST_EXPECT(d_test_jobs(&options,
                                  &mode,
                                  why,
                                  sizeof(why)) ==
                      ( (D_INTERNAL_TESTS_JOBS_INSIDE) ? 4u : 1u ));
        D_TEST_EXPECT(strstr(why, "leak checks") != NULL);
        D_TEST_EXPECT( (!D_INTERNAL_TESTS_JOBS_INSIDE) ||
                       (mode == D_TEST_JOBS_POOL) );
        options.leak_check   = false;
        options.timeout_mode = D_TEST_SUITE_TIMEOUT_ISOLATE;
        D_TEST_EXPECT(d_test_jobs(&options,
                                  &mode,
                                  why,
                                  sizeof(why)) ==
                      ( (D_INTERNAL_TESTS_JOBS_INSIDE) ? 4u : 1u ));
        D_TEST_EXPECT(strstr(why, "isolation") != NULL);
        options.timeout_mode = D_TEST_SUITE_TIMEOUT_AFTER;
    }

    options.leak_check = false;

    return true;
}

/*
d_tests_test_suite_jobs_flags
  The jobs' flags.
  Tests the following:
  - --jobs=N from 1 to 256, and auto for the cores; 0, 257 and a word are
    refused
  - --jobs-mode= auto, pool, child and thread; another word refused
  - --jobs-report= ordered and ended; --jobs-order= longest and run; others
    refused
  - the defaults are the knobs': one, auto, ordered and longest
*/
bool
d_tests_test_suite_jobs_flags(void)
{
    struct dj_test_suite_options options;
    char*                        argv[2] = { "tests", NULL };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.jobs == (size_t)D_INTERNAL_TEST_SUITE_JOBS);
    D_TEST_EXPECT(options.jobs_mode == D_INTERNAL_TEST_SUITE_JOBS_MODE);
    D_TEST_EXPECT(options.jobs_report == D_INTERNAL_TEST_SUITE_JOBS_REPORT);
    D_TEST_EXPECT(options.jobs_order == D_INTERNAL_TEST_SUITE_JOBS_ORDER);
    options.stream = d_tests_test_suite_scratch();

    // how many
    argv[1] = "--jobs=4";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs == 4u);
    argv[1] = "--jobs=auto";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs == (size_t)D_TEST_JOBS_CORES);
    argv[1] = "--jobs=256";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs == 256u);
    argv[1] = "--jobs=0";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--jobs=257";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--jobs=many";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    // how they run
    argv[1] = "--jobs-mode=child";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_mode == D_TEST_JOBS_CHILD);
    argv[1] = "--jobs-mode=thread";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_mode == D_TEST_JOBS_THREAD);
    argv[1] = "--jobs-mode=pool";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_mode == D_TEST_JOBS_POOL);
    argv[1] = "--jobs-mode=auto";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_mode == D_TEST_JOBS_AUTO);
    argv[1] = "--jobs-mode=fibers";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    // how they are told, and handed out
    argv[1] = "--jobs-report=ended";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_report == D_TEST_JOBS_ENDED);
    argv[1] = "--jobs-report=ordered";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_report == D_TEST_JOBS_ORDERED);
    argv[1] = "--jobs-report=live";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);
    argv[1] = "--jobs-order=run";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_order == D_TEST_JOBS_RUN);
    argv[1] = "--jobs-order=longest";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == 0);
    D_TEST_EXPECT(options.jobs_order == D_TEST_JOBS_LONGEST);
    argv[1] = "--jobs-order=shortest";
    D_TEST_EXPECT(d_test_suite_options_parse(&options, 2, argv) == -1);

    if (options.stream)
    {
        (void)fclose(options.stream);
    }

    return true;
}

#if ( D_TEST_SUITE_HAS_JOBS && !defined(_WIN32) )

// the inner tests
//------------------------------------------------------------------------------

// passes, saying which process ran it
static bool
d_internal_tests_jobs_one(void)
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_jobs_two(void)
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

static bool
d_internal_tests_jobs_three(void)
{
    (void)D_TEST_NOTE("ran in %ld",
                      D_INTERNAL_TESTS_JOBS_PID());
    D_TEST_EXPECT(true);

    return true;
}

// fails
static bool
d_internal_tests_jobs_fails(void)
{
    D_TEST_EXPECT(1 + 1 == 3);

    return true;
}

// skips
static bool
d_internal_tests_jobs_skips(void)
{
    D_TEST_SKIP("not here");

    return true;
}

// expected to fail
static bool
d_internal_tests_jobs_expected(void)
{
    D_TEST_XFAIL("issue 9");
    D_TEST_EXPECT(false);

    return true;
}

// runs alone
static bool
d_internal_tests_jobs_alone(void)
{
    D_TEST_EXPECT(true);

    return true;
}

// crashes its worker
static bool
d_internal_tests_jobs_crashes(void)
{
    abort();

    return true;
}

// runs past its limit
static bool
d_internal_tests_jobs_hangs(void)
{
    const struct timespec nap = { 0, 25000000L };

    for (int i = 0; i < 200; i++)
    {
        (void)nanosleep(&nap,
                        NULL);
    }

    D_TEST_EXPECT(true);

    return true;
}

// a block's teardown that fails
static bool
d_internal_tests_jobs_falls(void)
{
    return false;
}

static const struct dj_test_case_spec
dj_internal_tests_jobs_rows[] =
{
    D_TEST_CASE(d_internal_tests_jobs_one, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_two, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_three, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_fails, "fails"),
    D_TEST_CASE(d_internal_tests_jobs_skips, "skips"),
    D_TEST_CASE(d_internal_tests_jobs_expected, "expected to fail"),
    D_TEST_CASE_TAGS(d_internal_tests_jobs_alone, "runs alone", "serial")
};

static const struct dj_test_case_spec
dj_internal_tests_jobs_lost_rows[] =
{
    D_TEST_CASE(d_internal_tests_jobs_crashes, "crashes"),
    D_TEST_CASE_TIMEOUT(d_internal_tests_jobs_hangs, "hangs", 200u),
    D_TEST_CASE(d_internal_tests_jobs_one, "passes after them")
};

static const struct dj_test_case_spec
dj_internal_tests_jobs_after_rows[] =
{
    D_TEST_CASE(d_internal_tests_jobs_two, "passes, its teardown failing")
};

static const struct dj_test_block_spec
dj_internal_tests_jobs_blocks[] =
{
    { "work", "tests that end", dj_internal_tests_jobs_rows, 7u,
      NULL, NULL, NULL, NULL, NULL },
    { "lost", "tests that end their workers", dj_internal_tests_jobs_lost_rows,
      3u, NULL, NULL, NULL, NULL, NULL },
    { "after", "a teardown that fails", dj_internal_tests_jobs_after_rows, 1u,
      NULL, d_internal_tests_jobs_falls, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_jobs_module =
{
    "jobs", "the inner module", dj_internal_tests_jobs_blocks, 3u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_jobs_modules[] = { &dj_internal_tests_jobs_module };

/**
 * @brief Runs the inner module with flags, the report to a scratch file, and
 *        gives back what it wrote.
 *
 * @param[in]  _flags  the flags; `NULL` last.
 * @param[out] _code   receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_jobs_run(
    const char* const* _flags,
    int*               _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[16]    = {NULL};
    int   argc        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_jobs.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--checks";

    for (size_t i = 0; ( (_flags[i]) && (argc < 15) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    *_code = d_test_run_modules(argc,
                                argv,
                                "jobs",
                                dj_internal_tests_jobs_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/**
 * @brief Counts the different processes a report's notes say ran its tests.
 *
 * @param[in] _report  the report.
 * @return how many.
 */
static size_t
d_internal_tests_jobs_processes(
    const char* _report
)
{
    long        seen[64] = {0};
    size_t      count    = 0;
    const char* at       = _report;

    // each note, each process once
    while ( (at) &&
            ( (at = strstr(at, "ran in ")) != NULL ) )
    {
        const long pid = strtol(at + 7,
                                NULL,
                                10);
        bool       new_one = true;

        for (size_t i = 0; i < count; i++)
        {
            new_one = ( (new_one) &&
                        (seen[i] != pid) );
        }

        if ( (new_one) &&
             (count < 64u) )
        {
            seen[count++] = pid;
        }

        at += 7;
    }

    return count;
}

/**
 * @brief The position of a text in a report, or the report's end when it is
 *        not there.
 *
 * @param[in] _report  the report.
 * @param[in] _text    the text.
 * @return its offset.
 */
static size_t
d_internal_tests_jobs_at(
    const char* _report,
    const char* _text
)
{
    const char* const found = strstr(_report,
                                     _text);

    return (found) ? (size_t)(found - _report) : strlen(_report);
}

/*
d_tests_test_suite_jobs_pool
  A pool of workers.
  Tests the following:
  - the verdicts are a serial run's: three passes, a failure, a skip and an
    expected failure, and the serial test's pass; the exit code the same
  - more than one process ran the tests
  - the report is in the run's order
  - a crash fails its test, saying its signal, and a test past its limit is
    killed at it; the test after them still runs, in a new worker
  - a teardown's failure fails the last test its worker ran under it
*/
bool
d_tests_test_suite_jobs_pool(void)
{
    static const char* const serial[] = { "--filter=jobs/work/*", NULL };
    static const char* const pool[]   = { "--filter=jobs/work/*",
                                          "--jobs=3", "--jobs-mode=pool",
                                          NULL };
    static const char* const lost[]   = { "--filter=jobs/lost/*", "--jobs=2",
                                          NULL };
    static const char* const after[]  = { "--filter=jobs/after/*", "--jobs=2",
                                          NULL };
    int                      code_one = 0;
    int                      code     = 0;
    char*                    one      = d_internal_tests_jobs_run(serial,
                                                                  &code_one);
    char*                    report   = d_internal_tests_jobs_run(pool,
                                                                  &code);

    D_TEST_REQUIRE( (one != NULL) &&
                    (report != NULL) );
    D_TEST_EXPECT(code == code_one);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);

    // each verdict, as one at a time gives it
    D_TEST_EXPECT( (d_tests_test_suite_contains(report,
                                                "[PASS] d_internal_tests_jobs_"
                                                "one"))            &&
                   (d_tests_test_suite_contains(report,
                                                "[PASS] d_internal_tests_jobs_"
                                                "three"))          &&
                   (d_tests_test_suite_contains(report,
                                                "[FAIL] d_internal_tests_jobs_"
                                                "fails"))          &&
                   (d_tests_test_suite_contains(report,
                                                "[SKIP] d_internal_tests_jobs_"
                                                "skips"))          &&
                   (d_tests_test_suite_contains(report,
                                                "[XFAIL] d_internal_tests_"
                                                "jobs_expected"))  &&
                   (d_tests_test_suite_contains(report,
                                                "[PASS] d_internal_tests_jobs_"
                                                "alone")) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (4 passed, 1 "
                                              "failed, 2 skipped"));
    D_TEST_EXPECT(d_tests_test_suite_contains(one,
                                              "  tests:   7 (4 passed, 1 "
                                              "failed, 2 skipped"));

    // the workers, and the run's order
    D_TEST_EXPECT(d_internal_tests_jobs_processes(report) >= 2u);
    D_TEST_EXPECT(d_internal_tests_jobs_processes(one) == 1u);
    D_TEST_EXPECT( (d_internal_tests_jobs_at(report, "jobs_one") <
                    d_internal_tests_jobs_at(report, "jobs_two"))    &&
                   (d_internal_tests_jobs_at(report, "jobs_two") <
                    d_internal_tests_jobs_at(report, "jobs_fails"))  &&
                   (d_internal_tests_jobs_at(report, "jobs_fails") <
                    d_internal_tests_jobs_at(report, "jobs_alone")) );
    free(one);
    free(report);

    // a crash and a test past its limit each end one test
    report = d_internal_tests_jobs_run(lost,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "crashed: signal "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "timed out: killed at its 200 "
                                              "ms limit"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] d_internal_tests_jobs_"
                                              "one"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   3 (1 passed, 2 "
                                              "failed"));
    free(report);

    // a teardown's failure, its block's last test's in that worker
    report = d_internal_tests_jobs_run(after,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_jobs_"
                                              "two"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "teardown"));
    free(report);

    return true;
}

/*
d_tests_test_suite_jobs_child
  A child for each test.
  Tests the following:
  - each test has a process of its own
  - the verdicts are a serial run's
*/
bool
d_tests_test_suite_jobs_child(void)
{
    static const char* const child[] = { "--filter=jobs/work/*", "--jobs=2",
                                         "--jobs-mode=child", NULL };
    int                      code    = 0;
    char* const              report  = d_internal_tests_jobs_run(child,
                                                                 &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_internal_tests_jobs_processes(report) == 3u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (4 passed, 1 "
                                              "failed, 2 skipped"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[XFAIL] d_internal_tests_jobs_"
                                              "expected"));
    free(report);

    return true;
}

/*
d_tests_test_suite_jobs_told
  How a jobs run is told, and stopped.
  Tests the following:
  - as the tests end, every test is told, with a serial run's counts
  - handed out in the run's order, the same
  - a stop at the first failure hands out no more: the tests it did not
    reach are not run, and the run fails
*/
bool
d_tests_test_suite_jobs_told(void)
{
    static const char* const ended[] = { "--filter=jobs/work/*", "--jobs=3",
                                         "--jobs-report=ended", NULL };
    static const char* const order[] = { "--filter=jobs/work/*", "--jobs=3",
                                         "--jobs-order=run", NULL };
    static const char* const stop[]  = { "--filter=jobs/work/*", "--jobs=2",
                                         "--jobs-order=run",
                                         "--stop-on-failure", NULL };
    int                      code    = 0;
    char*                    report  = NULL;

    report = d_internal_tests_jobs_run(ended,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (4 passed, 1 "
                                              "failed, 2 skipped"));
    free(report);

    report = d_internal_tests_jobs_run(order,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (4 passed, 1 "
                                              "failed, 2 skipped"));
    free(report);

    // a stop: the first failure hands out no more
    report = d_internal_tests_jobs_run(stop,
                                       &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_jobs_"
                                              "fails"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[NOT RUN] d_internal_tests_"
                                              "jobs_alone"));
    free(report);

    return true;
}

#else

// the runs need worker processes a run inside a test can take, which this
// build has not got, or which on Windows are the program run again
bool
d_tests_test_suite_jobs_pool(void)
{
    D_TEST_SKIP(D_INTERNAL_TESTS_JOBS_NONE);

    return true;
}

bool
d_tests_test_suite_jobs_child(void)
{
    D_TEST_SKIP(D_INTERNAL_TESTS_JOBS_NONE);

    return true;
}

bool
d_tests_test_suite_jobs_told(void)
{
    D_TEST_SKIP(D_INTERNAL_TESTS_JOBS_NONE);

    return true;
}

#endif  // D_TEST_SUITE_HAS_JOBS

#if D_TEST_SUITE_HAS_JOB_THREADS

// the inner tests, in threads
//------------------------------------------------------------------------------

// dj_internal_tests_jobs_here
//   variable: a byte each thread has of its own; its address, in a note,
// says which thread ran a test.
static D_THREAD_LOCAL char dj_internal_tests_jobs_here = 0;

// passes, saying which thread ran it, a worker thread beside others
static bool
d_internal_tests_jobs_mark(void)
{
    (void)D_TEST_NOTE("in thread %p.",
                      (void*)&dj_internal_tests_jobs_here);
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_BESIDE);

    return true;
}

// fails, a check of its own
static bool
d_internal_tests_jobs_mark_fails(void)
{
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_NO_THREAD);

    return true;
}

// a serial test: alone, and the environment its to change
static bool
d_internal_tests_jobs_mark_alone(void)
{
    D_TEST_EXPECT(d_test_jobs_thread() == D_TEST_JOBS_ALONE);
    D_TEST_EXPECT(d_test_setenv("DTEST_JOBS_THREADS",
                                "alone"));

    return true;
}

// beside others: refused the environment and the snapshot redactions, so
// it fails, saying why
static bool
d_internal_tests_jobs_mark_shares(void)
{
    (void)d_test_setenv("DTEST_JOBS_THREADS",
                        "beside");
    (void)d_test_snapshot_redact("beside",
                                 "BESIDE");
    d_test_snapshot_redact_clear();

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_jobs_thread_rows[] =
{
    D_TEST_CASE(d_internal_tests_jobs_mark, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_mark, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_mark, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_mark, "passes"),
    D_TEST_CASE(d_internal_tests_jobs_mark_fails, "fails"),
    D_TEST_CASE_TAGS(d_internal_tests_jobs_mark_alone, "runs alone",
                     "serial"),
    D_TEST_CASE(d_internal_tests_jobs_mark_shares, "refused the environment")
};

static const struct dj_test_block_spec
dj_internal_tests_jobs_thread_blocks[] =
{
    { "work", "tests in threads", dj_internal_tests_jobs_thread_rows, 7u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_jobs_thread_module =
{
    "threads", "the inner module", dj_internal_tests_jobs_thread_blocks, 1u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_jobs_thread_modules[] =
{
    &dj_internal_tests_jobs_thread_module
};

/**
 * @brief Runs the inner module of threads' tests with flags, the report to a
 *        scratch file, and gives back what it wrote.
 *
 * @param[in]  _flags  the flags; `NULL` last.
 * @param[out] _code   receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_jobs_threads_run(
    const char* const* _flags,
    int*               _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[16]    = {NULL};
    int   argc        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_jobs_threads.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--checks";

    for (size_t i = 0; ( (_flags[i]) && (argc < 15) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    *_code = d_test_run_modules(argc,
                                argv,
                                "threads",
                                dj_internal_tests_jobs_thread_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/**
 * @brief Counts the different threads a report's notes say ran its tests,
 *        and whether one of them is this one.
 *
 * @param[in]  _report  the report.
 * @param[out] _here    receives whether this thread ran one.
 * @return how many.
 */
static size_t
d_internal_tests_jobs_threads(
    const char* _report,
    bool*       _here
)
{
    char        seen[16][40];
    char        mine[40] = {0};
    size_t      count    = 0;
    const char* at       = _report;

    (void)snprintf(mine,
                   sizeof(mine),
                   "%p",
                   (void*)&dj_internal_tests_jobs_here);
    *_here = false;

    // each note's thread, each once
    while ( (at) &&
            ( (at = strstr(at, "in thread ")) != NULL ) )
    {
        char   one[40] = {0};
        size_t n       = 0;

        at += 10;

        while ( (at[n] != '\0')  &&
                (at[n] != '.')   &&
                (n + 1u < sizeof(one)) )
        {
            one[n] = at[n];
            n++;
        }

        bool new_one = true;

        for (size_t i = 0; i < count; i++)
        {
            new_one = ( (new_one) &&
                        (strcmp(seen[i], one) != 0) );
        }

        if ( (new_one) &&
             (count < 16u) )
        {
            memcpy(seen[count++],
                   one,
                   sizeof(one));
        }

        *_here = ( (*_here) ||
                   (strcmp(one, mine) == 0) );
    }

    return count;
}

/*
d_tests_test_suite_jobs_threads
  Worker threads.
  Tests the following:
  - the verdicts are a run one at a time's: four passes, a failure, the
    serial test's pass, and the refused test's failure, saying why for the
    environment and the snapshot redactions; the exit code the same
  - more than one thread ran the tests, none of them this one; each knew it
    ran beside others, and the serial test that it ran alone
  - as the tests end, the same counts
  - a run that asks for leak checks takes worker processes, where they are
    built, saying why; else one job, saying why
  - under LeakSanitizer, which checks the whole process, a run that asks for
    threads takes worker processes, where they are built, saying why; else
    one job, saying why; and nothing else here is threads'
*/
bool
d_tests_test_suite_jobs_threads(void)
{
    static const char* const one[]     = { "--filter=threads/work/mark", NULL };
    static const char* const threads[] = { "--jobs=3", "--jobs-mode=thread",
                                           NULL };
    static const char* const ended[]   = { "--jobs=3", "--jobs-mode=thread",
                                           "--jobs-report=ended", NULL };
    static const char* const leaks[]   = { "--filter=threads/work/mark",
                                           "--jobs=2", "--jobs-mode=thread",
                                           "--leak-check", NULL };
    int                      code      = 0;
    bool                     here      = false;
    char*                    report    = d_internal_tests_jobs_threads_run(
                                             threads,
                                             &code);

    D_TEST_REQUIRE(report != NULL);

    // under LeakSanitizer: worker processes, else one job, saying why
    if (d_test_leak_checker() == D_TEST_LEAK_LSAN)
    {
        D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                                  (D_TEST_SUITE_HAS_JOBS)
                                                      ? "jobs:    in worker "
                                                        "processes: "
                                                        "LeakSanitizer"
                                                      : "jobs:    one at a "
                                                        "time: "
                                                        "LeakSanitizer"));
        free(report);

        return true;
    }

    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (5 passed, 2 "
                                              "failed"));
    D_TEST_EXPECT( (d_tests_test_suite_contains(report,
                                                "[PASS] d_internal_tests_jobs_"
                                                "mark_alone"))   &&
                   (d_tests_test_suite_contains(report,
                                                "[FAIL] d_internal_tests_jobs_"
                                                "mark_shares"))  &&
                   (d_tests_test_suite_contains(report,
                                                "it changes the environment, "
                                                "which is the whole "
                                                "process's"))    &&
                   (d_tests_test_suite_contains(report,
                                                "it adds a snapshot "
                                                "redaction"))    &&
                   (d_tests_test_suite_contains(report,
                                                "it clears the snapshot "
                                                "redactions")) );

    // the threads: two at least, not this one
    D_TEST_EXPECT(d_internal_tests_jobs_threads(report,
                                                &here) >= 2u);
    D_TEST_EXPECT(!here);
    free(report);

    // one at a time: this thread, no worker
    report = d_internal_tests_jobs_threads_run(one,
                                               &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    free(report);

    // as they end
    report = d_internal_tests_jobs_threads_run(ended,
                                               &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  tests:   7 (5 passed, 2 "
                                              "failed"));
    free(report);

    // leak checks: the whole process's
    report = d_internal_tests_jobs_threads_run(leaks,
                                               &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              (D_TEST_SUITE_HAS_JOBS)
                                                  ? "jobs:    in worker "
                                                    "processes: leak checks"
                                                  : "jobs:    one at a time: "
                                                    "leak checks"));
    free(report);

    return true;
}

#else

// the run needs worker threads, which this build has not got
bool
d_tests_test_suite_jobs_threads(void)
{
    D_TEST_SKIP("no worker threads in this build (D_CFG_TEST_JOBS_THREADS)");

    return true;
}


#endif  // D_TEST_SUITE_HAS_JOB_THREADS
