/*******************************************************************************
* djinterp [test]                              test_defaults_tests_lifecycle.cpp
*
*   The lifecycle tier - what the C++ face's runs do around their tests, as
* the C face's suites do: the listeners and what they are told, the hooks
* of a module and a block and what their failures do, pausing, a test's time
* limit after it returns, the arrays-equal check's count, the JUnit report,
* the developer loop, typed tests and contracts, a test's clock and faults,
* how a test's child starts, and the flags that set them.  Each case runs
* run_module_tests, whose runs it reads, or run_module, with an option set
* whose ostream is a fixed buffer.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_defaults_tests_lifecycle.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.27
*******************************************************************************/
// djinterp
#include "test_defaults_tests.hpp"  // corresponding header

// std
#include <cerrno>   // EACCES, ENOENT
#include <cstdio>   // std::remove
#include <cstdlib>  // std::free, std::malloc
#include <cstring>  // std::memset
#include <fstream>  // std::ifstream, std::ofstream
#include <iterator> // std::istreambuf_iterator
#include <string>   // std::string
#include <thread>   // std::thread
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "djinterp/c/dio.h"                // D_IO_OP_OPEN, d_io_fault_hook
#include "djinterp/c/dstdlib.h"            // d_getenv_dup, d_unsetenv
#include "djinterp/c/dtime.h"              // d_monotonic_time_ns, d_sleep_ms
#include "djinterp/c/filesys/file_desc.h"  // d_file_open, d_file_close_fd
#include "djinterp/c/filesys/file_dir.h"   // d_dir_remove_all
#include "djinterp/c/filesys/file_stat.h"  // d_dir_exists
// re_std
#include "re_std/c/cstdint/dstdint.h"  // uintptr_t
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

// a type with a name of its own, for the typed tests
struct dj_tests_life_named
{
    int value;
};

D_TEST_TYPE_NAME(dj_tests_life_named, "named");

NS_DJINTERP
NS_TESTING

// the C++ face's enums are the C face's constants, value for value
static_assert(static_cast<int>(dt::DTestTimeoutMode::isolate) ==
                  D_TEST_SUITE_TIMEOUT_ISOLATE,
              "DTestTimeoutMode follows D_TEST_SUITE_TIMEOUT_*");
static_assert(static_cast<int>(dt::DTestHookFailure::stop) ==
                  D_TEST_SUITE_HOOK_STOP,
              "DTestHookFailure follows D_TEST_SUITE_HOOK_*");
static_assert(static_cast<int>(dt::DTestPausedTests::omit) ==
                  D_TEST_SUITE_PAUSED_OMIT,
              "DTestPausedTests follows D_TEST_SUITE_PAUSED_*");
static_assert(static_cast<int>(dt::DTestBreak::attached) ==
                  D_TEST_SUITE_BREAK_ATTACHED,
              "DTestBreak follows D_TEST_SUITE_BREAK_*");
static_assert(static_cast<int>(dt::DTestBreak::always) ==
                  D_TEST_SUITE_BREAK_ALWAYS,
              "DTestBreak follows D_TEST_SUITE_BREAK_*");
static_assert(static_cast<int>(dt::DTestKeepTemp::failed) ==
                  D_TEST_SUITE_KEEP_TEMP_FAILED,
              "DTestKeepTemp follows D_TEST_SUITE_KEEP_TEMP_*");

namespace
{
    // held
    //   a fixed c/util/ostream stream over a buffer, NUL-terminated, so a
    // test reads what reached it as a string.
    struct held
    {
        ::dj_ostream       os;
        ::dj_ostream_fixed fixed;
        char               text[65536];

        held()
        {
            std::memset(this, 0, sizeof(*this));
            (void)d_ostream_init_fixed(&os, &fixed, text, sizeof(text), 1);
        }

        std::string read()
        {
            (void)d_ostream_flush(&os);

            return std::string(text);
        }
    };

    bool has(
        const std::string& _text,
        const char*        _piece
    )
    {
        return (_text.find(_piece) != std::string::npos);
    }

    // what the hooks and tests did, and what the hooks answer
    struct life
    {
        int  setups;
        int  teardowns;
        int  befores;
        int  afters;
        int  ran;
        bool setup_ok;
        bool teardown_ok;
        bool before_ok;
        bool after_ok;
    };

    life g_life;

    void life_reset()
    {
        std::memset(&g_life, 0, sizeof(g_life));
        g_life.setup_ok    = true;
        g_life.teardown_ok = true;
        g_life.before_ok   = true;
        g_life.after_ok    = true;
    }

    bool lf_setup()    { ++g_life.setups;    return g_life.setup_ok; }
    bool lf_teardown() { ++g_life.teardowns; return g_life.teardown_ok; }
    bool lf_before()   { ++g_life.befores;   return g_life.before_ok; }
    bool lf_after()    { ++g_life.afters;    return g_life.after_ok; }

    bool lf_pass()
    {
        ++g_life.ran;
        D_TEST_REQUIRE(1 + 1 == 2);

        return true;
    }

    bool lf_fail()
    {
        ++g_life.ran;
        D_TEST_EXPECT(1 + 1 == 3);

        return true;
    }

    // the debugger stop a test's checks see, read and given back
    int g_break_seen = -1;

    // the directory a scoped test was given, and whether it saw its variable
    std::string g_scope_dir;
    bool        g_scope_env = false;

    bool lf_scoped()
    {
        ++g_life.ran;

        const char* const dir = d_test_temp_dir();

        g_scope_dir = (dir != nullptr) ? dir : "";
        D_TEST_REQUIRE(dir != nullptr);
        D_TEST_REQUIRE(d_test_setenv("DTEST_SCOPE_CPP", "in"));

        char* value = nullptr;

        g_scope_env = ( (d_getenv_dup("DTEST_SCOPE_CPP", &value) == 0) &&
                        (std::string(value) == "in") );
        std::free(value);

        return true;
    }

    bool lf_scoped_fails()
    {
        (void)lf_scoped();
        D_TEST_EXPECT(1 + 1 == 3);

        return true;
    }

    // a lost block's address, mixed so no word points at it while a leak
    // checker looks; 0 for none
    uintptr_t g_leaked = 0u;

    // the key it is mixed with
    const uintptr_t g_leak_key = 0x5a5a5a5au;

    // allocates a block and gives back its mixed address, from a frame of
    // its own
    uintptr_t lf_lose_block()
    {
        unsigned char* volatile block =
            static_cast<unsigned char*>(std::malloc(48u));

        // filled, so the allocation stays
        if (block != nullptr)
        {
            std::memset(block,
                        7,
                        48u);
        }

        return (reinterpret_cast<uintptr_t>(block) ^ g_leak_key);
    }

    // overwrites the stack below the caller, where the address was
    void lf_scrub()
    {
        volatile unsigned char area[4096];

        std::memset(const_cast<unsigned char*>(area),
                    0,
                    sizeof(area));
    }

    bool lf_frees()
    {
        ++g_life.ran;

        void* const kept = std::malloc(16u);

        D_TEST_REQUIRE(kept != nullptr);
        std::free(kept);

        return true;
    }

    bool lf_leaks()
    {
        ++g_life.ran;
        g_leaked = lf_lose_block();
        lf_scrub();
        D_TEST_REQUIRE(g_leaked != g_leak_key);

        return true;
    }

    bool lf_break_seen()
    {
        ++g_life.ran;
        g_break_seen = d_test_suite_set_break_default(
                           D_TEST_SUITE_BREAK_NEVER);
        (void)d_test_suite_set_break_default(g_break_seen);

        return true;
    }

    bool lf_skip()
    {
        ++g_life.ran;
        D_TEST_SKIP("not today");

        return true;
    }

    bool lf_pause()
    {
        ++g_life.ran;
        d_test_suite_pause(nullptr);
        D_TEST_REQUIRE(d_test_suite_paused(nullptr));

        return true;
    }

    bool lf_slow()
    {
        const uint64_t started = d_clock_ns();

        ++g_life.ran;

        // thirty milliseconds, by the clock
        while (d_clock_ns() - started < 30000000u)
        {
        }

        D_TEST_REQUIRE(true);

        return true;
    }

    bool lf_arrays()
    {
        const int a[4] = { 1, 2, 3, 4 };
        const int b[4] = { 1, 9, 9, 4 };

        D_TEST_EXPECT_ARRAY_EQ(a, b, 4);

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

    // a one-block module of the given tests, with the block's hooks
    dt::DModuleSpec of(
        const char*                       _name,
        const std::vector<dt::DTestSpec>& _tests
    )
    {
        dt::DModuleSpec m; m.name = _name; m.descriptor = "d";
        dt::DBlockSpec  b; b.name = "blk"; b.descriptor = "";

        b.tests = _tests;
        m.blocks.push_back(b);

        return m;
    }

    // a module of three passing tests in a block with every hook
    dt::DModuleSpec hooked()
    {
        dt::DModuleSpec m = of("hooks", { spec("one",   &lf_pass),
                                          spec("two",   &lf_pass),
                                          spec("three", &lf_pass) });

        m.blocks[0].setup       = &lf_setup;
        m.blocks[0].teardown    = &lf_teardown;
        m.blocks[0].before_each = &lf_before;
        m.blocks[0].after_each  = &lf_after;

        return m;
    }

    // the order the selection tests ran in, by number
    std::vector<int> g_sel;

    bool lf_sel_1() { g_sel.push_back(1); D_TEST_REQUIRE(true); return true; }
    bool lf_sel_2() { g_sel.push_back(2); D_TEST_REQUIRE(true); return true; }
    bool lf_sel_3() { g_sel.push_back(3); D_TEST_REQUIRE(true); return true; }
    bool lf_sel_4() { g_sel.push_back(4); D_TEST_REQUIRE(true); return true; }
    bool lf_sel_5() { g_sel.push_back(5); D_TEST_REQUIRE(true); return true; }
    bool lf_sel_6() { g_sel.push_back(6); D_TEST_REQUIRE(true); return true; }

    // the C face's selection suite's inner module, block for block: sel, with
    // blocks a and b of three tests each
    dt::DModuleSpec selection_module()
    {
        dt::DModuleSpec m = of("sel", { spec("a1", &lf_sel_1),
                                        spec("a2", &lf_sel_2),
                                        spec("a3", &lf_sel_3) });
        dt::DBlockSpec  b;

        m.blocks[0].name = "a";
        b.name           = "b";
        b.descriptor     = "";
        b.tests          = { spec("b1", &lf_sel_4),
                             spec("b2", &lf_sel_5),
                             spec("b3", &lf_sel_6) };
        m.blocks.push_back(b);

        return m;
    }

    // a run's counts, as the C face's summary keeps them
    struct counts
    {
        std::size_t passed  = 0;
        std::size_t failed  = 0;
        std::size_t skipped = 0;
        std::size_t not_run = 0;
        std::size_t shown   = 0;
        std::string said;
    };

    counts tally_of(
        const dt::DModuleRun& _run
    )
    {
        counts c;

        for (const auto& block : _run.blocks)
        {
            for (const auto& r : block)
            {
                if (!r.selected)
                {
                    continue;
                }

                ++c.shown;

                if (r.not_run)
                {
                    ++c.not_run;
                }
                else if (r.status == dt::DTestStatus::skipped)
                {
                    ++c.skipped;
                }
                else if (r.status == dt::DTestStatus::failed)
                {
                    ++c.failed;
                }
                else
                {
                    ++c.passed;
                }

                for (const auto& line : r.said)
                {
                    c.said += line;
                    c.said += '\n';
                }
            }
        }

        return c;
    }

    // run one module's tests under options, told to listeners
    counts run_of(
        const dt::DModuleSpec&     _module,
        const dt::DTestOptionSet& _opts,
        const dt::DTestListeners*  _listeners = nullptr
    )
    {
        dt::DTestRunControl control;

        control.listeners = _listeners;
        control.quiet     = !dt::run_listeners(_opts);
        d_test_suite_resume(nullptr);

        return tally_of(dt::run_module_tests(_module, _opts, control));
    }

    // what a listener heard
    struct heard
    {
        std::vector<int>         kinds;
        std::vector<int>         nodes;
        std::vector<std::size_t> ids;
        std::vector<std::string> names;
        std::size_t              passed  = 0;
        std::size_t              failed  = 0;
        std::string              check;
        int                      verdict = D_TEST_VERDICT_PASS;
    };

    int hear(
        heard&                         _h,
        const dj_test_event_payload&   _p
    )
    {
        int         node = -1;
        std::size_t id   = 0;
        std::string name;

        if ( (_p.kind == D_TEST_EVENT_CHECK_FAILED) &&
             (_p.context != nullptr) )
        {
            const auto* check =
                static_cast<const dj_test_suite_event_check*>(_p.context);

            node     = check->node->kind;
            id       = check->node->id;
            name     = check->node->name;
            _h.check = check->text;
        }
        else if (_p.kind == D_TEST_EVENT_SESSION_END)
        {
            const auto* session =
                static_cast<const dj_test_suite_event_session*>(_p.context);

            _h.passed = session->passed;
            _h.failed = session->failed;
        }
        else if (_p.context != nullptr)
        {
            const auto* n =
                static_cast<const dj_test_suite_event_node*>(_p.context);

            node = n->kind;
            id   = n->id;
            name = n->name;
        }

        _h.kinds.push_back(static_cast<int>(_p.kind));
        _h.nodes.push_back(node);
        _h.ids.push_back(id);
        _h.names.push_back(name);

        return _h.verdict;
    }

    // a C listener, as d_test_suite_on binds one
    int hear_c(
        void*                        _context,
        const dj_test_event_payload* _payload
    )
    {
        return hear(*static_cast<heard*>(_context), *_payload);
    }

    void listen_all(
        dt::DTestListeners& _ls,
        heard&              _h
    )
    {
        for (int kind = 0;
             kind < static_cast<int>(D_TEST_EVENT_KIND_COUNT);
             ++kind)
        {
            (void)_ls.on(kind,
                         [&_h](const dj_test_event_payload& _p)
                         {
                             return hear(_h, _p);
                         });
        }
    }

    // options that print to a held buffer, uncoloured
    dt::DTestOptionSet quiet_options(
        held& _out
    )
    {
        dt::DTestOptionSet o = dt::default_test_options();

        o.ostream = &_out.os;
        o.color   = dt::DTestColor::never;
        o.table   = false;

        return o;
    }

    std::string out_path(
        const char* _name
    )
    {
#ifdef D_TEST_OUTPUT_DIR
        return std::string(D_TEST_OUTPUT_DIR) + "/" + _name;
#else
        return std::string("./") + _name;
#endif  // D_TEST_OUTPUT_DIR
    }

    std::string read_file(
        const std::string& _path
    )
    {
        std::ifstream in(_path.c_str(), std::ios::binary);

        return std::string(std::istreambuf_iterator<char>(in),
                           std::istreambuf_iterator<char>());
    }

    bool write_file(
        const std::string& _path,
        const char*        _text
    )
    {
        std::ofstream out(_path.c_str(), std::ios::binary);

        out << _text;
        out.close();

        return !out.fail();
    }
}

// tests_life_listeners
//   a run's listeners hear the C face's alphabet.
bool tests_life_listeners()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    heard               h;
    dt::DTestListeners  ls;
    dt::DModuleSpec     m  = of("life", { spec("pass", &lf_pass),
                                          spec("fail", &lf_fail) });
    dt::DBlockSpec      second;

    second.name = "second";
    second.tests.push_back(spec("skip", &lf_skip));
    m.blocks.push_back(second);
    listen_all(ls, h);
    life_reset();

    ok = D_TD_CHECK(ls.on(static_cast<int>(D_TEST_EVENT_KIND_COUNT),
                          [](const dj_test_event_payload&)
                          {
                              return D_TEST_VERDICT_PASS;
                          }) == 0)                                     && ok;
    ok = D_TD_CHECK(ls.on(-1, &hear_c, &h) == 0)                      && ok;
    ok = D_TD_CHECK(ls.size() ==
                    static_cast<std::size_t>(D_TEST_EVENT_KIND_COUNT)) && ok;
    ok = D_TD_CHECK(dt::run_module(m, "life", nullptr, o, ls) == 1)   && ok;

    // the session brackets the run, with its passed and failed
    ok = D_TD_CHECK(h.kinds.size() == 18u)                             && ok;

    if (h.kinds.size() != 18u)
    {
        return false;
    }

    ok = D_TD_CHECK(h.kinds.front() == D_TEST_EVENT_SESSION_START)    && ok;
    ok = D_TD_CHECK(h.kinds.back() == D_TEST_EVENT_SESSION_END)       && ok;
    ok = D_TD_CHECK( (h.passed == 1) && (h.failed == 1) )             && ok;

    // the module and its first block, by their nodes
    ok = D_TD_CHECK( (h.kinds[1] == D_TEST_EVENT_MODULE_START)  &&
                     (h.nodes[1] == D_TEST_SUITE_NODE_MODULE)   &&
                     (h.names[1] == "life") )                          && ok;
    ok = D_TD_CHECK( (h.kinds[2] == D_TEST_EVENT_MODULE_START)  &&
                     (h.nodes[2] == D_TEST_SUITE_NODE_BLOCK)    &&
                     (h.names[2] == "blk") )                           && ok;

    // a test: start, verdict, end, one id; a failed check inside its test
    ok = D_TD_CHECK( (h.kinds[3] == D_TEST_EVENT_TEST_START)   &&
                     (h.kinds[4] == D_TEST_EVENT_TEST_PASSED)  &&
                     (h.kinds[5] == D_TEST_EVENT_TEST_END)     &&
                     (h.ids[3] == h.ids[5]) )                          && ok;
    ok = D_TD_CHECK( (h.kinds[6] == D_TEST_EVENT_TEST_START)    &&
                     (h.kinds[7] == D_TEST_EVENT_CHECK_FAILED)  &&
                     (h.kinds[8] == D_TEST_EVENT_TEST_FAILED)   &&
                     (h.ids[7] == h.ids[6]) )                          && ok;
    ok = D_TD_CHECK(has(h.check, "1 + 1 == 3"))                        && ok;

    // the blocks end and start; the skipped test; the module ends last
    ok = D_TD_CHECK( (h.kinds[10] == D_TEST_EVENT_MODULE_END) &&
                     (h.ids[10] == h.ids[2]) )                         && ok;
    ok = D_TD_CHECK(h.kinds[13] == D_TEST_EVENT_TEST_SKIPPED)          && ok;
    ok = D_TD_CHECK( (h.kinds[16] == D_TEST_EVENT_MODULE_END) &&
                     (h.nodes[16] == D_TEST_SUITE_NODE_MODULE) )       && ok;

    // a consuming listener keeps the event from the next; off unbinds
    {
        heard              first;
        heard              second_h;
        dt::DTestListeners two;

        first.verdict = D_TEST_VERDICT_CONSUME;

        const std::size_t handle = two.on(D_TEST_EVENT_TEST_START,
                                          &hear_c, &first);

        (void)two.on(D_TEST_EVENT_TEST_START, &hear_c, &second_h);
        (void)run_of(m, o, &two);
        ok = D_TD_CHECK( (first.kinds.size() == 3) &&
                         (second_h.kinds.empty()) )                    && ok;
        ok = D_TD_CHECK(two.off(handle))                               && ok;
        ok = D_TD_CHECK(!two.off(handle))                              && ok;
        (void)run_of(m, o, &two);
        ok = D_TD_CHECK(second_h.kinds.size() == 3)                    && ok;
    }

    // a quiet run tells no one
    {
        heard              none;
        dt::DTestListeners quiet;

        listen_all(quiet, none);
        o.listeners = false;
        (void)run_of(m, o, &quiet);
        ok = D_TD_CHECK(none.kinds.empty())                            && ok;
    }

    return ok;
}

// tests_life_hooks
//   a block's hooks run around it, and each failure acts as the options
// say.
bool tests_life_hooks()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;

    // every hook, each holding
    life_reset();
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.setups == 1) && (g_life.teardowns == 1)  &&
                     (g_life.befores == 3) && (g_life.afters == 3)    &&
                     (g_life.ran == 3) && (c.passed == 3) )            && ok;

    // a failed setup: skipped, naming it, and no teardown; failed; not run
    life_reset();
    g_life.setup_ok = false;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.ran == 0) && (g_life.teardowns == 0) &&
                     (c.skipped == 3) )                                && ok;
    ok = D_TD_CHECK(has(c.said, "setup of block blk failed"))          && ok;

    life_reset();
    g_life.setup_ok = false;
    o.hook_failure  = dt::DTestHookFailure::fail;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.ran == 0) && (c.failed == 3) )            && ok;

    life_reset();
    g_life.setup_ok = false;
    o.hook_failure  = dt::DTestHookFailure::stop;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.ran == 0) && (c.not_run == 3) )           && ok;

    // a failed before_each: skipped; failed; failed, and the run ends
    life_reset();
    g_life.before_ok = false;
    o.hook_failure   = dt::DTestHookFailure::skip;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.ran == 0) && (g_life.afters == 0) &&
                     (c.skipped == 3) )                                && ok;
    ok = D_TD_CHECK(has(c.said, "before_each of block blk failed"))    && ok;

    life_reset();
    g_life.before_ok = false;
    o.hook_failure   = dt::DTestHookFailure::fail;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK(c.failed == 3)                                     && ok;

    life_reset();
    g_life.before_ok = false;
    o.hook_failure   = dt::DTestHookFailure::stop;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (c.failed == 1) && (c.not_run == 2) )             && ok;

    // a failed after_each fails its test; a failed teardown, the last
    life_reset();
    g_life.after_ok = false;
    o.hook_failure  = dt::DTestHookFailure::skip;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK( (g_life.ran == 3) && (c.failed == 3) )            && ok;
    ok = D_TD_CHECK(has(c.said, "after_each of block blk failed"))     && ok;

    life_reset();
    g_life.teardown_ok = false;
    c  = run_of(hooked(), o);
    ok = D_TD_CHECK(c.failed == 1)                                     && ok;
    ok = D_TD_CHECK(has(c.said, "teardown of block blk failed"))       && ok;

    return ok;
}

// tests_life_module_hooks
//   a module's hooks; a lambda's fixture; none after a stop.
bool tests_life_module_hooks()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;
    dt::DModuleSpec     m  = of("set", { spec("one", &lf_pass) });
    dt::DBlockSpec      two;
    int                 fixture = 0;

    two.name = "two";
    two.tests.push_back(spec("two", &lf_pass));
    m.blocks.push_back(two);
    m.setup             = &lf_setup;
    m.teardown          = &lf_teardown;
    m.blocks[0].setup   = [&fixture]() { fixture = 42; return true; };
    m.blocks[1].setup   = &lf_before;

    // the module's, once each; each block's own
    life_reset();
    c  = run_of(m, o);
    ok = D_TD_CHECK( (g_life.setups == 1) && (g_life.teardowns == 1)  &&
                     (g_life.befores == 1) && (fixture == 42)         &&
                     (c.passed == 2) )                                 && ok;

    // a failed module setup guards every block; theirs do not run
    life_reset();
    fixture         = 0;
    g_life.setup_ok = false;
    c  = run_of(m, o);
    ok = D_TD_CHECK( (g_life.ran == 0) && (g_life.befores == 0)  &&
                     (fixture == 0) && (g_life.teardowns == 0)   &&
                     (c.skipped == 2) )                                && ok;
    ok = D_TD_CHECK(has(c.said, "setup of module set failed"))         && ok;

    // a run stopped before a block does not set it up
    dt::DModuleSpec stopping = of("stopping", { spec("fails", &lf_fail) });
    dt::DBlockSpec  later;

    later.name     = "later";
    later.setup    = &lf_setup;
    later.teardown = &lf_teardown;
    later.tests.push_back(spec("later", &lf_pass));
    stopping.blocks.push_back(later);
    o.stop_on_failure = true;
    life_reset();
    c  = run_of(stopping, o);
    ok = D_TD_CHECK( (g_life.setups == 0) && (g_life.teardowns == 0) &&
                     (c.not_run == 1) )                                && ok;

    return ok;
}

// tests_life_pausing
//   a paused run's tests are skipped, "paused", or left out, until resumed.
bool tests_life_pausing()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    dt::DTestListeners  ls;
    counts              c;
    dt::DModuleSpec     m  = of("pause", { spec("pauses", &lf_pause),
                                           spec("paused", &lf_pass) });
    dt::DBlockSpec      resuming;

    resuming.name = "resuming";
    resuming.tests.push_back(spec("resumed", &lf_pass));
    m.blocks.push_back(resuming);

    // a block's start resumes the run
    (void)ls.on(D_TEST_EVENT_MODULE_START,
                [](const dj_test_event_payload& _p)
                {
                    const auto* n =
                        static_cast<const dj_test_suite_event_node*>(
                            _p.context);

                    if (n->kind == D_TEST_SUITE_NODE_BLOCK)
                    {
                        d_test_suite_resume(nullptr);
                    }

                    return D_TEST_VERDICT_PASS;
                });

    life_reset();
    c  = run_of(m, o, &ls);
    ok = D_TD_CHECK( (g_life.ran == 2) && (c.shown == 3) &&
                     (c.skipped == 1) )                                && ok;
    ok = D_TD_CHECK(has(c.said, "skipped: paused"))                    && ok;

    // left out: neither listed nor counted
    life_reset();
    o.paused_tests = dt::DTestPausedTests::omit;
    c  = run_of(m, o, &ls);
    ok = D_TD_CHECK( (g_life.ran == 2) && (c.shown == 2) &&
                     (c.skipped == 0) )                                && ok;
    ok = D_TD_CHECK(!d_test_suite_paused(nullptr))                     && ok;

    return ok;
}

// tests_life_limit
//   a test returning past its limit fails; a row's own limit wins.
bool tests_life_limit()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;
    dt::DModuleSpec     m  = of("limits", { spec("over",   &lf_slow, 5),
                                            spec("within", &lf_slow, 60000),
                                            spec("none",   &lf_slow) });

    o.timeout_mode = dt::DTestTimeoutMode::after;
    o.timeout_ms   = 0;
    c  = run_of(m, o);
    ok = D_TD_CHECK(c.failed == 1)                                     && ok;
    ok = D_TD_CHECK(has(c.said, "over its 5 ms limit"))                && ok;

    o.timeout_ms = 10;
    c  = run_of(m, o);
    ok = D_TD_CHECK(c.failed == 2)                                     && ok;
    ok = D_TD_CHECK(has(c.said, "over its 10 ms limit"))               && ok;

    // run_test holds a row to its own limit
    const dt::DTestRun one = dt::run_test(spec("alone", &lf_slow, 5));

    ok = D_TD_CHECK(one.status == dt::DTestStatus::failed)             && ok;

    return ok;
}

// tests_life_arrays
//   a run's array_diffs reaches the arrays-equal check.
bool tests_life_arrays()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;

    o.array_diffs = 1;
    c  = run_of(of("arrays", { spec("arrays", &lf_arrays) }), o);
    ok = D_TD_CHECK(c.failed == 1)                                     && ok;
    ok = D_TD_CHECK(has(c.said, "2 of 4 elements differ: [1] "))       && ok;
    ok = D_TD_CHECK(has(c.said, "; ..."))                              && ok;

    o.array_diffs = 8;
    c  = run_of(of("arrays", { spec("arrays", &lf_arrays) }), o);
    ok = D_TD_CHECK(!has(c.said, "; ..."))                             && ok;

    return ok;
}

// tests_life_break
//   the run's break_on is the debugger stop its tests' checks see, and the
// one before it is given back after.
bool tests_life_break()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;
    const int           was = d_test_suite_set_break_default(
                                  D_TEST_SUITE_BREAK_NEVER);

    (void)d_test_suite_set_break_default(was);

    life_reset();
    g_break_seen = -1;
    o.break_on   = dt::DTestBreak::attached;
    c  = run_of(of("break", { spec("seen", &lf_break_seen) }), o);
    ok = D_TD_CHECK( (g_life.ran == 1) && (c.passed == 1) )            && ok;
    ok = D_TD_CHECK(g_break_seen == D_TEST_SUITE_BREAK_ATTACHED)       && ok;

    const int after = d_test_suite_set_break_default(was);

    ok = D_TD_CHECK(after == was)                                      && ok;

    return ok;
}

// tests_life_scope
//   a test's directory and variable are its own, undone as it ends; a failed
// test's directory is kept and named when the run asks.
bool tests_life_scope()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;

    (void)d_unsetenv("DTEST_SCOPE_CPP");
    life_reset();
    g_scope_env = false;
    c  = run_of(of("scope", { spec("scoped", &lf_scoped) }), o);
    ok = D_TD_CHECK( (g_life.ran == 1) && (c.passed == 1) )            && ok;
    ok = D_TD_CHECK(g_scope_env)                                       && ok;
    ok = D_TD_CHECK(!g_scope_dir.empty())                              && ok;
    ok = D_TD_CHECK(d_dir_exists(g_scope_dir.c_str()) == 0)            && ok;

    char* value = nullptr;

    ok = D_TD_CHECK(d_getenv_dup("DTEST_SCOPE_CPP", &value) == ENOENT) && ok;
    std::free(value);

    // kept, failed, and named in what the test said
    o.keep_temp = dt::DTestKeepTemp::failed;
    c  = run_of(of("scope", { spec("fails", &lf_scoped_fails) }), o);
    ok = D_TD_CHECK(c.failed == 1)                                     && ok;
    ok = D_TD_CHECK(has(c.said, "kept its temporary directory: "))     && ok;
    ok = D_TD_CHECK(d_dir_exists(g_scope_dir.c_str()) != 0)            && ok;
    ok = D_TD_CHECK(d_dir_remove_all(g_scope_dir.c_str()) == 0)        && ok;

    return ok;
}

// tests_life_leaks
//   with leak_check, a test that loses a block fails and one that frees what
// it takes passes, where the run has a leak checker; where it has none, both
// pass and the run's closing note says they went unchecked.
bool tests_life_leaks()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    counts              c;

    life_reset();
    o.leak_check = true;

    // no checker: nothing judged, and said so as the run closes
    if (d_test_leak_checker() == D_TEST_LEAK_NONE)
    {
        c  = run_of(of("leaks", { spec("frees", &lf_frees) }), o);
        ok = D_TD_CHECK( (g_life.ran == 1) && (c.passed == 1) )        && ok;
        ok = D_TD_CHECK(dt::run_module(of("leaks",
                                          { spec("frees", &lf_frees) }),
                                       "leaks",
                                       nullptr,
                                       o) == 0)                         && ok;
        ok = D_TD_CHECK(has(out.read(), "leaks:   not checked"))       && ok;

        return ok;
    }

    g_leaked = 0u;
    D_INTERNAL_TESTS_LEAK_QUIET_BEGIN;
    c        = run_of(of("leaks", { spec("frees", &lf_frees),
                                    spec("leaks", &lf_leaks) }), o);
    D_INTERNAL_TESTS_LEAK_QUIET_END;

    // the block found again and freed, whatever the run said
    if (g_leaked != 0u)
    {
        std::free(reinterpret_cast<void*>(g_leaked ^ g_leak_key));
        g_leaked = 0u;
    }

    ok = D_TD_CHECK(g_life.ran == 2)                                   && ok;
    ok = D_TD_CHECK( (c.passed == 1) && (c.failed == 1) )              && ok;
    ok = D_TD_CHECK(has(c.said, "the test leaked no memory"))          && ok;

    return ok;
}

// tests_life_selection
//   the C face's filter picks the tests; a list names them in the run's order
// and runs none; a shuffled run says its seed, and takes, for the same specs
// and seed, the order the C face takes (its selection suite's shuffle test
// runs these numbers); a repeated run takes the next seed.
bool tests_life_selection()
{
    bool                  ok = true;
    held                  out;
    dt::DTestOptionSet    o  = quiet_options(out);
    const dt::DModuleSpec m  = selection_module();
    std::size_t           order[8] = {};
    char                  a0[] = "tests";
    char                  a1[] = "--list";
    char                  a2[] = "--shuffle";
    char                  a3[] = "--seed=9";
    char*                 argv[] = { a0, a1, a2, a3 };

    // the filter's patterns
    g_sel.clear();
    o.filter = "sel/a/*,-*a2,b3";
    (void)run_of(m, o);
    ok = D_TD_CHECK( (g_sel == std::vector<int>{ 1, 3, 6 }) )          && ok;

    // a list, as written, and nothing run
    held               listed;
    dt::DTestOptionSet l = quiet_options(listed);

    l.list = true;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, l) == 0)         && ok;
    ok = D_TD_CHECK(listed.read() == "sel/a/a1\nsel/a/a2\nsel/a/a3\n"
                                     "sel/b/b1\nsel/b/b2\nsel/b/b3\n")   && ok;
    ok = D_TD_CHECK(g_sel.empty())                                     && ok;

    // shuffled with seed 3, as the C face orders it, and said
    held               shuffled;
    dt::DTestOptionSet s = quiet_options(shuffled);

    s.shuffle = true;
    s.seed    = 3u;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, s) == 0)         && ok;
    ok = D_TD_CHECK( (g_sel == std::vector<int>{ 3, 1, 2, 6, 5, 4 }) ) && ok;
    ok = D_TD_CHECK(has(shuffled.read(),
                        "shuffled with seed 3 (--seed=3 runs this order "
                        "again)"))                                      && ok;

    // the same order, listed
    held               both;
    dt::DTestOptionSet b = quiet_options(both);

    b.list    = true;
    b.shuffle = true;
    b.seed    = 3u;
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, b) == 0)         && ok;
    ok = D_TD_CHECK(both.read() == "sel/a/a3\nsel/a/a1\nsel/a/a2\n"
                                   "sel/b/b3\nsel/b/b2\nsel/b/b1\n")     && ok;

    // a repeated run: the next seed for each
    held               twice;
    dt::DTestOptionSet r = quiet_options(twice);

    r.shuffle = true;
    r.seed    = 3u;
    r.repeat  = 2u;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, r) == 0)         && ok;
    ok = D_TD_CHECK(g_sel.size() == 12u)                               && ok;
    ok = D_TD_CHECK(has(twice.read(), "shuffled with seed 4 "))        && ok;

    // the C face's numbers, and its flags read into the set
    d_test_order(order, 8u, 1u, "s");
    ok = D_TD_CHECK( (order[0] == 7u) && (order[1] == 6u)  &&
                     (order[2] == 3u) && (order[3] == 0u)  &&
                     (order[4] == 4u) && (order[5] == 1u)  &&
                     (order[6] == 2u) && (order[7] == 5u) )            && ok;
    ok = D_TD_CHECK(dt::parse_command_line(4, argv, o) == 0)           && ok;
    ok = D_TD_CHECK(dt::run_list(o) && dt::run_shuffle(o))             && ok;
    ok = D_TD_CHECK(dt::run_seed(o) == 9u)                             && ok;

    return ok;
}

// tests_life_junit
//   the JUnit report, written by a quiet run too.
bool tests_life_junit()
{
    bool                ok   = true;
    held                out;
    dt::DTestOptionSet o    = quiet_options(out);
    const std::string   path = out_path("dtest_junit_cpp.xml");
    dt::DModuleSpec     m    = of("junit", { spec("pass", &lf_pass),
                                             spec("fail", &lf_fail),
                                             spec("skip", &lf_skip),
                                             spec("a<b & \"c\"", &lf_pass) });

    (void)std::remove(path.c_str());
    o.report_junit = path;
    o.listeners    = false;
    life_reset();
    ok = D_TD_CHECK(dt::run_module(m, "junit", nullptr, o) == 1)       && ok;

    const std::string xml = read_file(path);

    ok = D_TD_CHECK(has(xml, "<testsuite name=\"junit\""))             && ok;
    ok = D_TD_CHECK(has(xml, "<testcase classname=\"junit.blk\" "
                             "name=\"pass\" time=\""))                  && ok;
    ok = D_TD_CHECK(has(xml, "<failure message=\"1 + 1 == 3"))         && ok;
    ok = D_TD_CHECK(has(xml, "<skipped message=\"not today\"/>"))      && ok;
    ok = D_TD_CHECK(has(xml, "name=\"a&lt;b &amp; &quot;c&quot;\""))  && ok;
    (void)std::remove(path.c_str());

    return ok;
}

// tests_life_streams
//   the TAP and JSON streams, written by a quiet run too, as the C face
// writes them.
bool tests_life_streams()
{
    bool                ok   = true;
    held                out;
    dt::DTestOptionSet o    = quiet_options(out);
    const std::string   tap  = out_path("dtest_stream_cpp.tap");
    const std::string   json = out_path("dtest_stream_cpp.jsonl");
    dt::DModuleSpec     m    = of("streams", { spec("pass", &lf_pass),
                                               spec("fail", &lf_fail),
                                               spec("skip", &lf_skip) });

    (void)std::remove(tap.c_str());
    (void)std::remove(json.c_str());
    o.report_tap  = tap;
    o.report_json = json;
    o.listeners   = false;
    life_reset();
    ok = D_TD_CHECK(dt::run_module(m, "streams", nullptr, o) == 1)     && ok;

    const std::string t = read_file(tap);
    const std::string j = read_file(json);

    ok = D_TD_CHECK(t.rfind("TAP version 14\nok 1 - streams/blk/pass\n"
                            "not ok 2 - streams/blk/fail\n  ---\n"
                            "  failures:\n    - check: \"1 + 1 == 3\"\n",
                            0) == 0)                                    && ok;
    ok = D_TD_CHECK(has(t, "ok 3 - streams/blk/skip # SKIP not today\n"
                           "1..3\n"))                                   && ok;
    ok = D_TD_CHECK(j.rfind("{\"event\":\"session_start\",\"format\":"
                            "\"djinterp-test-events\",\"version\":1}\n",
                            0) == 0)                                    && ok;
    ok = D_TD_CHECK(has(j, "\"path\":\"streams/blk/fail\",\"text\":"
                           "\"1 + 1 == 3\""))                           && ok;
    ok = D_TD_CHECK(has(j, "\"status\":\"skipped\""))                 && ok;
    ok = D_TD_CHECK(has(j, "{\"event\":\"session_end\",\"passed\":1,"
                           "\"failed\":1}\n"))                         && ok;
    (void)std::remove(tap.c_str());
    (void)std::remove(json.c_str());

    return ok;
}

// tests_life_memory
//   a state file: a rerun of last time's failures, or every test; the
// failures first, as the C face orders them; a file that is not one, left
// alone; the flags.
bool tests_life_memory()
{
    bool                  ok   = true;
    const dt::DModuleSpec m    = selection_module();
    const std::string     path = out_path("dtest_memory_cpp.state");
    char                  a0[] = "tests";
    char                  a1[] = "--state=x.state";
    char                  a2[] = "--rerun-failed";
    char                  a3[] = "--failed-first";
    char*                 argv[] = { a0, a1, a2, a3 };

    // the failures first, listed and run
    held               listed;
    dt::DTestOptionSet l = quiet_options(listed);

    ok = D_TD_CHECK(write_file(path, "djinterp-test-state 1\n"
                                     "failed 0 sel/b/b2\n"))              && ok;
    l.list         = true;
    l.failed_first = true;
    l.state        = path;
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, l) == 0)         && ok;
    ok = D_TD_CHECK(listed.read() == "sel/b/b2\nsel/b/b1\nsel/b/b3\n"
                                     "sel/a/a1\nsel/a/a2\nsel/a/a3\n")   && ok;

    held               firsts;
    dt::DTestOptionSet f = quiet_options(firsts);

    ok = D_TD_CHECK(write_file(path, "djinterp-test-state 1\n"
                                     "failed 0 sel/a/a2\n"))              && ok;
    f.failed_first = true;
    f.state        = path;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, f) == 0)         && ok;
    ok = D_TD_CHECK( (g_sel == std::vector<int>{ 2, 1, 3, 4, 5, 6 }) ) && ok;
    ok = D_TD_CHECK(has(firsts.read(),
                        "running first the 1 test that failed last "
                        "time"))                                        && ok;
    ok = D_TD_CHECK(has(read_file(path), " sel/a/a2\n"))               && ok;
    ok = D_TD_CHECK(!has(read_file(path), "failed"))                   && ok;

    // a rerun of the one failure, then of every test
    held               rerun;
    dt::DTestOptionSet r = quiet_options(rerun);

    ok = D_TD_CHECK(write_file(path, "djinterp-test-state 1\n"
                                     "failed 0 sel/b/b2\n"))              && ok;
    r.rerun_failed = true;
    r.state        = path;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, r) == 0)         && ok;
    ok = D_TD_CHECK( (g_sel == std::vector<int>{ 5 }) )                && ok;
    ok = D_TD_CHECK(has(rerun.read(),
                        "rerunning the 1 test that failed last time"))  && ok;

    held               again;
    dt::DTestOptionSet e = quiet_options(again);

    e.rerun_failed = true;
    e.state        = path;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, e) == 0)         && ok;
    ok = D_TD_CHECK(g_sel.size() == 6u)                                && ok;
    ok = D_TD_CHECK(has(again.read(), "no test failed last time"))     && ok;

    // a file that is not a state file
    held               bad;
    dt::DTestOptionSet n = quiet_options(bad);

    ok = D_TD_CHECK(write_file(path, "my notes\n"))                    && ok;
    n.state = path;
    g_sel.clear();
    ok = D_TD_CHECK(dt::run_module(m, "sel", nullptr, n) ==
                    D_TEST_SUITE_EXIT_ERROR)                            && ok;
    ok = D_TD_CHECK(g_sel.empty())                                     && ok;
    ok = D_TD_CHECK(read_file(path) == "my notes\n")                   && ok;
    (void)std::remove(path.c_str());

    // the flags, read into the set
    held               flags;
    dt::DTestOptionSet o = quiet_options(flags);

    ok = D_TD_CHECK(dt::parse_command_line(4, argv, o) == 0)           && ok;
    ok = D_TD_CHECK(dt::run_state(o) == "x.state")                     && ok;
    ok = D_TD_CHECK(dt::run_rerun_failed(o))                           && ok;
    ok = D_TD_CHECK(dt::run_failed_first(o))                           && ok;

    return ok;
}

// the registered tests tests_life_registered runs: written second first,
// so the run's order is the blocks', in a module of their own
static std::vector<int> g_registered;

#define D_TEST_MODULE life_registered

D_TEST(second_block, runs_second, "registered, run second")
{
    g_registered.push_back(2);

    return true;
}

D_TEST(first_block, runs_first, "registered, run first")
{
    D_TEST_EXPECT(g_registered.size() < 2u);
    g_registered.push_back(1);

    return true;
}

// a typed test, a case a type, run last as its block's name says
D_TEST_TYPED(typed_block, sized, "each type has a size", int,
             dj_tests_life_named)
{
    D_TEST_EXPECT(sizeof(TypeParam) > 0u);
    g_registered.push_back(3);

    return true;
}

// life_contract
//   struct: a C++ contract, its one test the implementation's value, run
// for each type it is instantiated for.
template<typename Impl>
struct life_contract
{
    static bool holds()
    {
        g_registered.push_back(Impl::value);

        return true;
    }

    static constexpr dj_test_case_spec tests[] =
    {
        D_TEST_CASE(holds, "the implementation's value is the one run")
    };
};

// life_impl_four
//   struct: an implementation of life_contract, whose value is 4.
struct life_impl_four
{
    static constexpr int value = 4;
};

D_TEST_CONTRACT_TYPE(life_contract, life_impl_four, four,
                     "the fourth implementation");

#undef D_TEST_MODULE

// tests_life_registered
//   tests that register themselves run through this face: listed, run and
// filtered, in the order the C face gives them; a typed test a case a type,
// named for it or by its index; a C++ contract's instance a block of its
// own.
bool tests_life_registered()
{
    bool              ok      = true;
    const std::string path    = out_path("dtest_registered_cpp.txt");
    std::string       output  = "--output=" + path;
    char              a0[]    = "tests";
    char              list[]  = "--list";
    char              none[]  = "--output=none";
    char              only[]  = "--filter=*/second_block/*";
    char              index[] = "--no-type-names";
    char*             argv[4] = { a0, list, &output[0], index };

    // the list, in the run's order
    (void)std::remove(path.c_str());
    ok = D_TD_CHECK(D_TEST_CPP_RUN_REGISTERED(3, argv) == 0)           && ok;
    ok = D_TD_CHECK(read_file(path) ==
                    "life_registered/first_block/runs_first\n"
                    "life_registered/life_contract[four]/holds\n"
                    "life_registered/second_block/runs_second\n"
                    "life_registered/typed_block/sized[int]\n"
                    "life_registered/typed_block/sized[named]\n")      && ok;
    ok = D_TD_CHECK(g_registered.empty())                              && ok;
    (void)std::remove(path.c_str());

    // the typed cases by their index, as the run asks
    ok = D_TD_CHECK(D_TEST_CPP_RUN_REGISTERED(4, argv) == 0)           && ok;
    ok = D_TD_CHECK(has(read_file(path),
                        "typed_block/sized[0]\n"
                        "life_registered/typed_block/sized[1]\n"))     && ok;
    ok = D_TD_CHECK(d_test_each_type_names() ==
                    (D_INTERNAL_TEST_SUITE_TYPE_NAMES != 0))            && ok;
    (void)std::remove(path.c_str());

    // every test, then a part
    argv[1] = none;
    ok = D_TD_CHECK(D_TEST_CPP_RUN_REGISTERED(2, argv) == 0)           && ok;
    ok = D_TD_CHECK( (g_registered ==
                      std::vector<int>{ 1, 4, 2, 3, 3 }) )              && ok;
    ok = D_TD_CHECK(d_test_contract_current() == nullptr)              && ok;
    g_registered.clear();
    argv[2] = only;
    ok = D_TD_CHECK(D_TEST_CPP_RUN_REGISTERED(3, argv) == 0)           && ok;
    ok = D_TD_CHECK( (g_registered == std::vector<int>{ 2 }) )         && ok;
    g_registered.clear();

    return ok;
}

// tests_life_parse
//   the lifecycle's flags reach the set; an unbuilt mode is refused.
bool tests_life_parse()
{
    bool                ok = true;
    held                out;
    dt::DTestOptionSet o  = quiet_options(out);
    char                a0[] = "tests";
    char                a1[] = "--timeout-ms=250";
    char                a2[] = "--timeout-mode=after";
    char                a3[] = "--no-listeners";
    char                a4[] = "--hook-failure=stop";
    char                a5[] = "--paused-tests=omit";
    char                a6[] = "--array-diffs=3";
    char                a7[] = "--report-junit=out.xml";
    char                a8[] = "--break=always";
    char                a9[] = "--keep-temp=always";
    char                aa[] = "--leak-check";
    char*               argv[] = { a0, a1, a2, a3, a4, a5, a6, a7, a8, a9,
                                   aa };

    ok = D_TD_CHECK(dt::run_timeout_ms(o) ==
                    static_cast<unsigned long>(
                        D_INTERNAL_TEST_SUITE_TIMEOUT_MS))              && ok;
    ok = D_TD_CHECK(dt::run_listeners(o))                              && ok;
    ok = D_TD_CHECK(dt::report_junit(o).empty())                       && ok;
    ok = D_TD_CHECK(dt::run_break(o) ==
                    static_cast<dt::DTestBreak>(
                        D_INTERNAL_TEST_SUITE_BREAK))                   && ok;
    ok = D_TD_CHECK(dt::run_keep_temp(o) ==
                    static_cast<dt::DTestKeepTemp>(
                        D_INTERNAL_TEST_SUITE_KEEP_TEMP))               && ok;
    ok = D_TD_CHECK(dt::run_leak_check(o) ==
                    (D_INTERNAL_TEST_SUITE_LEAK_CHECK != 0))            && ok;
    ok = D_TD_CHECK(dt::parse_command_line(11, argv, o) == 0)          && ok;
    ok = D_TD_CHECK(dt::run_timeout_ms(o) == 250u)                     && ok;
    ok = D_TD_CHECK(dt::run_timeout_mode(o) ==
                    dt::DTestTimeoutMode::after)                        && ok;
    ok = D_TD_CHECK(!dt::run_listeners(o))                             && ok;
    ok = D_TD_CHECK(dt::run_hook_failure(o) ==
                    dt::DTestHookFailure::stop)                         && ok;
    ok = D_TD_CHECK(dt::run_paused_tests(o) ==
                    dt::DTestPausedTests::omit)                         && ok;
    ok = D_TD_CHECK(dt::run_array_diffs(o) == 3u)                      && ok;
    ok = D_TD_CHECK(dt::report_junit(o) == "out.xml")                  && ok;
    ok = D_TD_CHECK(dt::run_break(o) == dt::DTestBreak::always)        && ok;
    ok = D_TD_CHECK(dt::run_keep_temp(o) == dt::DTestKeepTemp::always) && ok;
    ok = D_TD_CHECK(dt::run_leak_check(o))                             && ok;

#if !D_TEST_SUITE_HAS_WATCHDOG
    {
        // the usage goes to the held buffer, as the report does
        char  w[]  = "--timeout-mode=watchdog";
        char* wv[] = { a0, w };

        ok = D_TD_CHECK(dt::parse_command_line(2, wv, o) == -1)        && ok;
        ok = D_TD_CHECK(has(out.read(), "watchdog"))                   && ok;
    }
#endif  // !D_TEST_SUITE_HAS_WATCHDOG

    return ok;
}

// tests_life_loop
//   the developer loop, as the C face's: a line of marks before the report,
// the slowest tests after it, focus and a run that forbids it, a watch a run
// inside a test never keeps, and the flags read into the set.
bool tests_life_loop()
{
    bool ok = true;

    // a pass, a failure and a skip: three marks, then the report
    {
        held                  out;
        dt::DTestOptionSet    o = quiet_options(out);
        const dt::DModuleSpec m = of("marks", { spec("p", &lf_pass),
                                                spec("f", &lf_fail),
                                                spec("s", &lf_skip) });

        o.progress = D_TEST_SUITE_PROGRESS_DOTS;
        ok = D_TD_CHECK(dt::run_module(m, "marks", nullptr, o) != 0)   && ok;
        ok = D_TD_CHECK(out.read().rfind(".Fs" + std::string(61, ' ') +
                                         "  3\n",
                                         0) == 0)                       && ok;
    }

    // the slowest one, timed though the set left timing off
    {
        held                  out;
        dt::DTestOptionSet    o = quiet_options(out);
        const dt::DModuleSpec m = of("slow", { spec("quickone", &lf_pass),
                                               spec("slowone", &lf_slow) });

        o.show_timing = false;
        o.durations   = 1u;
        ok = D_TD_CHECK(dt::run_module(m, "slow", nullptr, o) == 0)    && ok;

        const std::string text = out.read();

        ok = D_TD_CHECK(has(text, "\n-- slowest 1 --\n"))             && ok;
        ok = D_TD_CHECK(has(text, "  slow/blk/slowone\n"))             && ok;
        ok = D_TD_CHECK(!has(text, "  slow/blk/quickone\n"))           && ok;
    }

    // focus: one of three tagged; forbidden; and a list
    {
        dt::DTestSpec tagged = spec("a", &lf_pass);

        tagged.tags = "focus";

        const dt::DModuleSpec m = of("focus", { tagged,
                                                spec("b", &lf_pass),
                                                spec("c", &lf_pass) });
        held                  out;
        dt::DTestOptionSet    o = quiet_options(out);

        g_life.ran = 0;
        ok = D_TD_CHECK(dt::run_module(m, "focus", nullptr, o) == 0)   && ok;
        ok = D_TD_CHECK(g_life.ran == 1)                               && ok;
        ok = D_TD_CHECK(has(out.read(),
                            "  focus:   2 tests left out: only the tests "
                            "tagged focus ran\n"))                     && ok;

        held               denied;
        dt::DTestOptionSet d = quiet_options(denied);

        d.focus_fails = true;
        g_life.ran    = 0;
        ok = D_TD_CHECK(dt::run_module(m, "focus", nullptr, d) ==
                        D_TEST_SUITE_EXIT_FAILED)                       && ok;
        ok = D_TD_CHECK(g_life.ran == 3)                               && ok;
        ok = D_TD_CHECK(has(denied.read(),
                            "  focus:   1 test tagged focus, which this "
                            "run forbids: it fails\n"))                && ok;

        held               listed;
        dt::DTestOptionSet l = quiet_options(listed);

        l.list = true;
        ok = D_TD_CHECK(dt::run_module(m, "focus", nullptr, l) == 0)   && ok;
        ok = D_TD_CHECK(listed.read() == "focus/blk/a\n")              && ok;
    }

    // a watch, asked inside a test: the run ends as a run does
    {
        const dt::DModuleSpec m  = of("watched", { spec("p", &lf_pass) });
        char                  a0[] = "tests";
        char                  a1[] = "--watch";
        char                  a2[] = "--output=none";
        char*                 argv[] = { a0, a1, a2 };

        ok = D_TD_CHECK(dt::run_module(3, argv, m, "watched") == 0)    && ok;
    }

    // the flags, into the set
    {
        held               out;
        dt::DTestOptionSet o    = quiet_options(out);
        char               a0[] = "tests";
        char               a1[] = "--progress=dots";
        char               a2[] = "--durations=5";
        char               a3[] = "--no-focus";
        char               a4[] = "--watch=src,inc";
        char               a5[] = "--watch-run=make";
        char               a6[] = "--watch-interval=250";
        char*              argv[] = { a0, a1, a2, a3, a4, a5, a6 };

        ok = D_TD_CHECK(dt::run_progress(o) ==
                        D_INTERNAL_TEST_SUITE_PROGRESS)                 && ok;
        ok = D_TD_CHECK(!dt::run_watch(o) ==
                        (D_INTERNAL_TEST_SUITE_WATCH == 0))             && ok;
        ok = D_TD_CHECK(dt::parse_command_line(7, argv, o) == 0)       && ok;
        ok = D_TD_CHECK(dt::run_progress(o) ==
                        D_TEST_SUITE_PROGRESS_DOTS)                     && ok;
        ok = D_TD_CHECK(dt::run_durations(o) == 5u)                    && ok;
        ok = D_TD_CHECK(dt::run_focus_fails(o))                        && ok;
        ok = D_TD_CHECK(dt::run_watch(o))                              && ok;
        ok = D_TD_CHECK(dt::run_watch_paths(o) == "src,inc")           && ok;
        ok = D_TD_CHECK(dt::run_watch_run(o) == "make")                && ok;
        ok = D_TD_CHECK(dt::run_watch_interval(o) == 250u)             && ok;
    }

    return ok;
}

// tests_life_shard
//   shards and lists, as the C face's: three shards run each of nine tests
// once between them, dealt in turn or by hash, each saying how many were
// the others'; a refused shard ends the run; a list names a shard's tests,
// as JSON too, each at its place, which the C face's row macros give; and
// the flags read into the set.
bool tests_life_shard()
{
    bool                       ok = true;
    std::vector<dt::DTestSpec> nine{};

    for (int i = 0; i < 9; ++i)
    {
        static const char* const names[9] = { "a", "b", "c", "d", "e", "f",
                                              "g", "h", "i" };

        nine.push_back(spec(names[i], &lf_pass));
    }

    const dt::DModuleSpec m = of("split", nine);

    // dealt in turn, and by hash: nine tests once between three
    for (int by = 0; by < 2; ++by)
    {
        int ran = 0;

        for (int k = 1; k <= 3; ++k)
        {
            held               out;
            dt::DTestOptionSet o = quiet_options(out);

            o.shard     = std::to_string(k) + "/3";
            o.shard_by  = (by == 0) ? D_TEST_SUITE_SHARD_BY_ORDER
                                    : D_TEST_SUITE_SHARD_BY_HASH;
            o.shard_env = false;
            g_life.ran  = 0;
            ok = D_TD_CHECK(dt::run_module(m, "split", nullptr, o) == 0) && ok;
            ok = D_TD_CHECK( (by != 0) ||
                             (g_life.ran == 3) )                        && ok;
            const std::string said =
                std::to_string(k) + " of 3, by " +
                ((by == 0) ? "order" : "hash") + ": " +
                std::to_string(9 - g_life.ran) +
                ((9 - g_life.ran == 1) ? " test is" : " tests are") +
                " the other shards'\n";

            ok = D_TD_CHECK(has(out.read(),
                                said.c_str()))                          && ok;
            ran += g_life.ran;
        }

        ok = D_TD_CHECK(ran == 9)                                      && ok;
    }

    // refused: the run ends with an error, and runs none
    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        o.shard     = "4/3";
        o.shard_env = false;
        g_life.ran  = 0;
        ok = D_TD_CHECK(dt::run_module(m, "split", nullptr, o) ==
                        D_TEST_SUITE_EXIT_ERROR)                        && ok;
        ok = D_TD_CHECK(g_life.ran == 0)                               && ok;
    }

    // a shard's list, as text and as JSON
    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        o.list      = true;
        o.shard     = "2/3";
        o.shard_by  = D_TEST_SUITE_SHARD_BY_ORDER;
        o.shard_env = false;
        ok = D_TD_CHECK(dt::run_module(m, "split", nullptr, o) == 0)   && ok;
        ok = D_TD_CHECK(out.read() ==
                        "split/blk/b\nsplit/blk/e\nsplit/blk/h\n")     && ok;

        held               json;
        dt::DTestOptionSet j = quiet_options(json);

        j.list        = true;
        j.list_format = D_TEST_SUITE_LIST_JSON;
        j.shard       = "3/3";
        j.shard_by    = D_TEST_SUITE_SHARD_BY_ORDER;
        j.shard_env   = false;
        ok = D_TD_CHECK(dt::run_module(m, "split", nullptr, j) == 0)   && ok;

        const std::string text = json.read();

        ok = D_TD_CHECK(text.rfind(D_TEST_SUITE_LIST_JSON_HEAD "\n",
                                   0) == 0)                             && ok;
        ok = D_TD_CHECK(has(text,
                            "{\"path\": \"split/blk/c\", \"module\": "
                            "\"split\", \"block\": \"blk\", \"name\": "
                            "\"c\""))                                   && ok;
        ok = D_TD_CHECK(has(text, "\"split/blk/f\""))                  && ok;
        ok = D_TD_CHECK(!has(text, "\"split/blk/a\""))                 && ok;
        ok = D_TD_CHECK(has(text,
                            "\"line\": null}\n" D_TEST_SUITE_LIST_JSON_TAIL
                            "\n"))                                     && ok;
    }

    // a row a C face macro writes has its place, as a C row does; a spec
    // made by hand has none, unless it gives one
    {
        const dt::DTestSpec row  = D_TEST_CASE(lf_pass, "passes");
        dt::DTestSpec       made = spec("made", &lf_pass);

        ok = D_TD_CHECK( (row.file != nullptr) &&
                         (std::string(row.file).find(
                              "test_defaults_tests_lifecycle.cpp") !=
                          std::string::npos) )                          && ok;
        ok = D_TD_CHECK(row.line != 0u)                                && ok;
        ok = D_TD_CHECK( (made.file == nullptr) &&
                         (made.line == 0u) )                            && ok;
        made.file = "made.cpp";
        made.line = 12u;

        held                  json;
        dt::DTestOptionSet    j   = quiet_options(json);
        const dt::DModuleSpec one = of("placed", {made});

        j.list        = true;
        j.list_format = D_TEST_SUITE_LIST_JSON;
        j.shard_env   = false;
        ok = D_TD_CHECK(dt::run_module(one, "placed", nullptr, j) == 0) && ok;
        ok = D_TD_CHECK(has(json.read(),
                            "\"file\": \"made.cpp\", \"line\": 12}"))   && ok;
    }

    // the flags, into the set
    {
        held               out;
        dt::DTestOptionSet o    = quiet_options(out);
        char               a0[] = "tests";
        char               a1[] = "--shard=2/5";
        char               a2[] = "--shard-by=time";
        char               a3[] = "--no-shard-env";
        char               a4[] = "--list=json";
        char*              argv[] = { a0, a1, a2, a3, a4 };

        ok = D_TD_CHECK(dt::run_shard(o).empty() ==
                        (std::string(D_CFG_TEST_SHARD).empty()))        && ok;
        ok = D_TD_CHECK(dt::parse_command_line(5, argv, o) == 0)       && ok;
        ok = D_TD_CHECK(dt::run_shard(o) == "2/5")                     && ok;
        ok = D_TD_CHECK(dt::run_shard_by(o) ==
                        D_TEST_SUITE_SHARD_BY_TIME)                     && ok;
        ok = D_TD_CHECK(!dt::run_shard_env(o))                         && ok;
        ok = D_TD_CHECK(dt::run_list(o))                               && ok;
        ok = D_TD_CHECK(dt::run_list_format(o) ==
                        D_TEST_SUITE_LIST_JSON)                         && ok;
    }

    return ok;
}

// a typed test for a spec row, run through this face
static int g_life_typed = 0;

D_TEST_TYPED_DEFINE(life_typed, int, dj_tests_life_named)
{
    g_life_typed++;
    D_TEST_EXPECT(sizeof(TypeParam) >= sizeof(int));

    return true;
}

// tests_life_typed
//   a type's name, its own or the compiler's; a typed test's row through
// this face, a case a type, listed for their types or by their index, and
// run; a contract's instance as this face's block, its implementation
// current while it runs; and the flags.
bool tests_life_typed()
{
    bool ok = true;

    // a type's name: its own where it has one; the compiler's, its
    // cv-qualifiers and its reference kept, where the build demangles
    ok = D_TD_CHECK(std::string(
                        dt::DTestTypeName<dj_tests_life_named>::name()) ==
                    "named")                                            && ok;
#if D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE
    ok = D_TD_CHECK(std::string(dt::DTestTypeName<int>::name()) ==
                    "int")                                              && ok;
    ok = D_TD_CHECK(std::string(
                        dt::DTestTypeName<const long&>::name()) ==
                    "long const&")                                      && ok;
    ok = D_TD_CHECK(std::string(
                        dt::DTestTypeName<std::pair<int, long> >::name()) ==
                    "std::pair<int, long>")                             && ok;
#endif  // D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE

    // a typed test's row, listed and run
    dt::DTestSpec typed = spec("life_typed", &d_test_each_type_run);

    typed.each = &life_typed_types;

    const dt::DModuleSpec m = of("typed", { typed });

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        o.list = true;
        ok = D_TD_CHECK(dt::run_module(m, "typed", nullptr, o) == 0)   && ok;
        ok = D_TD_CHECK(has(out.read(), "/life_typed[int]\n"))         && ok;
        ok = D_TD_CHECK(has(out.read(), "/life_typed[named]\n"))       && ok;
    }

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        o.list       = true;
        o.type_names = false;
        ok = D_TD_CHECK(dt::run_module(m, "typed", nullptr, o) == 0)   && ok;
        ok = D_TD_CHECK(has(out.read(), "/life_typed[0]\n"))           && ok;
        ok = D_TD_CHECK(has(out.read(), "/life_typed[1]\n"))           && ok;
    }

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        g_life_typed = 0;
        ok = D_TD_CHECK(dt::run_module(m, "typed", nullptr, o) == 0)   && ok;
        ok = D_TD_CHECK(g_life_typed == 2)                             && ok;
    }

    // a contract's instance as this face's block, run with its hooks
    {
        const dt::DBlockSpec block = dt::contract_block(
            D_TEST_CONTRACT_INSTANCE(life_contract, four));
        dt::DModuleSpec      contracted{};
        held                 out;
        dt::DTestOptionSet   o = quiet_options(out);

        ok = D_TD_CHECK(std::string(block.name) ==
                        "life_contract[four]")                          && ok;
        ok = D_TD_CHECK(std::string(block.descriptor) ==
                        "the fourth implementation")                    && ok;
        ok = D_TD_CHECK(block.tests.size() == 1u)                      && ok;
        ok = D_TD_CHECK( (static_cast<bool>(block.setup)) &&
                         (static_cast<bool>(block.teardown)) )          && ok;
        contracted.name       = "contracted";
        contracted.descriptor = "a contract's instance";
        contracted.blocks.push_back(block);
        g_registered.clear();
        ok = D_TD_CHECK(dt::run_module(contracted, "contracted", nullptr,
                                       o) == 0)                         && ok;
        ok = D_TD_CHECK( (g_registered == std::vector<int>{ 4 }) )     && ok;
        ok = D_TD_CHECK(d_test_contract_current() == nullptr)          && ok;
        g_registered.clear();
    }

    // the flags, into the set
    {
        held               out;
        dt::DTestOptionSet o    = quiet_options(out);
        char               a0[] = "tests";
        char               a1[] = "--no-type-names";
        char               a2[] = "--type-names";
        char*              off[] = { a0, a1 };
        char*              on[]  = { a0, a2 };

        ok = D_TD_CHECK(dt::run_type_names(o) ==
                        (D_INTERNAL_TEST_SUITE_TYPE_NAMES != 0))        && ok;
        ok = D_TD_CHECK(dt::parse_command_line(2, off, o) == 0)        && ok;
        ok = D_TD_CHECK(!dt::run_type_names(o))                        && ok;
        ok = D_TD_CHECK(dt::parse_command_line(2, on, o) == 0)         && ok;
        ok = D_TD_CHECK(dt::run_type_names(o))                         && ok;
    }

    return ok;
}

// a test's clock, through this face's run
//------------------------------------------------------------------------------
static int     g_life_clock_on    = -1;
static int64_t g_life_clock_moved = 0;
static int64_t g_life_clock_other = 0;
static int64_t g_life_clock_mine  = 0;

// a test whose tag turns its clock on: it sleeps an hour at once
static bool life_clock_tagged()
{
    const int64_t before = d_monotonic_time_ns();

    g_life_clock_on = (d_test_clock_on()) ? 1 : 0;
    (void)d_sleep_ms(3600000u);
    g_life_clock_moved = d_monotonic_time_ns() - before;

    return true;
}

// a test whose tag turns the process's clock on: a thread it starts reads
// it too
static bool life_clock_shared()
{
    g_life_clock_mine = d_monotonic_time_ns();

    std::thread reader([]() { g_life_clock_other = d_monotonic_time_ns(); });

    reader.join();

    return true;
}

/*
tests_life_clock
  A test's clock in this face's run (c/test_clock.h).
  Tests the following:
  - a test tagged clock starts with its clock on, and its hour's sleep
    moves it an hour; the clock is off once the run ends
  - the options' step reaches the test's clock, a second at each reading
  - a test tagged clock:process gives the threads it starts its clock
  - the flags, into the set, and their readers
*/
bool tests_life_clock()
{
    bool ok = true;

    dt::DTestSpec tagged = spec("life_clock_tagged", &life_clock_tagged);
    dt::DTestSpec shared = spec("life_clock_shared", &life_clock_shared);

    tagged.tags = D_TEST_CLOCK_TAG;
    shared.tags = D_TEST_CLOCK_PROCESS_TAG;

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        g_life_clock_on    = -1;
        g_life_clock_moved = 0;
        ok = D_TD_CHECK(dt::run_module(of("clocked", { tagged }), "clocked",
                                       nullptr, o) == 0)                && ok;
        ok = D_TD_CHECK(g_life_clock_on == 1)                          && ok;
        ok = D_TD_CHECK(g_life_clock_moved ==
                        static_cast<int64_t>(3600) * 1000000000)       && ok;
        ok = D_TD_CHECK(!d_test_clock_on())                            && ok;
    }

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        o.clock_step = 1000000u;
        ok = D_TD_CHECK(dt::run_module(of("stepped", { tagged }), "stepped",
                                       nullptr, o) == 0)                && ok;
        ok = D_TD_CHECK(g_life_clock_moved ==
                        static_cast<int64_t>(3601) * 1000000000)       && ok;
    }

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        g_life_clock_mine  = 0;
        g_life_clock_other = 1;
        ok = D_TD_CHECK(dt::run_module(of("shared", { shared }), "shared",
                                       nullptr, o) == 0)                && ok;
        ok = D_TD_CHECK(g_life_clock_mine == g_life_clock_other)       && ok;
        ok = D_TD_CHECK(!d_test_clock_on())                            && ok;
    }

    // the flags, into the set
    {
        held               out;
        dt::DTestOptionSet o    = quiet_options(out);
        char               a0[] = "tests";
        char               a1[] = "--clock-step=250";
        char               a2[] = "--clock-rate=0.5";
        char               a3[] = "--clock-scope=process";
        char*              all[] = { a0, a1, a2, a3 };

        ok = D_TD_CHECK(dt::run_clock_scope(o) ==
                        D_INTERNAL_TEST_SUITE_CLOCK_SCOPE)               && ok;
        ok = D_TD_CHECK(dt::parse_command_line(4, all, o) == 0)        && ok;
        ok = D_TD_CHECK(dt::run_clock_step(o) == 250u)                 && ok;
        ok = D_TD_CHECK(dt::run_clock_rate(o) == 500u)                 && ok;
        ok = D_TD_CHECK(dt::run_clock_scope(o) == D_TEST_CLOCK_PROCESS) && ok;
    }

    return ok;
}

// a test's faults, through this face's run
//------------------------------------------------------------------------------
static int g_life_faults_mine  = -1;
static int g_life_faults_other = -1;

// the errno an open of a path fails with, or 0 where it opens
static int life_faults_open_error(const std::string& _path)
{
    errno = 0;

    const int fd = d_file_open(_path.c_str(), O_RDONLY);

    if (fd >= 0)
    {
        (void)d_file_close_fd(fd);

        return 0;
    }

    return errno;
}

// a test that arms a fault on a path no file has, and opens it, here and in
// a thread it starts
static bool life_faults_open()
{
    const char* const dir  = d_test_temp_dir();
    const std::string path = std::string((dir != nullptr) ? dir : ".") +
                             "/life_faults_none.txt";

    (void)d_test_fault_every(D_IO_OP_OPEN, "*life_faults_none.txt", EACCES);
    g_life_faults_mine = life_faults_open_error(path);

    std::thread other([&path]() {
        g_life_faults_other = life_faults_open_error(path);
    });

    other.join();

    return true;
}

/*
tests_life_faults
  A test's faults in this face's run (c/test_fault.h).
  Tests the following:
  - a test's fault fails its own thread's open, and not a thread it starts
  - tagged faults:process, the thread it starts meets it too
  - the run's end takes the test's fault hook away
*/
bool tests_life_faults()
{
    bool ok = true;

    dt::DTestSpec mine   = spec("life_faults_mine", &life_faults_open);
    dt::DTestSpec shared = spec("life_faults_shared", &life_faults_open);

    shared.tags = D_TEST_FAULT_PROCESS_TAG;

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        g_life_faults_mine  = -1;
        g_life_faults_other = -1;
        ok = D_TD_CHECK(dt::run_module(of("faulted", { mine }), "faulted",
                                       nullptr, o) == 0)                && ok;
        ok = D_TD_CHECK(g_life_faults_mine == EACCES)                  && ok;
        ok = D_TD_CHECK(g_life_faults_other == ENOENT)                 && ok;
        ok = D_TD_CHECK(d_io_fault_hook() == nullptr)                  && ok;
    }

    {
        held               out;
        dt::DTestOptionSet o = quiet_options(out);

        g_life_faults_mine  = -1;
        g_life_faults_other = -1;
        ok = D_TD_CHECK(dt::run_module(of("shared", { shared }), "shared",
                                       nullptr, o) == 0)                && ok;
        ok = D_TD_CHECK(g_life_faults_mine == EACCES)                  && ok;
        ok = D_TD_CHECK(g_life_faults_other == EACCES)                 && ok;
        ok = D_TD_CHECK(d_io_fault_hook() == nullptr)                  && ok;
    }

    return ok;
}

/*
tests_life_child
  How a test's child starts, in this face (c/test_child.h).
  Tests the following:
  - the option's default is the configured one; --child=exec and
    --child=fork read into the set, and another name is refused
  - this process is no child run again, and inside a test no walk keeps to
    one test
*/
bool tests_life_child()
{
    bool ok = true;

    {
        held               out;
        dt::DTestOptionSet o     = quiet_options(out);
        char               a0[]  = "tests";
        char               a1[]  = "--child=exec";
        char               a2[]  = "--child=fork";
        char               a3[]  = "--child=spawn";
        char*              exec[]   = { a0, a1 };
        char*              forked[] = { a0, a2 };
        char*              other[]  = { a0, a3 };

        ok = D_TD_CHECK(dt::run_child(o) == D_INTERNAL_TEST_SUITE_CHILD) && ok;
        ok = D_TD_CHECK(dt::parse_command_line(2, exec, o) == 0)       && ok;
        ok = D_TD_CHECK(dt::run_child(o) == D_TEST_CHILD_EXEC)         && ok;
        ok = D_TD_CHECK(dt::parse_command_line(2, forked, o) == 0)     && ok;
        ok = D_TD_CHECK(dt::run_child(o) == D_TEST_CHILD_FORK)         && ok;
        ok = D_TD_CHECK(dt::parse_command_line(2, other, o) == -1)     && ok;
    }

    ok = D_TD_CHECK(!d_test_child_again())                             && ok;
    ok = D_TD_CHECK(d_test_child_target() == nullptr)                  && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
