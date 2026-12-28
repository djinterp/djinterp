/*******************************************************************************
* djinterp [test.output]                            test_report_tests_parity.cpp
*
*   Section VIII of the DTestReport suite: parity with C's report model,
* test_report.h. The C model is the C++'s in C, not a face over it, so the
* two are kept one model by test: the same random operations, drawn from a
* fixed xorshift64 seed, build a report in each tier, and every figure each
* derives must agree.
*
*     tests_report_parity_verdicts    every verdict's word; counts folded
*     tests_report_parity_model       400 random runs: modules, units and
*                                     rows of every status, counted rows,
*                                     pinned and assigned verdicts; every
*                                     tally and verdict at every level
*     tests_report_parity_rates       pass rates and ratios
*     tests_report_parity_file_names  patterns and values with braces and
*                                     hostile characters; {date} and {time}
*                                     left out, as C++ reads the clock
*
*   A difference names the first place the two disagree.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/output/test_report_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.24
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "test_report_tests.hpp"  // corresponding header
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // the C model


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
//   a short random text: letters, digits, braces, placeholders and the
// characters a file name may not hold.
std::string parity_text(parity_rng& _rng)
{
    static const char* const k_bits[] = { "a", "b", "Q", "7", "_", "-",
                                          ".", "{", "}", "{module}", "{ext}",
                                          "{title}", "{index}", "/", ":",
                                          " ", "\t", "*", "?", "|", "x y" };
    const std::size_t n   = _rng.below(5);
    std::string       out;

    for (std::size_t i = 0; i < n; ++i)
    {
        out += k_bits[_rng.below(sizeof(k_bits) / sizeof(k_bits[0]))];
    }

    return out;
}

// as_cpp
//   a C text as a std::string.
std::string as_cpp(const struct dj_string& _text)
{
    return std::string(d_test_report_text(&_text), _text.size);
}

// parity_fail
//   reports where the tiers first disagree; always false.
bool parity_fail(std::size_t _run, const char* _what, std::size_t _c,
                 std::size_t _cpp)
{
    std::printf("        run %zu: %s: C %zu, C++ %zu\n",
                _run, _what, _c, _cpp);

    return false;
}

#define D_RT_SAME(_run, _what, _c, _cpp)                                       \
    do                                                                         \
    {                                                                          \
        if (static_cast<std::size_t>(_c) != static_cast<std::size_t>(_cpp))    \
        {                                                                      \
            return parity_fail((_run), (_what),                                \
                               static_cast<std::size_t>(_c),                   \
                               static_cast<std::size_t>(_cpp));                \
        }                                                                      \
    } while (0)

// parity_status_unnamed
//   constant: a status neither tier names: past DTestStatus's last value,
// unresolved, which the C++ tier names and C's dj_test_status does not.
const int parity_status_unnamed =
    static_cast<int>(dt::DTestStatus::unresolved) + 1;

// parity_fill_unit
//   one random unit in each tier: rows of every status both tiers name (and
// one neither names, past DTestStatus's last, which C's five do not reach),
// detail, counted rows with what they said, results, and a verdict pinned or
// assigned at a random step.
bool parity_fill_unit(parity_rng& _rng, dt::DReportUnit& _cpp,
                      struct dj_test_report_unit* _c)
{
    const std::size_t rows = _rng.below(7);

    for (std::size_t i = 0; i < rows; ++i)
    {
        const int         drawn  = static_cast<int>(_rng.below(6));
        const int         status = (drawn == 5) ? parity_status_unnamed
                                                : drawn;
        const std::string desc   = parity_text(_rng);
        const std::size_t kind   = _rng.below(5);

        // a verdict pinned, or only assigned, now and then
        if (_rng.chance(8))
        {
            const int v = static_cast<int>(_rng.below(4));

            if (_rng.chance(50))
            {
                _cpp.set_verdict(static_cast<dt::DReportVerdict>(v));
                d_test_report_unit_set_verdict(_c, v);
            }
            else
            {
                _cpp.verdict = static_cast<dt::DReportVerdict>(v);
                _c->verdict  = v;
            }
        }

        switch (kind)
        {
            case 0:
            {
                _cpp.add_check(desc, static_cast<dt::DTestStatus>(status));

                if (d_test_report_unit_add_check(
                        _c, desc.c_str(),
                        static_cast<dj_test_status>(status)) == NULL)
                {
                    return false;
                }

                break;
            }

            case 1:
            {
                const std::string ex = parity_text(_rng);
                const std::string ee = parity_text(_rng);
                const std::string ea = parity_text(_rng);

                _cpp.add_check(desc, static_cast<dt::DTestStatus>(status),
                               ex, ee, ea);

                if (d_test_report_unit_add_check_detail(
                        _c, desc.c_str(),
                        static_cast<dj_test_status>(status), ex.c_str(),
                        ee.c_str(), ea.c_str()) == NULL)
                {
                    return false;
                }

                break;
            }

            case 2:
            {
                const bool ok = _rng.chance(70);

                _cpp.add_result(desc, ok);

                if (d_test_report_unit_add_result(_c, desc.c_str(), ok) ==
                    NULL)
                {
                    return false;
                }

                break;
            }

            case 3:
            {
                const bool        ok = _rng.chance(70);
                const std::string ee = parity_text(_rng);
                const std::string ea = parity_text(_rng);

                _cpp.add_result(desc, ee, ea, ok);

                if (d_test_report_unit_add_result_detail(
                        _c, desc.c_str(), ee.c_str(), ea.c_str(), ok) ==
                    NULL)
                {
                    return false;
                }

                break;
            }

            default:
            {
                // a counted row, built whole
                dt::DReportCheck            row(
                    desc, static_cast<dt::DTestStatus>(status));
                struct dj_test_report_check c_row;
                const std::size_t           said = _rng.below(3);

                if (!d_test_report_check_init_with(
                        &c_row, desc.c_str(),
                        static_cast<dj_test_status>(status)))
                {
                    return false;
                }

                row.counted        = _rng.chance(80);
                row.count          = _rng.below(13);
                row.count_failed   = _rng.below(15);
                c_row.counted      = row.counted;
                c_row.count        = row.count;
                c_row.count_failed = row.count_failed;

                for (std::size_t k = 0; k < said; ++k)
                {
                    const std::string line = parity_text(_rng);

                    row.said.push_back(line);

                    if (!d_test_report_check_say_n(&c_row, line.data(),
                                                   line.size()))
                    {
                        d_test_report_check_free(&c_row);

                        return false;
                    }
                }

                _cpp.add_check(static_cast<dt::DReportCheck&&>(row));

                if (d_test_report_unit_take_check(_c, &c_row) == NULL)
                {
                    d_test_report_check_free(&c_row);

                    return false;
                }

                break;
            }
        }
    }

    _cpp.elapsed_ns = static_cast<re_std::int64_t>(_rng.below(1000000));
    _c->elapsed_ns  = _cpp.elapsed_ns;

    return true;
}

// parity_compare_unit
//   every figure of one unit, and of each of its rows.
bool parity_compare_unit(std::size_t _run, const dt::DReportUnit& _cpp,
                         const struct dj_test_report_unit* _c)
{
    D_RT_SAME(_run, "unit rows", _c->check_count, _cpp.checks.size());
    D_RT_SAME(_run, "unit verdict", _c->verdict,
              static_cast<int>(_cpp.verdict));
    D_RT_SAME(_run, "unit passed", d_test_report_unit_passed(_c),
              _cpp.passed());
    D_RT_SAME(_run, "unit total checks", d_test_report_unit_total_checks(_c),
              _cpp.total_checks());
    D_RT_SAME(_run, "unit passed checks",
              d_test_report_unit_passed_checks(_c), _cpp.passed_checks());
    D_RT_SAME(_run, "unit failed checks",
              d_test_report_unit_failed_checks(_c), _cpp.failed_checks());
    D_RT_SAME(_run, "unit elapsed", _c->elapsed_ns, _cpp.elapsed_ns);

    if (as_cpp(_c->name) != _cpp.name)
    {
        std::printf("        run %zu: unit name\n", _run);

        return false;
    }

    for (std::size_t i = 0; i < _cpp.checks.size(); ++i)
    {
        const dt::DReportCheck&            r = _cpp.checks[i];
        const struct dj_test_report_check* c = &_c->checks[i];

        D_RT_SAME(_run, "row status", c->status, static_cast<int>(r.status));
        D_RT_SAME(_run, "row passed", d_test_report_check_passed(c),
                  r.passed());
        D_RT_SAME(_run, "row made", d_test_report_check_checks_made(c),
                  r.checks_made());
        D_RT_SAME(_run, "row checks passed",
                  d_test_report_check_checks_passed(c), r.checks_passed());
        D_RT_SAME(_run, "row checks failed",
                  d_test_report_check_checks_failed(c), r.checks_failed());
        D_RT_SAME(_run, "row said", c->said_count, r.said.size());

        if ( (as_cpp(c->description) != r.description)  ||
             (as_cpp(c->expression) != r.expression)    ||
             (as_cpp(c->expected) != r.expected)        ||
             (as_cpp(c->actual) != r.actual) )
        {
            std::printf("        run %zu: row %zu's texts\n", _run, i);

            return false;
        }

        for (std::size_t k = 0; k < r.said.size(); ++k)
        {
            if (as_cpp(c->said[k]) != r.said[k])
            {
                std::printf("        run %zu: row %zu's said %zu\n",
                            _run, i, k);

                return false;
            }
        }
    }

    return true;
}

}  // namespace

///////////////////////////////////////////////////////////////////////////////
///                VIII. PARITY WITH C                                       ///
///////////////////////////////////////////////////////////////////////////////

// tests_report_parity_verdicts
//   each verdict, and values no verdict names, read the same word and the
// same pass; 5,000 random count tuples fold to the same verdict.
bool tests_report_parity_verdicts()
{
    parity_rng rng(0x5EED0001u);

    for (int v = -2; v < 7; ++v)
    {
        const dt::DReportVerdict cv = static_cast<dt::DReportVerdict>(v);

        D_RT_CHECK(std::string(d_test_report_verdict_word(v)) ==
                   dt::report_verdict_word(cv));
        D_RT_CHECK(d_test_report_verdict_is_pass(v) ==
                   dt::report_verdict_is_pass(cv));
    }

    for (std::size_t i = 0; i < 5000u; ++i)
    {
        const std::size_t p = rng.below(3);
        const std::size_t f = rng.below(2) * rng.below(3);
        const std::size_t s = rng.below(3);
        const std::size_t n = rng.below(2) * rng.below(3);
        const std::size_t e = rng.below(2) * rng.below(2);

        D_RT_SAME(i, "verdict from counts",
                  d_test_report_verdict_from_counts(p, f, s, n, e),
                  static_cast<int>(
                      dt::internal::verdict_from_counts_helper(p, f, s, n,
                                                               e)));
    }

    return true;
}

// tests_report_parity_model
//   400 random runs built the same way in both tiers: every row, unit,
// module and run figure agrees.
bool tests_report_parity_model()
{
    parity_rng rng(0x5EED0002u);

    for (std::size_t run = 0; run < 400u; ++run)
    {
        dt::DTestReport       cpp;
        struct dj_test_report c;
        const std::size_t     modules = rng.below(5);
        bool                  ok      = true;

        d_test_report_init(&c);

        for (std::size_t m = 0; (m < modules) && ok; ++m)
        {
            const std::string             name  = parity_text(rng);
            const std::string             desc  = parity_text(rng);
            const std::size_t             units = rng.below(6);
            dt::DReportModule&            cm    = cpp.module(name, desc);
            struct dj_test_report_module* x     =
                d_test_report_add_module(&c, name.c_str(), desc.c_str());

            ok = (x != NULL);

            for (std::size_t u = 0; (u < units) && ok; ++u)
            {
                const std::string uname = parity_text(rng);
                const std::size_t how   = rng.below(3);

                if (how == 0)
                {
                    // a leaf
                    const bool pass = rng.chance(75);

                    cm.add_result_unit(uname, pass);
                    ok = (d_test_report_module_add_result_unit(
                              x, uname.c_str(), pass) != NULL);
                }
                else if (how == 1)
                {
                    // filled where it is stored
                    const std::string           udesc = parity_text(rng);
                    dt::DReportUnit&            cu    =
                        cm.add_unit(dt::DReportUnit(uname, udesc));
                    struct dj_test_report_unit* xu    =
                        d_test_report_module_add_unit(x, uname.c_str(),
                                                      udesc.c_str());

                    ok = (xu != NULL) && parity_fill_unit(rng, cu, xu);
                }
                else
                {
                    // built whole, then taken
                    dt::DReportUnit            cu(uname);
                    struct dj_test_report_unit xu;

                    ok = d_test_report_unit_init_named(&xu, uname.c_str(),
                                                       NULL) &&
                         parity_fill_unit(rng, cu, &xu);

                    if (ok)
                    {
                        cm.add_unit(static_cast<dt::DReportUnit&&>(cu));
                        ok = (d_test_report_module_take_unit(x, &xu) !=
                              NULL);
                    }

                    d_test_report_unit_free(&xu);
                }
            }
        }

        D_RT_CHECK(ok);

        D_RT_SAME(run, "modules", d_test_report_total_modules(&c),
                  cpp.total_modules());
        D_RT_SAME(run, "passed modules", d_test_report_passed_modules(&c),
                  cpp.passed_modules());
        D_RT_SAME(run, "failed modules", d_test_report_failed_modules(&c),
                  cpp.failed_modules());
        D_RT_SAME(run, "units", d_test_report_total_units(&c),
                  cpp.total_units());
        D_RT_SAME(run, "passed units", d_test_report_passed_units(&c),
                  cpp.passed_units());
        D_RT_SAME(run, "failed units", d_test_report_failed_units(&c),
                  cpp.failed_units());
        D_RT_SAME(run, "checks", d_test_report_total_checks(&c),
                  cpp.total_checks());
        D_RT_SAME(run, "passed checks", d_test_report_passed_checks(&c),
                  cpp.passed_checks());
        D_RT_SAME(run, "failed checks", d_test_report_failed_checks(&c),
                  cpp.failed_checks());
        D_RT_SAME(run, "verdict", d_test_report_verdict(&c),
                  static_cast<int>(cpp.verdict()));
        D_RT_SAME(run, "passed", d_test_report_passed(&c), cpp.passed());
        D_RT_SAME(run, "exit code", d_test_report_exit_code(&c),
                  cpp.exit_code());

        for (std::size_t m = 0; m < cpp.modules.size(); ++m)
        {
            const dt::DReportModule&            cm = cpp.modules[m];
            const struct dj_test_report_module* x  = &c.modules[m];

            D_RT_SAME(run, "module units",
                      d_test_report_module_total_units(x), cm.total_units());
            D_RT_SAME(run, "module passed units",
                      d_test_report_module_passed_units(x),
                      cm.passed_units());
            D_RT_SAME(run, "module failed units",
                      d_test_report_module_failed_units(x),
                      cm.failed_units());
            D_RT_SAME(run, "module checks",
                      d_test_report_module_total_checks(x),
                      cm.total_checks());
            D_RT_SAME(run, "module passed checks",
                      d_test_report_module_passed_checks(x),
                      cm.passed_checks());
            D_RT_SAME(run, "module failed checks",
                      d_test_report_module_failed_checks(x),
                      cm.failed_checks());
            D_RT_SAME(run, "module verdict", d_test_report_module_verdict(x),
                      static_cast<int>(cm.verdict()));
            D_RT_CHECK(as_cpp(x->name) == cm.name);
            D_RT_CHECK(as_cpp(x->description) == cm.description);

            for (std::size_t u = 0; u < cm.units.size(); ++u)
            {
                if (!parity_compare_unit(run, cm.units[u], &x->units[u]))
                {
                    d_test_report_free(&c);

                    return false;
                }
            }
        }

        d_test_report_free(&c);
    }

    return true;
}

// tests_report_parity_rates
//   2,000 random pairs, small and large, zero totals, more passed than total
// and absurd counts among them: the same rate and the same ratio.
bool tests_report_parity_rates()
{
    parity_rng rng(0x5EED0003u);

    for (std::size_t i = 0; i < 2000u; ++i)
    {
        const std::size_t big     = rng.chance(10) ? 1000000007u : 200u;
        const std::size_t total   = rng.below(big);
        const std::size_t passed  =
            rng.chance(3) ? static_cast<std::size_t>(rng.next())
                          : rng.below(total + 3u);
        struct dj_string  rate    = { 0, NULL, 0 };
        struct dj_string  ratio   = { 0, NULL, 0 };

        D_RT_CHECK(d_test_report_pass_rate(passed, total, &rate));
        D_RT_CHECK(d_test_report_ratio(passed, total, &ratio));

        const bool same =
            (as_cpp(rate) == dt::report_pass_rate(passed, total)) &&
            (as_cpp(ratio) == dt::report_ratio(passed, total));

        d_string_free_contents(&rate);
        d_string_free_contents(&ratio);

        if (!same)
        {
            std::printf("        pair %zu: %zu of %zu\n", i, passed, total);

            return false;
        }
    }

    return true;
}

// tests_report_parity_file_names
//   2,000 random patterns of placeholders (all but {date} and {time}),
// literals and stray braces, with names, titles and extensions that hold
// braces, placeholders and hostile characters: the same file name.
bool tests_report_parity_file_names()
{
    static const char* const k_parts[] = { "{module}", "{title}", "{index}",
                                           "{ext}", ".", "/", "out", "{",
                                           "}", "{mod", "ule}", "_", "x" };
    parity_rng rng(0x5EED0004u);

    for (std::size_t i = 0; i < 2000u; ++i)
    {
        std::string       pattern;
        const std::size_t n      = rng.below(7);
        const std::string module = parity_text(rng);
        const std::string title  = parity_text(rng);
        const std::string ext    = parity_text(rng);
        const std::size_t index  = rng.below(1000);
        struct dj_string  name   = { 0, NULL, 0 };

        for (std::size_t k = 0; k < n; ++k)
        {
            pattern += k_parts[rng.below(sizeof(k_parts) /
                                         sizeof(k_parts[0]))];
        }

        D_RT_CHECK(d_test_report_file_name_at(pattern.c_str(),
                                              module.c_str(), index,
                                              title.c_str(), ext.c_str(),
                                              NULL, NULL, &name));

        const std::string c_name   = as_cpp(name);
        const std::string cpp_name =
            dt::expand_report_file_name(pattern, module, index, title, ext);

        d_string_free_contents(&name);

        if (c_name != cpp_name)
        {
            std::printf("        case %zu: pattern \"%s\": C \"%s\", "
                        "C++ \"%s\"\n",
                        i, pattern.c_str(), c_name.c_str(),
                        cpp_name.c_str());

            return false;
        }
    }

    return true;
}

NS_END   // testing
NS_END   // djinterp
