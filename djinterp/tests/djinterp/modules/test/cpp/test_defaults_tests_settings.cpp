/*******************************************************************************
* djinterp [test]                               test_defaults_tests_settings.cpp
*
*   The settings tier - the run's settings in the C++ face, as the C face runs
* them: the defaults the knobs give, the C face's flags read by
* parse_command_line, colour, timing and its unit, stopping early, the
* filter and the results table, repeating, the update mode, and the argv
* runners.  Each case runs run_module or run_suite with an option set whose
* ostream is a fixed buffer, and reads what reached it.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_defaults_tests_settings.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "test_defaults_tests.hpp"  // corresponding header

// std
#include <cstdio>   // std::FILE, std::fclose, std::remove, std::tmpfile
#include <cstring>  // std::memset
#include <fstream>  // std::ifstream, std::ofstream
#include <iterator> // std::istreambuf_iterator
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_TESTING

// the C++ face's enums are the C face's constants, value for value
static_assert(static_cast<int>(dt::DTestColor::automatic) ==
                  D_TEST_SUITE_COLOR_AUTO,
              "DTestColor follows D_TEST_SUITE_COLOR_*");
static_assert(static_cast<int>(dt::DTestColor::never) ==
                  D_TEST_SUITE_COLOR_NEVER,
              "DTestColor follows D_TEST_SUITE_COLOR_*");
static_assert(static_cast<int>(dt::DTestTimeUnit::automatic) ==
                  D_TEST_SUITE_TIME_AUTO,
              "DTestTimeUnit follows D_TEST_SUITE_TIME_*");
static_assert(static_cast<int>(dt::DTestRepeatUntil::failure) ==
                  D_TEST_SUITE_REPEAT_UNTIL_FAILURE,
              "DTestRepeatUntil follows D_TEST_SUITE_REPEAT_*");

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

    // has
    //   whether a text holds a piece.
    bool has(
        const std::string& _text,
        const char*        _piece
    )
    {
        return (_text.find(_piece) != std::string::npos);
    }

    bool st_pass() { return true; }
    bool st_fail() { return false; }

    // st_stops
    //   passes, and stops the run it is in.
    bool st_stops()
    {
        d_test_suite_stop(nullptr);

        return true;
    }

    // the expected file the update case rewrites
    std::string g_update_path;

    // st_text
    //   a text check against the update case's file.
    bool st_text()
    {
        return d_test_suite_check_text(nullptr,
                                       "text",
                                       d_test_text_cstr("new\n"),
                                       d_test_text_file(g_update_path.c_str()));
    }

    dt::DTestSpec spec(
        const char* _name,
        bool (*_fn)()
    )
    {
        dt::DTestSpec s; s.name = _name; s.descriptor = "d"; s.fn = _fn;

        return s;
    }

    // module M: block B1 = {ok (pass), bad (fail)}, block B2 = {ok2 (pass)}
    dt::DModuleSpec fixture()
    {
        dt::DModuleSpec m; m.name = "M"; m.descriptor = "md";
        dt::DBlockSpec b1; b1.name = "B1"; b1.descriptor = "";
        b1.tests.push_back(spec("ok",  &st_pass));
        b1.tests.push_back(spec("bad", &st_fail));
        dt::DBlockSpec b2; b2.name = "B2"; b2.descriptor = "";
        b2.tests.push_back(spec("ok2", &st_pass));
        m.blocks.push_back(b1); m.blocks.push_back(b2);

        return m;
    }

    // a one-block module of the given tests
    dt::DModuleSpec of(
        const char*                       _name,
        const std::vector<dt::DTestSpec>& _tests
    )
    {
        dt::DModuleSpec m; m.name = _name; m.descriptor = "d";
        dt::DBlockSpec b; b.name = "blk"; b.descriptor = "";
        b.tests = _tests;
        m.blocks.push_back(b);

        return m;
    }

    // a path in the leaf's output directory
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

    // read_file
    //   a file whole, or the empty string.
    std::string read_file(
        const std::string& _path
    )
    {
        std::ifstream in(_path.c_str(), std::ios::binary);

        return std::string(std::istreambuf_iterator<char>(in),
                           std::istreambuf_iterator<char>());
    }

    // scratch
    //   an anonymous temporary file, or nullptr; Microsoft's runtime is
    // given tmpfile_s, as it deprecates tmpfile.
    std::FILE* scratch()
    {
#if D_ENV_COMPILER_MSVC_FAMILY
        std::FILE* file = nullptr;

        return (tmpfile_s(&file) == 0) ? file : nullptr;
#else
        return std::tmpfile();
#endif  // D_ENV_COMPILER_MSVC_FAMILY
    }
}

// tests_settings_defaults
//   the option set's defaults are the C face's knobs.
bool tests_settings_defaults()
{
    bool                      ok = true;
    const dt::DTestOptionSet o  = dt::default_test_options();

    ok = D_TD_CHECK(static_cast<int>(dt::color(o)) ==
                    D_INTERNAL_TEST_SUITE_COLOR)                         && ok;
    ok = D_TD_CHECK(dt::show_timing(o) ==
                    (D_INTERNAL_TEST_SUITE_TIMING != 0))                 && ok;
    ok = D_TD_CHECK(static_cast<int>(dt::time_unit(o)) ==
                    D_INTERNAL_TEST_SUITE_TIME_UNIT)                     && ok;
    ok = D_TD_CHECK(dt::stop_on_failure(o) ==
                    (D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE != 0))        && ok;
    ok = D_TD_CHECK(dt::max_failures(o) ==
                    static_cast<std::size_t>(
                        D_INTERNAL_TEST_SUITE_MAX_FAILURES))             && ok;
    ok = D_TD_CHECK(dt::run_repeat(o) ==
                    static_cast<std::size_t>(D_INTERNAL_TEST_SUITE_REPEAT))
                                                                         && ok;
    ok = D_TD_CHECK(static_cast<int>(dt::run_repeat_until(o)) ==
                    D_INTERNAL_TEST_SUITE_REPEAT_UNTIL)                  && ok;
    ok = D_TD_CHECK(dt::run_update(o) ==
                    (D_INTERNAL_TEST_SUITE_UPDATE != 0))                 && ok;
    ok = D_TD_CHECK(dt::show_table(o) ==
                    (D_INTERNAL_TEST_SUITE_TABLE != 0))                  && ok;
    ok = D_TD_CHECK(dt::report_console(o) == d_test_suite_console())     && ok;
    ok = D_TD_CHECK(dt::run_filter(o).empty())                               && ok;

    return ok;
}

// tests_settings_parse
//   parse_command_line reads the C face's flags into a set.
bool tests_settings_parse()
{
    bool        ok      = true;
    std::FILE*  quiet   = scratch();
    std::string path;

    ok = D_TD_CHECK(quiet != nullptr) && ok;

    dt::DTestOptionSet o = dt::default_test_options();
    o.console             = quiet;

    char* argv[] = { const_cast<char*>("tests"),
                     const_cast<char*>("--failures"),
                     const_cast<char*>("--no-table"),
                     const_cast<char*>("--filter=B2"),
                     const_cast<char*>("--color=always"),
                     const_cast<char*>("--timing"),
                     const_cast<char*>("--time-unit=us"),
                     const_cast<char*>("--stop-on-failure"),
                     const_cast<char*>("--max-failures=5"),
                     const_cast<char*>("--repeat=4"),
                     const_cast<char*>("--repeat-until=failure"),
                     const_cast<char*>("--update"),
                     const_cast<char*>("--output=report.txt") };

    ok = D_TD_CHECK(dt::parse_command_line(13, argv, o, &path) == 0)    && ok;
    ok = D_TD_CHECK(dt::show(o) == dt::DTestShow::failures_and_skipped) && ok;
    ok = D_TD_CHECK(!dt::show_table(o))                                      && ok;
    ok = D_TD_CHECK(dt::run_filter(o) == "B2")                              && ok;
    ok = D_TD_CHECK(dt::color(o) == dt::DTestColor::always)             && ok;
    ok = D_TD_CHECK(dt::show_timing(o))                                 && ok;
    ok = D_TD_CHECK(dt::time_unit(o) == dt::DTestTimeUnit::us)          && ok;
    ok = D_TD_CHECK(dt::stop_on_failure(o))                             && ok;
    ok = D_TD_CHECK(dt::max_failures(o) == 5)                           && ok;
    ok = D_TD_CHECK(dt::run_repeat(o) == 4)                                 && ok;
    ok = D_TD_CHECK(dt::run_repeat_until(o) == dt::DTestRepeatUntil::failure)
                                                                        && ok;
    ok = D_TD_CHECK(dt::run_update(o))                                      && ok;
    ok = D_TD_CHECK(path == "report.txt")                               && ok;

    // none turns the console off; stderr is the console
    char* none[] = { const_cast<char*>("tests"),
                     const_cast<char*>("--output=none") };
    char* err[]  = { const_cast<char*>("tests"),
                     const_cast<char*>("--output=stderr") };

    ok = D_TD_CHECK(dt::parse_command_line(2, none, o) == 0)            && ok;
    ok = D_TD_CHECK((static_cast<unsigned>(dt::sinks(o)) &
                     static_cast<unsigned>(dt::DTestSink::console)) == 0u)
                                                                        && ok;
    o.sinks = dt::DTestSink::console;
    ok = D_TD_CHECK(dt::parse_command_line(2, err, o) == 0)             && ok;
    ok = D_TD_CHECK(dt::report_console(o) == stderr)                    && ok;

    // a refused value leaves the set alone; --help answers 1
    o.console    = quiet;
    char* bad[]  = { const_cast<char*>("tests"),
                     const_cast<char*>("--repeat=0") };
    char* help[] = { const_cast<char*>("tests"),
                     const_cast<char*>("--help") };

    ok = D_TD_CHECK(dt::parse_command_line(2, bad, o) == -1)            && ok;
    ok = D_TD_CHECK(dt::run_repeat(o) == 4)                                 && ok;
    ok = D_TD_CHECK(dt::parse_command_line(2, help, o) == 1)            && ok;

    if (quiet != nullptr)
    {
        std::fclose(quiet);
    }

    return ok;
}

// tests_settings_color
//   colour wraps the verdicts, the table's results and the assessment; never
// wraps nothing.
bool tests_settings_color()
{
    bool ok = true;
    held always;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &always.os;
    o.color               = dt::DTestColor::always;

    int               code = dt::run_module(fixture(), "title", nullptr, o);
    const std::string text = always.read();

    ok = D_TD_CHECK(code == 1)                                           && ok;
    ok = D_TD_CHECK(has(text, D_TEST_SUITE_SGR_PASS "[PASS]"
                              D_TEST_SUITE_SGR_RESET " ok"))             && ok;
    ok = D_TD_CHECK(has(text, D_TEST_SUITE_SGR_FAIL "[FAIL]"
                              D_TEST_SUITE_SGR_RESET " bad"))            && ok;
    ok = D_TD_CHECK(has(text, "| " D_TEST_SUITE_SGR_FAIL "FAIL"
                              D_TEST_SUITE_SGR_RESET "   | 2 "))         && ok;
    ok = D_TD_CHECK(has(text, D_TEST_SUITE_SGR_FAIL "[FAIL]"
                              D_TEST_SUITE_SGR_RESET " SOME TESTS"))     && ok;

    held never;

    o.ostream = &never.os;
    o.color   = dt::DTestColor::never;
    code      = dt::run_module(fixture(), "title", nullptr, o);

    const std::string plain = never.read();

    ok = D_TD_CHECK(!has(plain, "\033["))                                && ok;
    ok = D_TD_CHECK(has(plain, "[FAIL] bad"))                            && ok;

    return ok;
}

// tests_settings_timing
//   a timed run gives each row, each module and the run its time, and the
// table a TIME column; an untimed one none.
bool tests_settings_timing()
{
    bool ok = true;
    held timed;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &timed.os;
    o.show_timing         = true;
    o.time_unit           = dt::DTestTimeUnit::ns;

    (void)dt::run_module(fixture(), "title", nullptr, o);

    const std::string text = timed.read();

    ok = D_TD_CHECK(has(text, "(1 check, "))                             && ok;
    ok = D_TD_CHECK(has(text, " ns)\n"))                                 && ok;
    ok = D_TD_CHECK(has(text, "| DESCRIPTION | TIME"))                   && ok;
    ok = D_TD_CHECK(has(text, "Time: "))                                 && ok;
    ok = D_TD_CHECK(has(text, "   time: "))                              && ok;

    held untimed;

    o.ostream     = &untimed.os;
    o.show_timing = false;
    (void)dt::run_module(fixture(), "title", nullptr, o);

    const std::string plain = untimed.read();

    ok = D_TD_CHECK(!has(plain, "TIME"))                                 && ok;
    ok = D_TD_CHECK(!has(plain, "Time: "))                               && ok;
    ok = D_TD_CHECK(has(plain, "(1 check)\n"))                           && ok;

    return ok;
}

// tests_settings_stop
//   stop_on_failure, max_failures and a test's d_test_suite_stop end a run:
// the tests after are NOT RUN, counted, and fail the run.
bool tests_settings_stop()
{
    bool ok = true;
    held stopped;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &stopped.os;
    o.stop_on_failure     = true;

    int               code = dt::run_module(fixture(), "title", nullptr, o);
    const std::string text = stopped.read();

    ok = D_TD_CHECK(code == 1)                                           && ok;
    ok = D_TD_CHECK(has(text, "[NOT RUN] ok2"))                          && ok;
    ok = D_TD_CHECK(has(text, "| NOT RUN | 3 "))                         && ok;
    ok = D_TD_CHECK(has(text, "not run: 1"))                             && ok;
    ok = D_TD_CHECK(has(text, "Stopped early: 1 test not run"))          && ok;
    ok = D_TD_CHECK(has(text, "B2 unit test not run"))                   && ok;

    // max_failures: two failures, then the rest not run
    {
        dt::DTestRunControl control;
        dt::DTestOptionSet   m = dt::default_test_options();

        m.max_failures = 2;

        const dt::DModuleRun run =
            dt::run_module_tests(of("F", { spec("a", &st_fail),
                                           spec("b", &st_fail),
                                           spec("c", &st_fail),
                                           spec("d", &st_pass) }),
                                 m,
                                 control);

        ok = D_TD_CHECK(control.failures == 2)                           && ok;
        ok = D_TD_CHECK(control.stopped)                                 && ok;
        ok = D_TD_CHECK(run.blocks[0][2].not_run)                        && ok;
        ok = D_TD_CHECK(run.blocks[0][3].not_run)                        && ok;
        ok = D_TD_CHECK(run.blocks[0][3].status == dt::DTestStatus::pending) && ok;
    }

    // a test that stops the run passes; the one after is not run
    {
        dt::DTestRunControl control;
        const dt::DModuleRun run =
            dt::run_module_tests(of("S", { spec("stops", &st_stops),
                                           spec("after", &st_pass) }),
                                 dt::default_test_options(),
                                 control);

        ok = D_TD_CHECK(run.blocks[0][0].passed())                       && ok;
        ok = D_TD_CHECK(run.blocks[0][1].not_run)                        && ok;
        ok = D_TD_CHECK(!d_test_suite_take_stop())                       && ok;
    }

    return ok;
}

// tests_settings_filter_table
//   the filter runs only the tests whose path holds it, and leaves the rest
// out of every view; the table can be left out.
bool tests_settings_filter_table()
{
    bool ok = true;
    held filtered;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &filtered.os;
    o.filter              = "B2";

    int               code = dt::run_module(fixture(), "title", nullptr, o);
    const std::string text = filtered.read();

    ok = D_TD_CHECK(code == 0)                                           && ok;
    ok = D_TD_CHECK(has(text, "[PASS] ok2"))                             && ok;
    ok = D_TD_CHECK(!has(text, " bad"))                                  && ok;
    ok = D_TD_CHECK(!has(text, "B1"))                                    && ok;
    ok = D_TD_CHECK(has(text, "|-- results table (M) --|"))              && ok;

    held untabled;

    o.ostream = &untabled.os;
    o.filter.clear();
    o.table   = false;
    (void)dt::run_module(fixture(), "title", nullptr, o);

    ok = D_TD_CHECK(!has(untabled.read(), "results table"))              && ok;

    return ok;
}

// tests_settings_repeat
//   a repeated run reports each run under its heading, then the runs'
// totals; until failure ends at the first failing run.
bool tests_settings_repeat()
{
    bool ok = true;
    held three;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &three.os;
    o.repeat              = 3;

    int code = dt::run_module(of("R", { spec("p", &st_pass) }), "title",
                              nullptr, o);
    const std::string text = three.read();

    ok = D_TD_CHECK(code == 0)                                           && ok;
    ok = D_TD_CHECK(has(text, "-- run 3 of 3 --"))                       && ok;
    ok = D_TD_CHECK(has(text, "runs:    3 (3 passed, 0 failed)"))        && ok;
    ok = D_TD_CHECK(has(text, "tests:   3 (0 failed"))                   && ok;

    held until;

    o.ostream      = &until.os;
    o.repeat       = 5;
    o.repeat_until = dt::DTestRepeatUntil::failure;

    std::vector<dt::DModuleSpec> mods;
    mods.push_back(fixture());
    code = dt::run_suite("S", "sd", mods, "title", o);

    const std::string fails = until.read();

    ok = D_TD_CHECK(code == 1)                                           && ok;
    ok = D_TD_CHECK(has(fails, "runs:    1 (0 passed, 1 failed)"))       && ok;
    ok = D_TD_CHECK(!has(fails, "-- run 2 of 5 --"))                     && ok;

    return ok;
}

// tests_settings_update
//   with the update mode on, a text check against a file that differs
// rewrites it and fails, and the run closes saying what to do next; off,
// the file stays.
bool tests_settings_update()
{
    bool ok = true;

    g_update_path = out_path("dtest_cpp_update.txt");

    {
        std::ofstream f(g_update_path.c_str(), std::ios::binary);

        f << "old\n";
        ok = D_TD_CHECK(static_cast<bool>(f)) && ok;
    }

    held off;

    dt::DTestOptionSet o = dt::default_test_options();
    o.ostream             = &off.os;

    (void)dt::run_module(of("U", { spec("t", &st_text) }), "title", nullptr,
                         o);
    ok = D_TD_CHECK(read_file(g_update_path) == "old\n")                 && ok;
    ok = D_TD_CHECK(!has(off.read(), "expected text"))                   && ok;

    held on;

    o.ostream = &on.os;
    o.update  = true;

    const int         code = dt::run_module(of("U", { spec("t", &st_text) }),
                                            "title", nullptr, o);
    const std::string text = on.read();

    ok = D_TD_CHECK(code == 1)                                           && ok;
    ok = D_TD_CHECK(read_file(g_update_path) == "new\n")                 && ok;
    ok = D_TD_CHECK(has(text, "updated "))                               && ok;
    ok = D_TD_CHECK(has(text, "1 expected text updated: review it "
                              "(git diff), then run again"))             && ok;
    ok = D_TD_CHECK(!d_test_suite_updating(nullptr) ||
                    (D_INTERNAL_TEST_SUITE_UPDATE != 0))                 && ok;

    (void)std::remove(g_update_path.c_str());

    return ok;
}

// tests_settings_argv
//   the argv runners: the command line over the defaults, an output file
// they open and close, --help passing and a refused argument an error.
bool tests_settings_argv()
{
    bool              ok     = true;
    const std::string path   = out_path("dtest_cpp_argv.txt");
    const std::string output = "--output=" + path;

    char* argv[] = { const_cast<char*>("tests"),
                     const_cast<char*>("--repeat=2"),
                     const_cast<char*>(output.c_str()),
                     const_cast<char*>("--color=never") };

    ok = D_TD_CHECK(dt::run_module(4, argv, fixture(), "title") == 1)   && ok;

    const std::string text = read_file(path);

    ok = D_TD_CHECK(has(text, "-- run 2 of 2 --"))                       && ok;
    ok = D_TD_CHECK(has(text, "runs:    2 (0 passed, 2 failed)"))        && ok;

    std::vector<dt::DModuleSpec> mods;
    mods.push_back(of("P", { spec("p", &st_pass) }));

    char* quiet[] = { const_cast<char*>("tests"),
                      const_cast<char*>(output.c_str()) };

    ok = D_TD_CHECK(dt::run_suite(2, quiet, "S", "sd", mods, "title") == 0)
                                                                         && ok;

    char* bad[] = { const_cast<char*>("tests"),
                    const_cast<char*>("--colour=always"),
                    const_cast<char*>(output.c_str()) };

    ok = D_TD_CHECK(dt::run_module(3, bad, fixture(), "title") ==
                    D_TEST_SUITE_EXIT_ERROR)                             && ok;

    (void)std::remove(path.c_str());

    return ok;
}

NS_END  // testing
NS_END  // djinterp
