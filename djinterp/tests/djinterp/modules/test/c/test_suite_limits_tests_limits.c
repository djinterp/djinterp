/*******************************************************************************
* djinterp [test]                               test_suite_limits_tests_limits.c
*
* The test_suite_limits suite: the watchdog, which this file meets in a child
* process of its own, since it ends the process it watches; and isolation,
* each test of an inner suite run in a child process.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_limits_tests_limits.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_limits_tests.h"  // corresponding header
// std
#include <signal.h>  // SIGABRT, SIGTRAP
#include <stdio.h>   // FILE, tmpfile, snprintf, fopen, fread
#include <stdlib.h>  // abort, free, malloc
#include <string.h>  // strstr, memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_dir_exists
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t
#if !defined(_WIN32)
    // posix, for the watchdog's case, which meets it in a child process
    #include <errno.h>     // errno, EINTR
    #include <poll.h>      // poll
    #include <sys/wait.h>  // waitpid, WIFEXITED, WEXITSTATUS
    #include <unistd.h>    // fork, pipe, dup2, close, read, _exit
#endif  // !defined(_WIN32)
// valgrind
#if defined(__has_include)
    #if __has_include(<valgrind/memcheck.h>)
        #include <valgrind/memcheck.h>  // VALGRIND_DISABLE_ERROR_REPORTING
        #define D_INTERNAL_TESTS_LEAK_QUIET 1
    #endif  // <valgrind/memcheck.h>
#endif  // __has_include

// D_INTERNAL_TESTS_LEAK_QUIET_BEGIN, D_INTERNAL_TESTS_LEAK_QUIET_END
//   macro: under valgrind, the leak this suite makes on purpose is counted
// but not reported, so it is no error of the program's; elsewhere nothing.
#if defined(D_INTERNAL_TESTS_LEAK_QUIET)
    #define D_INTERNAL_TESTS_LEAK_QUIET_BEGIN  VALGRIND_DISABLE_ERROR_REPORTING
    #define D_INTERNAL_TESTS_LEAK_QUIET_END    VALGRIND_ENABLE_ERROR_REPORTING
#else
    #define D_INTERNAL_TESTS_LEAK_QUIET_BEGIN  ((void)0)
    #define D_INTERNAL_TESTS_LEAK_QUIET_END    ((void)0)
#endif  // D_INTERNAL_TESTS_LEAK_QUIET

// the inner tests
//------------------------------------------------------------------------------

/**
 * @brief Spins for `_ms` milliseconds, by the clock.
 *
 * @param[in] _ms  how long.
 */
static void
d_internal_tests_test_suite_limits_spin(
    unsigned long _ms
)
{
    const uint64_t started = d_clock_ns();

    while (d_clock_ns() - started < (uint64_t)_ms * 1000000u)
    {
    }

    return;
}

// a test that hangs for ten seconds: past any limit these cases set
static bool
d_internal_tests_test_suite_limits_hang(void)
{
    d_internal_tests_test_suite_limits_spin(10000);
    D_TEST_REQUIRE(true);

    return true;
}

static bool
d_internal_tests_test_suite_limits_quick(void)
{
    D_TEST_REQUIRE(2 + 2 == 4);

    return true;
}

static bool
d_internal_tests_test_suite_limits_crash(void)
{
    D_TEST_REQUIRE(true);
    abort();
}

static bool
d_internal_tests_test_suite_limits_says(void)
{
    D_TEST_NOTE("noted %d",
                7);
    D_TEST_EXPECT(1 > 2);

    return true;
}

static bool
d_internal_tests_test_suite_limits_three(void)
{
    D_TEST_REQUIRE(1);
    D_TEST_REQUIRE(2);
    D_TEST_REQUIRE(3);

    return true;
}

static bool
d_internal_tests_test_suite_limits_skips(void)
{
    D_TEST_SKIP("in the child");

    return true;
}

// the fixtures
//------------------------------------------------------------------------------

/**
 * @brief The C library's own temporary file; Microsoft's runtime is given
 *        tmpfile_s, since it deprecates tmpfile (C4996), which /sdl makes an
 *        error.
 *
 * @return the stream, or `NULL`.
 */
static FILE*
d_internal_tests_test_suite_limits_scratch(void)
{
#if defined(_MSC_VER)
    FILE* stream = NULL;

    // tmpfile_s answers with the reason; the stream is NULL on failure
    if (tmpfile_s(&stream) != 0)
    {
        return NULL;
    }

    return stream;
#else
    return tmpfile();
#endif  // _MSC_VER
}

// dj_internal_tests_test_suite_limits_leaks
//   variable: whether the next inner run checks its tests for leaks.
static bool dj_internal_tests_test_suite_limits_leaks = false;

/**
 * @brief Runs a module in a quiet inner suite, under a time limit's mode,
 *        and gives back its report, which the caller frees.
 *
 * @param[in]  _module    the module.
 * @param[in]  _mode      the options' timeout_mode.
 * @param[in]  _fn        a listener for check_failed; may be `NULL`.
 * @param[in]  _context   its context.
 * @param[out] _summary   the run's summary.
 * @return the report, or `NULL`.
 */
static char*
d_internal_tests_test_suite_limits_run(
    const struct dj_test_module_spec* _module,
    int                               _mode,
    dj_test_listener_fn               _fn,
    void*                             _context,
    struct dj_test_summary*           _summary
)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_suite* const  suite   = d_test_suite_new();
    FILE* const                  stream  =
        d_internal_tests_test_suite_limits_scratch();
    char*                        text    = NULL;
    long                         length  = 0;

    if ( (!suite) ||
         (!stream) )
    {
        d_test_suite_free(suite);

        if (stream)
        {
            fclose(stream);
        }

        return NULL;
    }

    d_test_suite_options_init(&options);
    options.stream       = stream;
    options.color        = D_TEST_SUITE_COLOR_NEVER;
    options.timeout_mode = _mode;
    options.leak_check   = dj_internal_tests_test_suite_limits_leaks;
    d_test_suite_set_options(suite,
                             &options);

    if (_fn)
    {
        (void)d_test_suite_on(suite,
                              D_TEST_EVENT_CHECK_FAILED,
                              _fn,
                              _context);
    }

    (void)d_test_suite_add_module(suite,
                                  _module);
    (void)d_test_suite_run(suite,
                           _summary);
    d_test_suite_free(suite);

    length = ftell(stream);

    if ( (length >= 0) &&
         (fseek(stream,
                0L,
                SEEK_SET) == 0) )
    {
        text = (char*)malloc((size_t)length + 1);

        if (text)
        {
            length       = (long)fread(text,
                                       1,
                                       (size_t)length,
                                       stream);
            text[length] = '\0';
        }
    }

    fclose(stream);

    return text;
}

/**
 * @brief Whether a text holds another; `NULL` holds nothing.
 *
 * @param[in] _text  the text.
 * @param[in] _part  what to find.
 * @return `true` when found.
 */
static bool
d_internal_tests_test_suite_limits_has(
    const char* _text,
    const char* _part
)
{
    return ( (_text) &&
             (strstr(_text,
                     _part) != NULL) );
}


//==============================================================================
// 1.  TESTS
//==============================================================================

#if ( D_TEST_SUITE_HAS_WATCHDOG && !defined(_WIN32) )
#if !defined(_WIN32)
    // the case meets the watchdog in a child process: fork's, so never
    // Windows'; said again where check_crt_calls reads it

    /*
    d_tests_test_suite_limits_watchdog_ends
      The watchdog ends a run whose test hangs; it ends the process it is in,
    so a child process of this test's runs the inner suite.
      Tests the following:
      - the child ends with D_TEST_SUITE_EXIT_TIMEOUT, soon after the limit
      - it names the test on stderr, by its module, block and name, with how
        long it ran and its limit
    */
    bool
    d_tests_test_suite_limits_watchdog_ends(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE_TIMEOUT(
                d_internal_tests_test_suite_limits_hang, "hangs", 50)
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "hang", "hangs", rows, 1, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "limits", "the watchdog", blocks, 1, NULL, NULL
        };

        int            fds[2]  = { -1, -1 };
        int            status  = 0;
        char           said[1024] = {0};
        size_t         got     = 0;
        const uint64_t started = d_clock_ns();

        D_TEST_REQUIRE(pipe(fds) == 0);
        fflush(NULL);

        const pid_t child = fork();

        D_TEST_REQUIRE(child >= 0);

        // the child: its stderr the pipe, the inner suite run; the watchdog
        // ends it, else it says so with 9
        if (child == 0)
        {
            struct dj_test_summary summary = {0};

            close(fds[0]);
            (void)dup2(fds[1],
                       2);
            free(d_internal_tests_test_suite_limits_run(
                     &module,
                     D_TEST_SUITE_TIMEOUT_WATCHDOG,
                     NULL,
                     NULL,
                     &summary));
            _exit(9);
        }

        close(fds[1]);

        // what it said, until it closes its end
        for (;;)
        {
            struct pollfd wait_for;

            wait_for.fd      = fds[0];
            wait_for.events  = POLLIN;
            wait_for.revents = 0;

            const int ready = poll(&wait_for,
                                   1,
                                   15000);

            if ( (ready < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            if (ready <= 0)
            {
                break;
            }

            const ssize_t n = read(fds[0],
                                   said + got,
                                   sizeof(said) - 1 - got);

            if (n <= 0)
            {
                break;
            }

            got += (size_t)n;
        }

        close(fds[0]);
        (void)waitpid(child,
                      &status,
                      0);

        D_TEST_REQUIRE(WIFEXITED(status));
        D_TEST_REQUIRE(WEXITSTATUS(status) == D_TEST_SUITE_EXIT_TIMEOUT);
        D_TEST_REQUIRE((d_clock_ns() - started) / 1000000u < 5000u);
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(
                          said,
                          "[TIMEOUT] limits/hang/"
                          "d_internal_tests_test_suite_limits_hang ran"));
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(
                          said,
                          "over its 50 ms limit"));

        return true;
    }

    /*
    d_tests_test_suite_limits_watchdog_quiet
      A watched run whose tests keep to their limits.
      Tests the following:
      - a test within its limit passes, and one with no limit is not watched
      - the run ends, the watchdog's thread joined as the suite is freed
    */
    bool
    d_tests_test_suite_limits_watchdog_quiet(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE_TIMEOUT(
                d_internal_tests_test_suite_limits_quick, "quick", 5000),
            D_TEST_CASE(d_internal_tests_test_suite_limits_three, "unwatched")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "quick", "keeps to its limit", rows, 2, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "watched", "the watchdog, quiet", blocks, 1, NULL, NULL
        };

        struct dj_test_summary summary = {0};
        char* const            report  = d_internal_tests_test_suite_limits_run(
                                             &module,
                                             D_TEST_SUITE_TIMEOUT_WATCHDOG,
                                             NULL,
                                             NULL,
                                             &summary);

        D_TEST_REQUIRE(report != NULL);
        free(report);
        D_TEST_REQUIRE( (summary.tests == 2) &&
                        (summary.tests_failed == 0) );

        return true;
    }
#endif  // !defined(_WIN32)
#else
    bool
    d_tests_test_suite_limits_watchdog_ends(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_TIMEOUT_WATCHDOG, or on "
                    "Windows, where it has no fork to meet it in");

        return true;
    }

    bool
    d_tests_test_suite_limits_watchdog_quiet(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_TIMEOUT_WATCHDOG, or on "
                    "Windows, where it has no fork to meet it in");

        return true;
    }
#endif  // D_TEST_SUITE_HAS_WATCHDOG && !_WIN32

#if D_TEST_SUITE_HAS_ISOLATE
    // dj_tests_test_suite_limits_heard
    //   struct: the failed checks a listener heard.
    struct dj_tests_test_suite_limits_heard
    {
        size_t count;
        char   text[64];
    };

    static int
    d_internal_tests_test_suite_limits_hear(
        void*                               _context,
        const struct dj_test_event_payload* _payload
    )
    {
        struct dj_tests_test_suite_limits_heard* const heard =
            (struct dj_tests_test_suite_limits_heard*)_context;
        const struct dj_test_suite_event_check* const  check =
            (const struct dj_test_suite_event_check*)_payload->context;

        heard->count++;
        (void)snprintf(heard->text,
                       sizeof(heard->text),
                       "%s",
                       check->text);

        return D_TEST_VERDICT_PASS;
    }

    /*
    d_tests_test_suite_limits_isolate_kills
      A test in a child process, past its limit.
      Tests the following:
      - it is killed at its limit, and fails, saying so
      - the run goes on: the test after it runs and passes
    */
    bool
    d_tests_test_suite_limits_isolate_kills(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE_TIMEOUT(
                d_internal_tests_test_suite_limits_hang, "hangs", 50),
            D_TEST_CASE(d_internal_tests_test_suite_limits_quick, "after it")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "kill", "killed", rows, 2, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "isolated", "a child killed", blocks, 1, NULL, NULL
        };

        struct dj_test_summary summary = {0};
        const uint64_t         started = d_clock_ns();
        char* const            report  =
            d_internal_tests_test_suite_limits_run(&module,
                                                   D_TEST_SUITE_TIMEOUT_ISOLATE,
                                                   NULL,
                                                   NULL,
                                                   &summary);

        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(
                          report,
                          "timed out: killed at its 50 ms limit"));
        free(report);
        D_TEST_REQUIRE((d_clock_ns() - started) / 1000000u < 5000u);
        D_TEST_REQUIRE( (summary.tests == 2) &&
                        (summary.tests_failed == 1) );

        return true;
    }

    /*
    d_tests_test_suite_limits_isolate_crash
      A test whose child process crashes.
      Tests the following:
      - it fails, naming the signal, and the run goes on
    */
    bool
    d_tests_test_suite_limits_isolate_crash(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE(d_internal_tests_test_suite_limits_crash, "aborts"),
            D_TEST_CASE(d_internal_tests_test_suite_limits_quick, "after it")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "crash", "crashes", rows, 2, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "isolated", "a child crashed", blocks, 1, NULL, NULL
        };

        struct dj_test_summary summary = {0};
        char                   signal_text[32] = {0};
        char* const            report  =
            d_internal_tests_test_suite_limits_run(&module,
                                                   D_TEST_SUITE_TIMEOUT_ISOLATE,
                                                   NULL,
                                                   NULL,
                                                   &summary);

        (void)snprintf(signal_text,
                       sizeof(signal_text),
                       "crashed: signal %d",
                       SIGABRT);
        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(report,
                                                             signal_text));
        free(report);
        D_TEST_REQUIRE( (summary.tests == 2) &&
                        (summary.tests_failed == 1) );

        return true;
    }

    /*
    d_tests_test_suite_limits_isolate_results
      What a child process sends back.
      Tests the following:
      - its checks are counted, passed and failed, as if it ran here
      - its notes and its skip reach the report
      - a failed check is told to the listeners, with its text
    */
    bool
    d_tests_test_suite_limits_isolate_results(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE(
                d_internal_tests_test_suite_limits_says, "notes, then fails"),
            D_TEST_CASE(
                d_internal_tests_test_suite_limits_three, "three checks"),
            D_TEST_CASE(d_internal_tests_test_suite_limits_skips, "skips")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "results", "sent back", rows, 3, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "isolated", "a child's results", blocks, 1, NULL, NULL
        };

        struct dj_tests_test_suite_limits_heard heard   = {0};
        struct dj_test_summary                  summary = {0};
        char* const                             report  =
            d_internal_tests_test_suite_limits_run(
                &module,
                D_TEST_SUITE_TIMEOUT_ISOLATE,
                d_internal_tests_test_suite_limits_hear,
                &heard,
                &summary);

        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(report,
                                                             "noted 7"));
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(report,
                                                             "in the child"));
        D_TEST_EXPECT(d_internal_tests_test_suite_limits_has(report,
                                                             "1 > 2"));
        free(report);
        D_TEST_REQUIRE( (summary.checks == 4) &&
                        (summary.checks_failed == 1) );
        D_TEST_REQUIRE( (summary.tests_failed == 1) &&
                        (summary.tests_skipped == 1) );
        D_TEST_REQUIRE( (heard.count == 1) &&
                        (strstr(heard.text,
                                "1 > 2") != NULL) );

        return true;
    }

    // the marks are written and read with fopen, off Windows, where no
    // child process runs a test
    #if !defined(_WIN32)
    // dj_internal_tests_test_suite_limits_marks
    //   variable: the outer test's directory, where the inner tests' child
    // processes leave what the parent then reads.
    static char dj_internal_tests_test_suite_limits_marks[1200];

    /**
     * @brief Writes a file in the outer test's directory, from a child.
     *
     * @param[in] _name  the file's name.
     * @param[in] _text  what it holds.
     */
    static void
    d_internal_tests_test_suite_limits_mark(
        const char* _name,
        const char* _text
    )
    {
        char  path[1300] = {0};
        FILE* file       = NULL;

        (void)snprintf(path,
                       sizeof(path),
                       "%s/%s",
                       dj_internal_tests_test_suite_limits_marks,
                       _name);
        file = fopen(path,
                     "wb");

        // a mark that could not be written is missed by the outer test
        if (file)
        {
            (void)fputs(_text,
                        file);
            (void)fclose(file);
        }

        return;
    }

    /**
     * @brief Reads a small file whole.
     *
     * @param[in] _path  the file.
     * @return its text, the caller's to free; or `NULL`.
     */
    static char*
    d_internal_tests_test_suite_limits_read(
        const char* _path
    )
    {
        char         text[1300] = {0};
        FILE* const  file       = fopen(_path,
                                        "rb");

        // no file
        if (!file)
        {
            return NULL;
        }

        const size_t got = fread(text,
                                 1,
                                 sizeof(text) - 1u,
                                 file);

        (void)fclose(file);
        text[got] = '\0';

        char* const copy = (char*)malloc(got + 1u);

        // the copy, when there was room
        if (copy)
        {
            memcpy(copy,
                   text,
                   got + 1u);
        }

        return copy;
    }

    // a cleanup the child runs as its test returns
    static void
    d_internal_tests_test_suite_limits_cleanup(
        void* _context
    )
    {
        (void)_context;
        d_internal_tests_test_suite_limits_mark("cleaned",
                                                "yes");

        return;
    }

    // a test that makes its directory, names it, and crashes
    static bool
    d_internal_tests_test_suite_limits_dir_crash(void)
    {
        const char* const dir = d_test_temp_dir();

        D_TEST_REQUIRE(dir != NULL);
        d_internal_tests_test_suite_limits_mark("dir",
                                                dir);
        abort();
    }

    // a test that hands over a cleanup and returns
    static bool
    d_internal_tests_test_suite_limits_defers(void)
    {
        D_TEST_REQUIRE(d_test_defer(d_internal_tests_test_suite_limits_cleanup,
                                    NULL));

        return true;
    }

    // gives back a new block's address mixed with a key, from a frame of
    // its own, so no word in memory points at the block
    static uintptr_t
    d_internal_tests_test_suite_limits_lose(void)
    {
        unsigned char* volatile block = (unsigned char*)malloc(32u);

        // filled, so the allocation stays
        if (block)
        {
            memset(block,
                   3,
                   32u);
        }

        return ( (uintptr_t)block ^ (uintptr_t)0x5a5a5a5au );
    }

    // a test, in a child process, that loses a block; the child takes it
    // with it as it ends
    static bool
    d_internal_tests_test_suite_limits_leaks_one(void)
    {
        volatile unsigned char area[4096];
        const uintptr_t        lost = d_internal_tests_test_suite_limits_lose();

        // the stack beneath, where the address was, overwritten
        memset((void*)area,
               0,
               sizeof(area));
        D_TEST_REQUIRE(lost != (uintptr_t)0x5a5a5a5au);

        return true;
    }

    #endif  // !defined(_WIN32)

    /*
    d_tests_test_suite_limits_isolate_scope
      A test's scope, in a child process.
      Tests the following:
      - a child that made its directory and crashed leaves none: the parent
        removes it by its name
      - a child's cleanups run in the child as its test returns
    */
    bool
    d_tests_test_suite_limits_isolate_scope(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE(d_internal_tests_test_suite_limits_dir_crash,
                        "makes its directory, then aborts"),
            D_TEST_CASE(d_internal_tests_test_suite_limits_defers,
                        "hands over a cleanup")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "scope", "a child's scope", rows, 2, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "isolated", "a child's scope", blocks, 1, NULL, NULL
        };

        struct dj_test_summary summary  = {0};
        const char* const      outer    = d_test_temp_dir();
        char                   path[1300] = {0};

        D_TEST_REQUIRE(outer != NULL);
        (void)snprintf(dj_internal_tests_test_suite_limits_marks,
                       sizeof(dj_internal_tests_test_suite_limits_marks),
                       "%s",
                       outer);

        free(d_internal_tests_test_suite_limits_run(
                 &module,
                 D_TEST_SUITE_TIMEOUT_ISOLATE,
                 NULL,
                 NULL,
                 &summary));
        D_TEST_REQUIRE( (summary.tests == 2) &&
                        (summary.tests_failed == 1) );

        // the crashed child's directory, by the name it left
        (void)snprintf(path,
                       sizeof(path),
                       "%s/dir",
                       outer);

        char* const dir = d_internal_tests_test_suite_limits_read(path);

        D_TEST_REQUIRE(dir != NULL);
        D_TEST_EXPECT(dir[0] != '\0');
        D_TEST_EXPECT(!d_dir_exists(dir));
        free(dir);

        (void)snprintf(path,
                       sizeof(path),
                       "%s/cleaned",
                       outer);
        D_TEST_EXPECT(d_file_exists(path));

        return true;
    }

    /*
    d_tests_test_suite_limits_isolate_leaks
      Leak checks in a child process.
      Tests the following:
      - a test that loses a block in its child fails there, saying it
        leaked, and the parent reports it
      - with no leak checker, the test passes and the run says it was not
        checked
    */
    bool
    d_tests_test_suite_limits_isolate_leaks(void)
    {
        static const struct dj_test_case_spec rows[] =
        {
            D_TEST_CASE(d_internal_tests_test_suite_limits_leaks_one,
                        "loses a block")
        };
        static const struct dj_test_block_spec blocks[] =
        {
            { "leaks", "a child's leak", rows, 1, NULL, NULL, NULL, NULL }
        };
        static const struct dj_test_module_spec module =
        {
            "isolated", "a child's leak", blocks, 1, NULL, NULL
        };

        struct dj_test_summary summary = {0};
        const bool             checked =
            (d_test_leak_checker() != D_TEST_LEAK_NONE);
        char*                  report  = NULL;

        dj_internal_tests_test_suite_limits_leaks = true;
        D_INTERNAL_TESTS_LEAK_QUIET_BEGIN;
        report = d_internal_tests_test_suite_limits_run(
                     &module,
                     D_TEST_SUITE_TIMEOUT_ISOLATE,
                     NULL,
                     NULL,
                     &summary);
        D_INTERNAL_TESTS_LEAK_QUIET_END;
        dj_internal_tests_test_suite_limits_leaks = false;

        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(summary.tests == 1);
        D_TEST_EXPECT(summary.tests_failed == ((checked) ? 1u : 0u));
        D_TEST_EXPECT(strstr(report,
                             (checked) ? "the test leaked no memory"
                                       : "leaks:   not checked") != NULL);
        free(report);

        return true;
    }
#else
    bool
    d_tests_test_suite_limits_isolate_leaks(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

        return true;
    }

    bool
    d_tests_test_suite_limits_isolate_kills(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

        return true;
    }

    bool
    d_tests_test_suite_limits_isolate_crash(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

        return true;
    }

    bool
    d_tests_test_suite_limits_isolate_results(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

        return true;
    }

    bool
    d_tests_test_suite_limits_isolate_scope(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

        return true;
    }

#endif  // D_TEST_SUITE_HAS_ISOLATE

// breaking into a debugger
//------------------------------------------------------------------------------

#if !defined(_WIN32)
    /**
     * @brief Makes one failing check in a child process, with a suite or
     *        without, the setting always; the child should end at it.
     *
     * @param[in] _with_suite  whether the check is a suite's.
     * @return the child's wait status, or -1 when there was no child.
     */
    static int
    d_internal_tests_test_suite_limits_trapped(
        bool _with_suite
    )
    {
        int status = 0;

        fflush(NULL);

        const pid_t child = fork();

        // no child
        if (child < 0)
        {
            return -1;
        }

        // the child stops at its check; past it, it ends cleanly
        if (child == 0)
        {
            if (_with_suite)
            {
                struct dj_test_suite* const  suite   = d_test_suite_new();
                struct dj_test_suite_options options = {0};

                d_test_suite_options_init(&options);
                options.break_on = D_TEST_SUITE_BREAK_ALWAYS;
                d_test_suite_set_options(suite,
                                         &options);
                (void)d_test_suite_test(suite,
                                        "stops");
                (void)d_test_suite_check(suite,
                                         false,
                                         "stops here",
                                         __FILE__,
                                         __LINE__);
            }
            else
            {
                (void)d_test_suite_set_break_default(
                    D_TEST_SUITE_BREAK_ALWAYS);
                (void)d_test_suite_check(NULL,
                                         false,
                                         "stops here",
                                         __FILE__,
                                         __LINE__);
            }

            _exit(0);
        }

        // its end, waited for through signals
        while ( (waitpid(child,
                         &status,
                         0) < 0) &&
                (errno == EINTR) )
        {
        }

        return status;
    }

    /*
    d_tests_test_suite_limits_break_always
      The debugger stop that does not wait for a debugger.
      Tests the following:
      - always ends a process with no debugger at its first failing check,
        as a breakpoint trap does (SIGTRAP), a suite's check and a check
        made with no suite alike
    */
    bool
    d_tests_test_suite_limits_break_always(void)
    {
        const int with_suite = d_internal_tests_test_suite_limits_trapped(
                                   true);
        const int no_suite   = d_internal_tests_test_suite_limits_trapped(
                                   false);

        D_TEST_REQUIRE( (with_suite != -1) &&
                        (no_suite != -1) );
        D_TEST_EXPECT( (WIFSIGNALED(with_suite)) &&
                       (WTERMSIG(with_suite) == SIGTRAP) );
        D_TEST_EXPECT( (WIFSIGNALED(no_suite)) &&
                       (WTERMSIG(no_suite) == SIGTRAP) );

        return true;
    }
#else
    bool
    d_tests_test_suite_limits_break_always(void)
    {
        D_TEST_SKIP("a trap is read from a child's end, which needs fork");

        return true;
    }


#endif  // !defined(_WIN32)
