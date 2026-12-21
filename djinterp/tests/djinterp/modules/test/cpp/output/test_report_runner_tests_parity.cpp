/*******************************************************************************
* djinterp [test.output]                     test_report_runner_tests_parity.cpp
*
*   Section X of the DReportBuilder suite: parity with C's builder,
* test_report_runner.h. The C builder is the C++'s in C, so the two are held
* to one console by test: the same random calls, drawn from a fixed
* xorshift64 seed, go to a builder in each tier, each writing to a file of
* its own, and the two files, the exit codes and the reports' tallies must
* agree.
*
*     tests_report_runner_parity_console  300 random runs: modules with and
*                                         without descriptions, units run and
*                                         known, rich units of checks with
*                                         values, named tests and counted
*                                         rows of every status (timed, not
*                                         run, with what they said), closes
*                                         anywhere; in colour and not, in
*                                         every unit of time; then finish
*     tests_report_runner_parity_table    the table runner, passing, failing
*                                         and empty
*     tests_report_runner_parity_values   D_CHECK_EQ beside the C checks of
*                                         a value, integers to their
*                                         extremes, truth values, strings
*
*   A difference prints the run and the first line the two disagree on.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/output/test_report_runner_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "test_report_runner_tests.hpp"  // corresponding header
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_runner.h"  // the C builder


NS_DJINTERP
NS_TESTING

namespace
{

// parity_rng
//   class: xorshift64, from a fixed seed, so a failure reproduces.
class parity_rng
{
public:
    explicit parity_rng(re_std::uint64_t _seed)
        : m_state(_seed)
    {}

    re_std::uint64_t next()
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 7;
        m_state ^= m_state << 17;

        return m_state;
    }

    std::size_t below(std::size_t _n)
    {
        return (_n == 0) ? 0 : static_cast<std::size_t>(next() % _n);
    }

    bool chance(std::size_t _percent)
    {
        return below(100) < _percent;
    }

private:
    re_std::uint64_t m_state;
};

// parity_text
//   a short random text, empty now and then, of letters, digits, spaces,
// tabs, braces and percent signs (which a printf would misread).
std::string parity_text(parity_rng& _rng)
{
    static const char* const k_bits[] = { "a", "b", "Q", "7", "_", "-",
                                          ".", "{", "}", " ", "\t", "%",
                                          "%s", "x y", "==", "()" };
    const std::size_t n   = _rng.below(5);
    std::string       out;

    for (std::size_t i = 0; i < n; ++i)
    {
        out += k_bits[_rng.below(sizeof(k_bits) / sizeof(k_bits[0]))];
    }

    return out;
}

// parity_pass, parity_fail_fn
//   the tests a run calls: one passes, one fails.
bool parity_pass()
{
    return true;
}

bool parity_fail_fn()
{
    return false;
}

// parity_diff
//   reports the first line two consoles disagree on; always false.
bool parity_diff(std::size_t        _run,
                 const std::string& _c,
                 const std::string& _cpp)
{
    std::size_t i    = 0;
    std::size_t line = 1;

    while ( (i < _c.size())    &&
            (i < _cpp.size())  &&
            (_c[i] == _cpp[i]) )
    {
        line += (_c[i] == '\n') ? 1u : 0u;
        ++i;
    }

    const std::size_t c_end   = _c.find('\n', i);
    const std::size_t cpp_end = _cpp.find('\n', i);
    const std::size_t c_from  = _c.rfind('\n', (i == 0) ? 0 : i - 1);
    const std::size_t from    = (c_from == std::string::npos) ? 0
                                                              : c_from + 1;

    std::printf("        run %zu: the consoles part at line %zu\n"
                "          C:   [%s]\n"
                "          C++: [%s]\n",
                _run, line,
                _c.substr(from, (c_end == std::string::npos)
                                    ? std::string::npos
                                    : c_end - from).c_str(),
                _cpp.substr(from, (cpp_end == std::string::npos)
                                      ? std::string::npos
                                      : cpp_end - from).c_str());

    return false;
}

// parity_pair
//   a builder in each tier, each writing to its own scratch file, with the
// same colour and unit of time.
struct parity_pair
{
    parity_pair(int _color, int _time_unit)
        : cpp_cap("dtest_rr_parity_cpp.txt"),
          c_cap("dtest_rr_parity_c.txt"),
          cpp(),
          c()
    {
        cpp.set_file(cpp_cap.file());
        cpp.options().set<dt::DTestOption::color>(
            static_cast<dt::DTestColor>(_color));
        cpp.options().set<dt::DTestOption::time_unit>(
            static_cast<dt::DTestTimeUnit>(_time_unit));

        d_test_report_builder_init(&c);
        d_test_report_builder_set_file(&c, c_cap.file());
        c.options.color     = _color;
        c.options.time_unit = _time_unit;
    }

    ~parity_pair()
    {
        d_test_report_builder_free(&c);
    }

    parity_pair(const parity_pair&)            = delete;
    parity_pair& operator=(const parity_pair&) = delete;

    bool valid() const
    {
        return (cpp_cap.valid() && c_cap.valid());
    }

    DRrCapture                    cpp_cap;  // the C++ builder's console
    DRrCapture                    c_cap;    // the C builder's
    dt::DReportBuilder            cpp;      // the C++ builder
    struct dj_test_report_builder c;        // the C builder
};

// parity_row
//   one random counted row, built whole in each tier and handed to each
// builder.
bool parity_row(parity_rng& _rng, parity_pair& _p)
{
    const int                   status = static_cast<int>(_rng.below(5));
    const std::string           name   = parity_text(_rng);
    const std::string           desc   = parity_text(_rng);
    const std::size_t           said   = _rng.below(3);
    dt::DReportCheck            row(desc,
                                    static_cast<dt::DTestStatus>(status));
    struct dj_test_report_check c_row;

    if (!d_test_report_check_init_detail(&c_row, desc.c_str(),
                                         static_cast<dj_test_status>(status),
                                         name.c_str(), NULL, NULL))
    {
        return false;
    }

    row.expression     = name;
    row.counted        = _rng.chance(80);
    row.count          = _rng.below(14);
    row.count_failed   = _rng.below(3);
    row.timed          = _rng.chance(50);
    row.elapsed_ns     = static_cast<double>(_rng.below(5000000000ull));
    row.not_run        = _rng.chance(10);
    c_row.counted      = row.counted;
    c_row.count        = row.count;
    c_row.count_failed = row.count_failed;
    c_row.timed        = row.timed;
    c_row.elapsed_ns   = row.elapsed_ns;
    c_row.not_run      = row.not_run;

    for (std::size_t k = 0; k < said; ++k)
    {
        const std::string line = parity_text(_rng);

        row.said.push_back(line);

        if (!d_test_report_check_say_n(&c_row, line.data(), line.size()))
        {
            d_test_report_check_free(&c_row);

            return false;
        }
    }

    _p.cpp.check(row);
    d_test_report_builder_take_row(&_p.c, &c_row);

    // a row with no unit open stays the caller's
    d_test_report_check_free(&c_row);

    return true;
}

// parity_step
//   one random call, to both builders.
bool parity_step(parity_rng& _rng, parity_pair& _p)
{
    switch (_rng.below(9))
    {
        case 0:
        {
            const std::string name = parity_text(_rng);
            const std::string desc = _rng.chance(50) ? parity_text(_rng)
                                                     : std::string();

            _p.cpp.module(name, desc);
            (void)d_test_report_builder_module(&_p.c, name.c_str(),
                                               desc.c_str());

            break;
        }

        case 1:
        {
            const std::string     name = parity_text(_rng);
            const std::size_t     pick = _rng.below(3);
            dt::DTestPredicateFn  fn   = (pick == 0) ? &parity_pass
                                       : (pick == 1) ? &parity_fail_fn
                                                     : nullptr;

            if (_p.cpp.run(name, fn) !=
                d_test_report_builder_run(&_p.c, name.c_str(), fn))
            {
                return false;
            }

            break;
        }

        case 2:
        {
            const std::string name = parity_text(_rng);
            const bool        ok   = _rng.chance(70);

            _p.cpp.unit(name, ok);
            d_test_report_builder_unit(&_p.c, name.c_str(), ok);

            break;
        }

        case 3:
        {
            const std::string name = parity_text(_rng);

            if (_rng.chance(50))
            {
                const std::string desc = parity_text(_rng);

                _p.cpp.open_unit(name, desc);
                d_test_report_builder_open_unit(&_p.c, name.c_str(),
                                                desc.c_str());
            }
            else
            {
                _p.cpp.open_unit(name);
                d_test_report_builder_open_unit(&_p.c, name.c_str(), NULL);
            }

            break;
        }

        case 4:
        {
            const std::string ex = parity_text(_rng);
            const std::string ee = parity_text(_rng);
            const std::string ea = parity_text(_rng);
            const bool        ok = _rng.chance(70);

            _p.cpp.check(ex, ee, ea, ok);
            d_test_report_builder_check(&_p.c, ex.c_str(), ee.c_str(),
                                        ea.c_str(), ok);

            break;
        }

        case 5:
        {
            const std::string name = parity_text(_rng);
            const std::string desc = parity_text(_rng);
            const bool        ok   = _rng.chance(70);

            _p.cpp.check(name, desc, ok);
            d_test_report_builder_check_test(&_p.c, name.c_str(),
                                             desc.c_str(), ok);

            break;
        }

        case 6:
        case 7:
        {
            return parity_row(_rng, _p);
        }

        default:
        {
            _p.cpp.close_unit();
            d_test_report_builder_close_unit(&_p.c);

            break;
        }
    }

    return true;
}

// parity_same_report
//   whether the two reports' tallies agree, at every level.
bool parity_same_report(const dt::DTestReport&       _cpp,
                        const struct dj_test_report* _c)
{
    if ( (_cpp.modules.size() != _c->module_count)                  ||
         (_cpp.total_units() != d_test_report_total_units(_c))      ||
         (_cpp.passed_units() != d_test_report_passed_units(_c))    ||
         (_cpp.failed_units() != d_test_report_failed_units(_c))    ||
         (_cpp.total_checks() != d_test_report_total_checks(_c))    ||
         (_cpp.passed_checks() != d_test_report_passed_checks(_c))  ||
         (_cpp.failed_checks() != d_test_report_failed_checks(_c)) )
    {
        return false;
    }

    for (std::size_t m = 0; m < _c->module_count; ++m)
    {
        if (_cpp.modules[m].units.size() != _c->modules[m].unit_count)
        {
            return false;
        }
    }

    return true;
}

}  // namespace

/*
tests_report_runner_parity_console
  300 random runs, each a random sequence of calls to a builder in each
tier, then finish: the two consoles match byte for byte, the exit codes
match, and so do the reports' tallies.
*/
bool tests_report_runner_parity_console()
{
    parity_rng rng(0x5EED0011ull);

    for (std::size_t run = 0; run < 300; ++run)
    {
        const int   color = rng.chance(30) ? D_TEST_SUITE_COLOR_ALWAYS
                                           : D_TEST_SUITE_COLOR_NEVER;
        const int   unit  = static_cast<int>(rng.below(5));
        parity_pair p(color, unit);

        D_RR_CHECK(p.valid());

        const std::size_t steps = rng.below(40);

        for (std::size_t s = 0; s < steps; ++s)
        {
            D_RR_CHECK(parity_step(rng, p));
        }

        const int cpp_code = p.cpp.finish();
        const int c_code   = d_test_report_builder_finish(&p.c);

        const std::string cpp_text = p.cpp_cap.text();
        const std::string c_text   = p.c_cap.text();

        // the consoles
        if (c_text != cpp_text)
        {
            return parity_diff(run, c_text, cpp_text);
        }

        D_RR_CHECK(c_code == cpp_code);
        D_RR_CHECK(!p.c.lost);
        D_RR_CHECK(parity_same_report(p.cpp.report(), &p.c.report));
    }

    return true;
}

/*
tests_report_runner_parity_table
  The table runner in each tier, over the same tables (all passing, one
failing, and empty), prints the same console and answers the same.
*/
bool tests_report_runner_parity_table()
{
    static const char* const        names[3] = { "first", "second", "" };
    static const dt::DTestPredicateFn passing[3] =
        { &parity_pass, &parity_pass, &parity_pass };
    static const dt::DTestPredicateFn failing[3] =
        { &parity_pass, &parity_fail_fn, &parity_pass };

    for (std::size_t pass = 0; pass < 3; ++pass)
    {
        DRrCapture         cpp_cap("dtest_rr_parity_table_cpp.txt");
        DRrCapture         c_cap("dtest_rr_parity_table_c.txt");
        dt::DTestOptionSet opts = dt::default_test_options();
        std::string        cpp_names[3];
        std::size_t        count = (pass == 2) ? 0u : 3u;
        const dt::DTestPredicateFn* fns = (pass == 1) ? failing : passing;
        struct dj_test_suite_options c_opts;

        D_RR_CHECK(cpp_cap.valid() && c_cap.valid());

        for (std::size_t i = 0; i < 3; ++i)
        {
            cpp_names[i] = names[i];
        }

        // the C++ table runner's console is the options' console stream
        opts.set<dt::DTestOption::console>(cpp_cap.file());
        opts.set<dt::DTestOption::color>(dt::DTestColor::never);

        d_test_suite_options_init(&c_opts);
        c_opts.stream = c_cap.file();
        c_opts.color  = D_TEST_SUITE_COLOR_NEVER;

        const int cpp_code = dt::run_named_tests("table", "a table",
                                                 cpp_names, fns, count,
                                                 opts);
        const int c_code   = d_test_report_run_named_tests("table", "a table",
                                                           names, fns, count,
                                                           &c_opts);

        const std::string cpp_text = cpp_cap.text();
        const std::string c_text   = c_cap.text();

        if (c_text != cpp_text)
        {
            return parity_diff(pass, c_text, cpp_text);
        }

        D_RR_CHECK(c_code == cpp_code);
        D_RR_CHECK(rr_contains(c_text, "TESTING MODULE: table\n"));
    }

    return true;
}

/*
tests_report_runner_parity_values
  D_CHECK_EQ beside D_TEST_REPORT_CHECK_INT, _UINT, _BOOL and _STR over the
same values prints the same lines: integers to their extremes, truth values,
and strings.
*/
bool tests_report_runner_parity_values()
{
    parity_pair         p(D_TEST_SUITE_COLOR_NEVER, D_TEST_SUITE_TIME_AUTO);
    const re_std::int64_t  highest = 9223372036854775807LL;
    const re_std::int64_t  lowest  = -highest - 1;
    const re_std::uint64_t top     = ~re_std::uint64_t(0);
    const re_std::int64_t  minus   = -5;
    const bool             yes     = true;
    const std::string      ab      = "ab";

    D_RR_CHECK(p.valid());

    p.cpp.module("values");
    p.cpp.open_unit("checks");
    (void)d_test_report_builder_module(&p.c, "values", NULL);
    d_test_report_builder_open_unit(&p.c, "checks", NULL);

    D_CHECK_EQ(p.cpp, lowest, lowest);
    D_CHECK_EQ(p.cpp, highest, lowest);
    D_CHECK_EQ(p.cpp, top, top);
    D_CHECK_EQ(p.cpp, minus, re_std::int64_t(5));
    D_CHECK_EQ(p.cpp, yes, false);
    D_CHECK_EQ(p.cpp, ab, std::string("ab"));
    D_CHECK_EQ(p.cpp, ab, std::string("abc"));

    (void)D_TEST_REPORT_CHECK_INT(&p.c, lowest, lowest);
    (void)D_TEST_REPORT_CHECK_INT(&p.c, highest, lowest);
    (void)D_TEST_REPORT_CHECK_UINT(&p.c, top, top);
    (void)D_TEST_REPORT_CHECK_INT(&p.c, minus, re_std::int64_t(5));
    (void)D_TEST_REPORT_CHECK_BOOL(&p.c, yes, false);
    (void)D_TEST_REPORT_CHECK_STR(&p.c, ab.c_str(), "ab");
    (void)D_TEST_REPORT_CHECK_STR(&p.c, ab.c_str(), "abc");

    p.cpp.close_unit();
    d_test_report_builder_close_unit(&p.c);

    const std::string cpp_text = p.cpp_cap.text();
    const std::string c_text   = p.c_cap.text();

    // the expressions differ only where C must name a string's text: the
    // values and verdicts must not
    D_RR_CHECK(rr_contains(c_text,
                           "    [PASS] lowest  (expected "
                           "-9223372036854775808, got "
                           "-9223372036854775808)\n"
                           "    [FAIL] highest  (expected "
                           "-9223372036854775808, got "
                           "9223372036854775807)\n"
                           "    [PASS] top  (expected 18446744073709551615, "
                           "got 18446744073709551615)\n"
                           "    [FAIL] minus  (expected 5, got -5)\n"
                           "    [FAIL] yes  (expected false, got true)\n"));
    D_RR_CHECK(rr_contains(cpp_text,
                           "    [PASS] lowest  (expected "
                           "-9223372036854775808, got "
                           "-9223372036854775808)\n"
                           "    [FAIL] highest  (expected "
                           "-9223372036854775808, got "
                           "9223372036854775807)\n"
                           "    [PASS] top  (expected 18446744073709551615, "
                           "got 18446744073709551615)\n"
                           "    [FAIL] minus  (expected 5, got -5)\n"
                           "    [FAIL] yes  (expected false, got true)\n"));
    D_RR_CHECK(rr_contains(c_text,
                           "    [PASS] ab.c_str()  (expected ab, got ab)\n"
                           "    [FAIL] ab.c_str()  (expected abc, got ab)\n"
                           "    [FAIL] checks unit test failed\n"));
    D_RR_CHECK(rr_contains(cpp_text,
                           "    [PASS] ab  (expected ab, got ab)\n"
                           "    [FAIL] ab  (expected abc, got ab)\n"
                           "    [FAIL] checks unit test failed\n"));

    return true;
}

NS_END  // testing
NS_END  // djinterp
