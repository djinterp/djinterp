/*******************************************************************************
* djinterp [test]                          test_defaults_limits_tests_limits.cpp
*
*   The test_defaults_limits suite: the watchdog, which this file meets in a
* child process of its own, since it ends the process it watches; and
* isolation, each test of a module run in a child process.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_defaults_limits_tests_limits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp
#include "test_defaults_limits_tests.hpp"  // corresponding header

// std
#include <csignal>   // SIGABRT
#include <cstdio>    // std::fflush, std::snprintf
#include <cstdlib>   // std::abort
#include <fstream>   // std::ifstream, std::ofstream
#include <iterator>  // std::istreambuf_iterator
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "djinterp/c/filesys/file_stat.h"  // d_dir_exists, d_file_exists
#if !defined(_WIN32)
    // posix, for the watchdog's case, which meets it in a child process
    #include <cerrno>      // errno, EINTR
    #include <poll.h>      // poll
    #include <sys/wait.h>  // waitpid, WIFEXITED, WEXITSTATUS
    #include <unistd.h>    // fork, pipe, dup2, close, read, _exit
#endif  // !defined(_WIN32)


NS_DJINTERP
NS_TESTING

namespace
{
    // spin
    //   _ms milliseconds, by the clock.
    void spin(
        unsigned long _ms
    )
    {
        const uint64_t started = d_clock_ns();

        while (d_clock_ns() - started < static_cast<uint64_t>(_ms) * 1000000u)
        {
        }

        return;
    }

    bool lm_hang()
    {
        spin(10000);
        D_TEST_REQUIRE(true);

        return true;
    }

    bool lm_quick()
    {
        D_TEST_REQUIRE(2 + 2 == 4);

        return true;
    }

    bool lm_crash()
    {
        D_TEST_REQUIRE(true);
        std::abort();
    }

    bool lm_says()
    {
        D_TEST_NOTE("noted %d", 7);
        D_TEST_EXPECT(1 > 2);

        return true;
    }

    bool lm_three()
    {
        D_TEST_REQUIRE(1);
        D_TEST_REQUIRE(2);
        D_TEST_REQUIRE(3);

        return true;
    }

    bool lm_skips()
    {
        D_TEST_SKIP("in the child");

        return true;
    }

    bool lm_stops()
    {
        D_TEST_REQUIRE(true);
        d_test_suite_stop(nullptr);

        return true;
    }

    // the outer test's directory, where the children leave what the parent
    // reads
    std::string g_marks;

    // writes a small file in the outer test's directory, from a child
    void mark(
        const char* _name,
        const char* _text
    )
    {
        std::ofstream file(g_marks + "/" + _name,
                           std::ios::binary);

        // a mark that could not be written is missed by the outer test
        file << _text;

        return;
    }

    void lm_cleanup(
        void* _context
    )
    {
        (void)_context;
        mark("cleaned", "yes");

        return;
    }

    // a test that makes its directory, names it, and crashes
    bool lm_dir_crash()
    {
        const char* const dir = d_test_temp_dir();

        D_TEST_REQUIRE(dir != nullptr);
        mark("dir", dir);
        std::abort();
    }

    // a test that hands over a cleanup and returns
    bool lm_defers()
    {
        D_TEST_REQUIRE(d_test_defer(&lm_cleanup, nullptr));

        return true;
    }

    dt::DTestSpec spec(
        const char*   _name,
        bool        (*_fn)(),
        unsigned long _timeout_ms = 0
    )
    {
        dt::DTestSpec s;

        s.name       = _name;
        s.descriptor = "d";
        s.fn         = _fn;
        s.timeout_ms = _timeout_ms;

        return s;
    }

    dt::DModuleSpec of(
        const char*                       _name,
        const char*                       _block,
        const std::vector<dt::DTestSpec>& _tests
    )
    {
        dt::DModuleSpec m; m.name = _name; m.descriptor = "d";
        dt::DBlockSpec  b; b.name = _block; b.descriptor = "";

        b.tests = _tests;
        m.blocks.push_back(b);

        return m;
    }

    // a run's tests, and their lines
    struct outcome
    {
        std::size_t passed  = 0;
        std::size_t failed  = 0;
        std::size_t skipped = 0;
        std::size_t not_run = 0;
        std::size_t checks  = 0;
        std::size_t failed_checks = 0;
        std::string said;
    };

    outcome run_under(
        const dt::DModuleSpec&    _module,
        dt::DTestTimeoutMode      _mode,
        const dt::DTestListeners* _listeners = nullptr
    )
    {
        dt::DTestOptionSet   o = dt::default_test_options();
        dt::DTestRunControl control;
        outcome              out;

        o.timeout_mode    = _mode;
        control.listeners = _listeners;

        const dt::DModuleRun run = dt::run_module_tests(_module, o, control);

        for (const auto& block : run.blocks)
        {
            for (const auto& r : block)
            {
                out.checks        += r.checks;
                out.failed_checks += r.checks_failed;

                if (r.not_run)
                {
                    ++out.not_run;
                }
                else if (r.status == dt::DTestStatus::skipped)
                {
                    ++out.skipped;
                }
                else if (r.status == dt::DTestStatus::failed)
                {
                    ++out.failed;
                }
                else
                {
                    ++out.passed;
                }

                for (const auto& line : r.said)
                {
                    out.said += line;
                    out.said += '\n';
                }
            }
        }

        return out;
    }

    bool has(
        const std::string& _text,
        const char*        _piece
    )
    {
        return (_text.find(_piece) != std::string::npos);
    }

#if ( D_TEST_SUITE_HAS_WATCHDOG && !defined(_WIN32) )
    // the child's run, for the watchdog case
    dt::DModuleSpec g_hung;
#endif  // D_TEST_SUITE_HAS_WATCHDOG && !_WIN32
}

#if ( D_TEST_SUITE_HAS_WATCHDOG && !defined(_WIN32) )
#if !defined(_WIN32)
// the case meets the watchdog in a child process: fork's, so never Windows';
// said again where check_crt_calls reads it

// tests_limits_watchdog_ends
//   a test past its limit ends the run, named, with D_TEST_SUITE_EXIT_TIMEOUT;
// a child process of this test's runs it.
bool tests_limits_watchdog_ends()
{
    int            fds[2]  = { -1, -1 };
    int            status  = 0;
    std::string    said;
    const uint64_t started = d_clock_ns();

    g_hung = of("limits", "hang", { spec("lm_hang", &lm_hang, 50) });

    D_TEST_REQUIRE(::pipe(fds) == 0);
    std::fflush(nullptr);

    const pid_t child = ::fork();

    D_TEST_REQUIRE(child >= 0);

    // the child: its stderr the pipe; the watchdog ends it, else 9
    if (child == 0)
    {
        ::close(fds[0]);
        (void)::dup2(fds[1], 2);
        (void)run_under(g_hung, dt::DTestTimeoutMode::watchdog);
        ::_exit(9);
    }

    ::close(fds[1]);

    for (;;)
    {
        char          buffer[512];
        struct pollfd wait_for;

        wait_for.fd      = fds[0];
        wait_for.events  = POLLIN;
        wait_for.revents = 0;

        const int ready = ::poll(&wait_for, 1, 15000);

        if ( (ready < 0) &&
             (errno == EINTR) )
        {
            continue;
        }

        if (ready <= 0)
        {
            break;
        }

        const ssize_t n = ::read(fds[0], buffer, sizeof(buffer));

        if (n <= 0)
        {
            break;
        }

        said.append(buffer, static_cast<std::size_t>(n));
    }

    ::close(fds[0]);
    (void)::waitpid(child, &status, 0);

    D_TEST_REQUIRE(WIFEXITED(status));
    D_TEST_REQUIRE(WEXITSTATUS(status) == D_TEST_SUITE_EXIT_TIMEOUT);
    D_TEST_REQUIRE((d_clock_ns() - started) / 1000000u < 5000u);
    D_TEST_EXPECT(has(said, "[TIMEOUT] limits/hang/lm_hang ran"));
    D_TEST_EXPECT(has(said, "over its 50 ms limit"));

    return true;
}

// tests_limits_watchdog_quiet
//   a watched run whose tests keep to their limits passes, and ends.
bool tests_limits_watchdog_quiet()
{
    const outcome out = run_under(of("watched", "quick",
                                     { spec("quick", &lm_quick, 5000),
                                       spec("unwatched", &lm_three) }),
                                  dt::DTestTimeoutMode::watchdog);

    D_TEST_REQUIRE( (out.passed == 2) && (out.failed == 0) );

    return true;
}
#endif  // !defined(_WIN32)
#else
bool tests_limits_watchdog_ends()
{
    D_TEST_SKIP("built without D_CFG_TEST_TIMEOUT_WATCHDOG, or on Windows, "
                "where it has no fork to meet it in");

    return true;
}

bool tests_limits_watchdog_quiet()
{
    D_TEST_SKIP("built without D_CFG_TEST_TIMEOUT_WATCHDOG, or on Windows, "
                "where it has no fork to meet it in");

    return true;
}
#endif  // D_TEST_SUITE_HAS_WATCHDOG && !_WIN32

#if D_TEST_SUITE_HAS_ISOLATE
// tests_limits_isolate_kills
//   a child past its limit is killed, and its test fails; the run goes on.
bool tests_limits_isolate_kills()
{
    const uint64_t started = d_clock_ns();
    const outcome  out     = run_under(of("isolated", "kill",
                                          { spec("hangs", &lm_hang, 50),
                                            spec("after", &lm_quick) }),
                                       dt::DTestTimeoutMode::isolate);

    D_TEST_REQUIRE((d_clock_ns() - started) / 1000000u < 5000u);
    D_TEST_REQUIRE( (out.failed == 1) && (out.passed == 1) );
    D_TEST_EXPECT(has(out.said, "timed out: killed at its 50 ms limit"));

    return true;
}

// tests_limits_isolate_crash
//   a child that crashes fails its test, naming the signal.
bool tests_limits_isolate_crash()
{
    char          text[32] = {0};
    const outcome out      = run_under(of("isolated", "crash",
                                          { spec("aborts", &lm_crash),
                                            spec("after", &lm_quick) }),
                                       dt::DTestTimeoutMode::isolate);

    (void)std::snprintf(text, sizeof(text), "crashed: signal %d", SIGABRT);
    D_TEST_REQUIRE( (out.failed == 1) && (out.passed == 1) );
    D_TEST_EXPECT(has(out.said, text));

    return true;
}

// tests_limits_isolate_results
//   a child's checks, notes, skips and stop come back, and are told.
bool tests_limits_isolate_results()
{
    std::size_t        heard = 0;
    std::string        text;
    dt::DTestListeners ls;

    (void)ls.on(D_TEST_EVENT_CHECK_FAILED,
                [&heard, &text](const dj_test_event_payload& _p)
                {
                    ++heard;
                    text = static_cast<const dj_test_suite_event_check*>(
                               _p.context)->text;

                    return D_TEST_VERDICT_PASS;
                });

    const outcome out = run_under(of("isolated", "results",
                                     { spec("says", &lm_says),
                                       spec("three", &lm_three),
                                       spec("skips", &lm_skips),
                                       spec("stops", &lm_stops),
                                       spec("not run", &lm_quick) }),
                                  dt::DTestTimeoutMode::isolate,
                                  &ls);

    D_TEST_EXPECT(has(out.said, "noted 7"));
    D_TEST_EXPECT(has(out.said, "skipped: in the child"));
    D_TEST_EXPECT(has(out.said, "1 > 2"));
    D_TEST_REQUIRE( (out.checks == 5) && (out.failed_checks == 1) );
    D_TEST_REQUIRE( (out.failed == 1) && (out.skipped == 1) &&
                    (out.passed == 2) && (out.not_run == 1) );
    D_TEST_REQUIRE( (heard == 1) && (has(text, "1 > 2")) );

    return true;
}

// tests_limits_isolate_scope
//   a crashed child's directory is removed by its name; a child's cleanups
// run in the child.
bool tests_limits_isolate_scope()
{
    const char* const outer = d_test_temp_dir();

    D_TEST_REQUIRE(outer != nullptr);
    g_marks = outer;

    const outcome out = run_under(of("isolated", "scope",
                                     { spec("crashes", &lm_dir_crash),
                                       spec("defers", &lm_defers) }),
                                  dt::DTestTimeoutMode::isolate);

    D_TEST_REQUIRE( (out.failed == 1) && (out.passed == 1) );

    std::ifstream     named(g_marks + "/dir");
    const std::string dir((std::istreambuf_iterator<char>(named)),
                          std::istreambuf_iterator<char>());

    D_TEST_EXPECT(!dir.empty());
    D_TEST_EXPECT(d_dir_exists(dir.c_str()) == 0);
    D_TEST_EXPECT(d_file_exists((g_marks + "/cleaned").c_str()) != 0);

    return true;
}
#else
bool tests_limits_isolate_kills()
{
    D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

    return true;
}

bool tests_limits_isolate_crash()
{
    D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

    return true;
}

bool tests_limits_isolate_results()
{
    D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

    return true;
}

bool tests_limits_isolate_scope()
{
    D_TEST_SKIP("built without D_CFG_TEST_ISOLATE");

    return true;
}
#endif  // D_TEST_SUITE_HAS_ISOLATE

NS_END  // testing
NS_END  // djinterp
