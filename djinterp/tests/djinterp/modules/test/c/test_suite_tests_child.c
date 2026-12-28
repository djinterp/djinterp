/*******************************************************************************
* djinterp [test]                                       test_suite_tests_child.c
*
* test_child.h, through test_suite.h's suite: a test's child process, a fork
* or the program run again. Windows' structured exceptions named, and the
* signals they stand for; --child's names; an ending checked by its exception
* code; the program run again for an ending that goes another way in its
* test, which fails the check, saying so; and a runner's workers' calls. The
* suite's other ending checks run in the program run again where it is run
* with --child=exec, and on Windows, as its tests do in workers run again
* when it is run in jobs so.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_child.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <signal.h>  // raise, SIGSEGV, SIGFPE, SIGILL, SIGABRT
#include <stdio.h>   // snprintf
#include <stdlib.h>  // exit, free
#include <string.h>  // strcmp
#if defined(_WIN32)
    // windows
    #include <windows.h>  // RaiseException, EXCEPTION_NONCONTINUABLE
#elif D_TEST_SUITE_HAS_JOBS
    // posix
    #include <unistd.h>  // fork, _exit, pause
#endif  // the platform


// the inner tests' helpers
//------------------------------------------------------------------------------

// crashes as the platform does: an access violation on Windows, SIGSEGV
// elsewhere
static int
d_internal_tests_test_suite_child_crash(void)
{
#if defined(_WIN32)
    RaiseException(0xC0000005ul,
                   EXCEPTION_NONCONTINUABLE,
                   0u,
                   NULL);
#else
    (void)raise(SIGSEGV);
#endif  // _WIN32

    return 0;
}

// leaves with 0, as an expression that ends the process well does
static int
d_internal_tests_test_suite_child_leave(void)
{
    exit(0);
}

// the inner tests
//------------------------------------------------------------------------------

static bool
d_internal_tests_test_suite_child_crashes(void)
{
    (void)D_TEST_EXPECT_SIGNAL(SIGSEGV,
                               d_internal_tests_test_suite_child_crash());
    (void)D_TEST_EXPECT_EXCEPTION_CODE(
              0xC0000005ul,
              d_internal_tests_test_suite_child_crash());
    (void)D_TEST_EXPECT_EXCEPTION_CODE(
              D_TEST_ENDS_ANY,
              d_internal_tests_test_suite_child_crash());
    (void)D_TEST_EXPECT_EXCEPTION_CODE(
              0xC0000094ul,
              d_internal_tests_test_suite_child_crash());

    return true;
}

static bool
d_internal_tests_test_suite_child_strays(void)
{
    // the program run again goes another way here: it never reaches the
    // check, which a fork, a copy of this process, does
    if (d_test_child_again())
    {
        return true;
    }

    (void)D_TEST_EXPECT_EXIT(0,
                             d_internal_tests_test_suite_child_leave());

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_test_suite_child_crash_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_child_crashes,
                "a crash, by its signal and its exception code")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_child_stray_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_child_strays,
                "a check the program run again does not reach")
};

// the tests
//------------------------------------------------------------------------------

/*
d_tests_test_suite_child_names
  Windows' structured exceptions, by name.
  Tests the following:
  - an access violation, a stack overflow and an in-page error stand for
    SIGSEGV; an integer divide by zero and the floating-point exceptions for
    SIGFPE; an illegal or a privileged instruction for SIGILL; a fast fail,
    a corrupted heap and an invalid parameter for SIGABRT; Ctrl+C for SIGINT
  - a breakpoint and an unhandled C++ exception are named
  - a code not in the table has no name and stands for no signal
*/
bool
d_tests_test_suite_child_names(void)
{
    const char* const violation = d_test_exception_name(0xC0000005ul);

    D_TEST_EXPECT( (violation) &&
                   (strcmp(violation,
                           "an access violation") == 0) );
    D_TEST_EXPECT(d_test_exception_signal(0xC0000005ul) == SIGSEGV);
    D_TEST_EXPECT(d_test_exception_signal(0xC00000FDul) == SIGSEGV);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000006ul) == SIGSEGV);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000094ul) == SIGFPE);
    D_TEST_EXPECT(d_test_exception_signal(0xC000008Eul) == SIGFPE);
    D_TEST_EXPECT(d_test_exception_signal(0xC000001Dul) == SIGILL);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000096ul) == SIGILL);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000409ul) == SIGABRT);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000374ul) == SIGABRT);
    D_TEST_EXPECT(d_test_exception_signal(0xC0000417ul) == SIGABRT);
    D_TEST_EXPECT(d_test_exception_signal(0xC000013Aul) == SIGINT);
    D_TEST_EXPECT(d_test_exception_name(0x80000003ul) != NULL);
    D_TEST_EXPECT(d_test_exception_name(0xE06D7363ul) != NULL);
    D_TEST_EXPECT(d_test_exception_name(0x12345678ul) == NULL);
    D_TEST_EXPECT(d_test_exception_signal(0x12345678ul) == 0);

    return true;
}

/*
d_tests_test_suite_child_option
  How a child starts, asked for.
  Tests the following:
  - the default is the configured one: fork, but on Windows
  - --child=exec and --child=fork read into the options; another name is
    refused
  - a runner given the program's arguments can run it again: always on
    Windows, and where the system shows its POSIX calls
  - this run's own process is no child run again; and inside a test, a
    runner's walk keeps to no one test
*/
bool
d_tests_test_suite_child_option(void)
{
    struct dj_test_suite_options options;
    char* again[]  = { "tests", "--child=exec" };
    char* forked[] = { "tests", "--child=fork" };
    char* other[]  = { "tests", "--child=spawn" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.child == D_INTERNAL_TEST_SUITE_CHILD);
    D_TEST_REQUIRE(d_test_suite_options_parse(&options,
                                              2,
                                              again) == 0);
    D_TEST_EXPECT(options.child == D_TEST_CHILD_EXEC);
    D_TEST_REQUIRE(d_test_suite_options_parse(&options,
                                              2,
                                              forked) == 0);
    D_TEST_EXPECT(options.child == D_TEST_CHILD_FORK);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             other) != 0);

#if ( defined(_WIN32) || D_TEST_SUITE_HAS_WATCH )
    D_TEST_EXPECT(d_test_child_can_exec());
#else
    D_TEST_EXPECT(!d_test_child_can_exec());
#endif  // the program can be run again
#if defined(_WIN32)
    D_TEST_EXPECT(d_test_child_how() == D_TEST_CHILD_EXEC);
#endif  // _WIN32
    D_TEST_EXPECT(!d_test_child_again());
    D_TEST_EXPECT(d_test_child_target() == NULL);

    return true;
}

/*
d_tests_test_suite_child_exception
  An ending checked by its exception code.
  Tests the following:
  - a crash meets the signal it stands for everywhere
  - on Windows, its code, any code, and not another: "it ended with an
    access violation (exception 0xC0000005)"
  - elsewhere no child ends by an exception: each code's check fails,
    saying the signal it ended with
*/
bool
d_tests_test_suite_child_exception(void)
{
    struct dj_test_summary summary  = {0};
    int                    code     = 0;
    char                   text[64] = {0};
    char* const            report   = d_tests_test_suite_run_row(
                                          dj_internal_tests_test_suite_child_crash_rows,
                                          NULL,
                                          &summary,
                                          &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 4);
#if defined(_WIN32)
    D_TEST_EXPECT(summary.checks_failed == 1);
    (void)snprintf(text,
                   sizeof(text),
                   "it ended with an access violation (exception "
                   "0xC0000005)");
#else
    D_TEST_EXPECT(summary.checks_failed == 3);
    (void)snprintf(text,
                   sizeof(text),
                   "it ended with signal %d",
                   SIGSEGV);
#endif  // _WIN32
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              text));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "d_internal_tests_test_suite_child_crash() ends with "
                      "exception 0xC0000094"));
    free(report);

    return true;
}

/*
d_tests_test_suite_child_strays
  The program run again for an ending, which goes another way in its test.
  Tests the following:
  - run again (--child=exec, and on Windows), the check fails: "the program
    run again did not reach this check"
  - forked, a copy of the process at the check, it holds
*/
bool
d_tests_test_suite_child_strays(void)
{
    struct dj_test_summary summary = {0};
    int                    code    = 0;
    const bool             again   = (d_test_child_how() ==
                                          D_TEST_CHILD_EXEC);
    char* const            report  = d_tests_test_suite_run_row(
                                         dj_internal_tests_test_suite_child_stray_rows,
                                         NULL,
                                         &summary,
                                         &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 1);
    D_TEST_EXPECT(summary.checks_failed == ((again) ? 1u : 0u));
    D_TEST_EXPECT( (!again) ||
                   (d_tests_test_suite_contains(
                        report,
                        "the program run again did not reach this check")) );
    free(report);

    return true;
}

/*
d_tests_test_suite_child_workers
  A runner's workers' calls, from inside a test.
  Tests the following:
  - inside a test, a run's ordinal is the run's, the same each time
  - this process is no worker run again: d_test_child_worker_for and
    d_test_child_worker say so
  - a run inside a test starts no worker run again
  - how a worker that ended without its result ended: on Windows by its
    exception's name, or in words of its own; elsewhere a worker ended,
    crashed by its signal, killed by SIGKILL, or left without its result
*/
bool
d_tests_test_suite_child_workers(void)
{
    const unsigned run      = d_test_child_run_begins();
    unsigned       ran      = 0u;
    unsigned       part     = 0u;
    int            in       = -1;
    int            out      = -1;
    intptr_t       process  = -1;
    intptr_t       job      = -1;
    long           pid      = 0;
    char           how[96]  = {0};
    char           want[96] = {0};

    D_TEST_EXPECT(run != 0u);
    D_TEST_EXPECT(d_test_child_run_begins() == run);
    D_TEST_EXPECT(!d_test_child_worker_for(&ran,
                                           &part));
    D_TEST_EXPECT(!d_test_child_worker(&ran,
                                       &part,
                                       &in,
                                       &out));
    D_TEST_EXPECT(!d_test_child_worker_start(0u,
                                             &process,
                                             &job,
                                             &pid,
                                             &in,
                                             &out));

#if defined(_WIN32)
    d_test_child_worker_ended((int)0xC0000005u,
                              how,
                              sizeof(how));
    D_TEST_EXPECT(strcmp(how,
                         "crashed: an access violation (exception "
                         "0xC0000005)") == 0);
    d_test_child_worker_ended(3,
                              how,
                              sizeof(how));
    D_TEST_EXPECT(strcmp(how,
                         "its worker ended without its result") == 0);
    (void)want;
#elif D_TEST_SUITE_HAS_JOBS
    {
        // a worker that crashes, one that leaves, and one killed
        const pid_t crashed = fork();

        if (crashed == 0)
        {
            abort();
        }

        D_TEST_REQUIRE(crashed > 0);
        d_test_child_worker_ended(d_test_child_worker_end((intptr_t)crashed,
                                                          -1,
                                                          false),
                                  how,
                                  sizeof(how));
        (void)snprintf(want,
                       sizeof(want),
                       "crashed: signal %d",
                       SIGABRT);
        D_TEST_EXPECT(strcmp(how,
                             want) == 0);

        const pid_t left = fork();

        if (left == 0)
        {
            _exit(3);
        }

        D_TEST_REQUIRE(left > 0);
        d_test_child_worker_ended(d_test_child_worker_end((intptr_t)left,
                                                          -1,
                                                          false),
                                  how,
                                  sizeof(how));
        D_TEST_EXPECT(strcmp(how,
                             "its worker ended without its result") == 0);

        const pid_t hung = fork();

        if (hung == 0)
        {
            for (;;)
            {
                (void)pause();
            }
        }

        D_TEST_REQUIRE(hung > 0);
        d_test_child_worker_ended(d_test_child_worker_end((intptr_t)hung,
                                                          -1,
                                                          true),
                                  how,
                                  sizeof(how));
        (void)snprintf(want,
                       sizeof(want),
                       "crashed: signal %d",
                       SIGKILL);
        D_TEST_EXPECT(strcmp(how,
                             want) == 0);
    }
#else
    (void)how;
    (void)want;
#endif  // the platform

    return true;
}
