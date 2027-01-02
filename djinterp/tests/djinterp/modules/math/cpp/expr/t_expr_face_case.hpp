/*******************************************************************************
* djinterp [math]                                           t_expr_face_case.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 25: what an antiderivative takes not to be 0 (S797). The test includes
* the parts in order, one program; each part includes the one before it.
*   What some 40 integrands and integrals report, how each is written by cases,
* and which are refused where nothing is taken for granted; every integrand of
* section 24's tables with other variables, by cases and with nothing taken so,
* at the numbers where those parts are 0: the integrand's own antiderivative
* there, or no value; the report's other member and its being given anew; and a
* call of piecewise simplified.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_case.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CASE_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CASE_HPP 1

#include "./t_expr_face_antiderive.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::hypot, std::isfinite
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/complex.hpp"


namespace
{
    //==========================================================================
    // 25. WHAT AN ANTIDERIVATIVE TAKES NOT TO BE 0
    //==========================================================================

    // d_tests_case
    //   struct: an integrand in x, and where they are not null the bounds of an
    // integral of it; what its answer reports, each part after a comma; and
    // the answer by cases as the language writes it, "" for the answer itself
    // where nothing is reported.
    struct d_tests_case
    {
        const char* term;
        const char* from;
        const char* to;
        const char* told;
        const char* cases;
    };

    // d_tests_cases
    //   table: antiderivatives, then integrals.
    const d_tests_case d_tests_cases[] =
        {
            { "x ^ 2", D_NULLPTR, D_NULLPTR, "", "" },
            { "a * x ^ 2", D_NULLPTR, D_NULLPTR, "", "" },
            { "log(a * x)", D_NULLPTR, D_NULLPTR, "", "" },
            { "x ^ n; n: positive", D_NULLPTR, D_NULLPTR, "", "" },
            { "1 / (n * x)", D_NULLPTR, D_NULLPTR, "", "" },
            { "1 / (a ^ 2 + b ^ 2) * x", D_NULLPTR, D_NULLPTR, "", "" },
            { "1 / (n * x) + cos(n * x)", D_NULLPTR, D_NULLPTR, "", "" },
            { "x ^ n", D_NULLPTR, D_NULLPTR, "n + 1",
              "piecewise(when(n = (-1), log(x)), otherwise(x ^ (n + 1) / "
              "(n + 1)))" },
            { "x ^ n * log(x)", D_NULLPTR, D_NULLPTR, "n + 1",
              "piecewise(when(n = (-1), log(x) ^ 2 / 2), otherwise(x ^ "
              "(n + 1) * log(x) / (n + 1) - x ^ (n + 1) / (n + 1) ^ 2))" },
            { "x ^ n + x ^ m", D_NULLPTR, D_NULLPTR, "n + 1, m + 1",
              "piecewise(when(n = (-1), log(x)), otherwise(x ^ (n + 1) / "
              "(n + 1))) + piecewise(when(m = (-1), log(x)), otherwise(x ^ "
              "(m + 1) / (m + 1)))" },
            { "exp(a * x)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, x), otherwise(exp(a * x) / a))" },
            { "sin(a * x)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, 0), otherwise(-cos(a * x) / a))" },
            { "cos(a * x + b)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, cos(b) * x), otherwise(sin(a * x + b) / "
              "a))" },
            { "x * exp(a * x)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, x ^ 2 / 2), otherwise((a * x - 1) * "
              "exp(a * x) / a ^ 2))" },
            { "sin(a * x) * cos(b * x)", D_NULLPTR, D_NULLPTR, "a + b, a - b",
              "piecewise(when(a = -b, piecewise(when(b = 0, 0), "
              "otherwise(-sin(b * x) ^ 2 / (2 * b)))), when(a = b, sin(b * x) "
              "^ 2 / (2 * b)), otherwise(-cos((a + b) * x) / (2 * (a + b)) - "
              "cos((a - b) * x) / (2 * (a - b))))" },
            { "a ^ x", D_NULLPTR, D_NULLPTR, "a, a - 1",
              "piecewise(when(a = 1, x), when(a != 0, a ^ x / log(a)))" },
            { "1 / (a * x + b)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, x / b), otherwise(log(a * x + b) / a))" },
            { "sqrt(a * x + b)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, sqrt(b) * x), otherwise(2 * (a * x + b) "
              "^ (3/2) / (3 * a)))" },
            { "(a * x + b) ^ n", D_NULLPTR, D_NULLPTR, "a, n + 1",
              "piecewise(when(a = 0, b ^ n * x), when(n = (-1), log(a * x + "
              "b) / a), otherwise((a * x + b) ^ (n + 1) / (a * (n + 1))))" },
            { "1 / (x * (x + a))", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, (-1) / x), otherwise(log(x) / a - "
              "log(x + a) / a))" },
            { "1 / ((x + a) * (x + b))", D_NULLPTR, D_NULLPTR, "a - b",
              "piecewise(when(a = b, (-1) / (x + b)), otherwise(log(x + b) / "
              "(a - b) - log(x + a) / (a - b)))" },
            { "1 / (x ^ 2 + a ^ 2)", D_NULLPTR, D_NULLPTR, "a",
              "piecewise(when(a = 0, (-1) / x), otherwise(atan(x / a) / a))" },
            { "1 / (x ^ 2 + a ^ 2 + b ^ 2)", D_NULLPTR, D_NULLPTR,
              "a ^ 2 + b ^ 2",
              "piecewise(when(a ^ 2 + b ^ 2 != 0, atan(x / sqrt(a ^ 2 + b ^ "
              "2)) / sqrt(a ^ 2 + b ^ 2)))" },
            { "1 / (a * x ^ 2 + b * x + c)", D_NULLPTR, D_NULLPTR,
              "a, c - b ^ 2 / (4 * a)",
              "piecewise(when(a = 0, piecewise(when(b = 0, x / c), "
              "otherwise(log(b * x + c) / b))), when(c = b ^ 2 / (4 * a), "
              "(-2) / (2 * a * x + b)), otherwise(2 * atan((2 * a * x + b) / "
              "sqrt(4 * a * c - b ^ 2)) / sqrt(4 * a * c - b ^ 2)))" },
            { "x * log(a) + 1 / (x + a) ^ b", D_NULLPTR, D_NULLPTR, "b - 1",
              "piecewise(when(b = 1, log(a) * x ^ 2 / 2 + log(x + a)), "
              "otherwise((x + a) ^ (1 - b) / (1 - b) + log(a) * x ^ 2 / "
              "2))" },
            { "sum(k * x ^ n, k, 1, 3)", D_NULLPTR, D_NULLPTR, "n + 1",
              "piecewise(when(n = (-1), sum(k * log(x), k, 1, 3)), "
              "otherwise(sum(k * x ^ (n + 1) / (n + 1), k, 1, 3)))" },
            { "piecewise(when(m > 0, x / n), otherwise(exp(n * x)))",
              D_NULLPTR, D_NULLPTR, "n",
              "piecewise(when(n = 0, piecewise(when(m > 0, x ^ 2 / 0), "
              "otherwise(x))), when(m > 0, x ^ 2 / (2 * n)), "
              "otherwise(exp(n * x) / n))" },
            { "x", "a", "b", "", "" },
            { "x ^ n", "1", "2", "n + 1",
              "piecewise(when(n = (-1), log(2)), otherwise(2 ^ (n + 1) / "
              "(n + 1) - 1 / (n + 1)))" },
            { "exp(a * x)", "0", "1", "a",
              "piecewise(when(a = 0, 1), otherwise(exp(a) / a - 1 / a))" },
            { "sin(n * x)", "0", "pi", "n",
              "piecewise(when(n = 0, 0), otherwise(1 / n - cos(pi * n) / "
              "n))" } };

    // d_tests_told
    //   the parts _report has, as text, each after a comma.
    std::string
    d_tests_told(
        const m::expr_antiderivative_report& _report
    )
    {
        std::string told;

        for (std::size_t i = 0; i < _report.assumed.size(); ++i)
        {
            told += ( (i == 0) ? "" : ", " ) +
                    m::expr_render(_report.assumed[i]);
        }

        return told;
    }

    // d_tests_case_answer
    //   a case's antiderivative, or its integral, where _generic is what
    // becomes of what may be 0; and what it says, to _report.
    m::expr
    d_tests_case_answer(
        const d_tests_case&            _case,
        m::expr_generic                _generic,
        m::expr_antiderivative_report& _report
    )
    {
        const m::expr                  read = m::parse(_case.term);
        m::expr_antiderivative_options options;

        options.generic = _generic;

        return ( (_case.from == D_NULLPTR)
                     ? read.antiderivative("x", m::expr_declarations(),
                                           options, &_report)
                     : read.integral("x", m::parse(_case.from).term(),
                                     m::parse(_case.to).term(),
                                     m::expr_declarations(), options,
                                     &_report) );
    }

    // d_tests_case_table
    //   each case: what it reports, taken for granted and refused alike;
    // refused where it reports anything, and there alone; by cases as it is
    // written there, with nothing reported; the first that is not, named.
    void
    d_tests_case_table()
    {
        const std::size_t count = sizeof(d_tests_cases) /
                                  sizeof(d_tests_cases[0]);
        std::string       told;
        std::string       refused;
        std::string       cases;

        for (std::size_t i = 0; i < count; ++i)
        {
            const d_tests_case&           one     = d_tests_cases[i];
            const std::string             name    = std::string(one.term) +
                                                    ": ";
            const bool                    nothing = (one.told[0] == '\0');
            m::expr_antiderivative_report report[3];
            const m::expr                 answer  = d_tests_case_answer(
                one, m::expr_generic::assumed, report[0]);
            const m::expr                 strict  = d_tests_case_answer(
                one, m::expr_generic::refused, report[1]);
            const m::expr                 split   = d_tests_case_answer(
                one, m::expr_generic::cases, report[2]);
            const std::string             want    =
                ( (nothing) ? answer.str() : std::string(one.cases) );

            told    = ( ( (!told.empty()) ||
                          ( (answer.ok())                          &&
                            (d_tests_told(report[0]) == one.told)  &&
                            (d_tests_told(report[1]) == one.told)  &&
                            (report[2].assumed.empty()) ) )
                            ? told
                            : name + d_tests_told(report[0]) );
            refused = ( ( (!refused.empty()) ||
                          ( (nothing)
                                ? (strict.str() == answer.str())
                                : ( (!strict.ok()) &&
                                    (strict.error().status ==
                                         m::expr_status::no_closed_form) ) ) )
                            ? refused
                            : name + strict.str() );
            cases   = ( ( (!cases.empty()) || (split.str() == want) )
                            ? cases
                            : name + split.str() );
        }

        D_TESTS_EXPECT( (told.empty()),
                        ("what is taken not to be 0, told " + told).c_str());
        D_TESTS_EXPECT( (refused.empty()),
                        ("refused for it, or given without " + refused)
                            .c_str());
        D_TESTS_EXPECT( (cases.empty()),
                        ("by cases " + cases).c_str());

        return;
    }

    // d_tests_case_value
    //   _term's value in long double's complex numbers at _at, to _out; and
    // whether it is a finite one.
    bool
    d_tests_case_value(
        const m::expr_term&      _term,
        const m::expr_bindings&  _at,
        m::complex<long double>& _out
    )
    {
        const m::expr_result<m::complex<long double> > found =
            m::expr_evaluate<m::complex<long double> >(_term, _at);

        if (found.is_err())
        {
            return false;
        }

        _out = found.value();

        return ( (std::isfinite(_out.real())) &&
                 (std::isfinite(_out.imag())) );
    }

    // d_tests_case_state
    //   whether _answer, whose derivative by x is _slope, is an antiderivative
    // of _term where the other variables are _at, at five numbers for x: 1; 0
    // where its slope is another; -1 where it has no value at most of those
    // where _term has one; and 2 where _term has one at none.
    int
    d_tests_case_state(
        const m::expr_term&     _answer,
        const m::expr_term&     _slope,
        const m::expr_term&     _term,
        const m::expr_bindings& _at
    )
    {
        static const double points[] = { 0.37, 0.83, 1.41, 2.23, 3.1 };
        int                 right    = 0;
        int                 wrong    = 0;
        int                 none     = 0;

        for (std::size_t i = 0; i < sizeof(points) / sizeof(points[0]); ++i)
        {
            m::expr_bindings        at = _at;
            m::complex<long double> want;
            m::complex<long double> have;
            m::complex<long double> slope;

            at.at("x", points[i]);

            if (!d_tests_case_value(_term, at, want))
            {
                continue;
            }

            if ( (!d_tests_case_value(_answer, at, have)) ||
                 (!d_tests_case_value(_slope, at, slope)) )
            {
                ++none;

                continue;
            }

            const long double size = std::hypot(want.real(), want.imag());
            const long double off  = std::hypot(want.real() - slope.real(),
                                                want.imag() - slope.imag());

            right += ( (off <= 1.0e-7L * (1.0L + size)) ? 1 : 0 );
            wrong += ( (off <= 1.0e-7L * (1.0L + size)) ? 0 : 1 );
        }

        if ( (right + wrong + none) < 2 )
        {
            return 2;
        }

        return ( (wrong > 0) ? 0 : ( (none > right) ? -1 : 1 ) );
    }

    // d_tests_case_places
    //   the numbers _names are given in turn: each 0, 1 and -1 while the others
    // are 2, 3, 5 and on; every one of them 2; and the first the opposite of
    // the second.
    std::vector<m::expr_bindings>
    d_tests_case_places(
        const std::vector<std::string>& _names
    )
    {
        static const double           others[] = { 2.0, 3.0, 5.0, 7.0, 11.0 };
        std::vector<m::expr_bindings> made;

        for (std::size_t i = 0; i < (3 * _names.size()) + 2; ++i)
        {
            m::expr_bindings at;

            for (std::size_t k = 0; k < _names.size(); ++k)
            {
                at.at(_names[k],
                      ( (i / 3 == k)
                            ? static_cast<double>(1 - static_cast<int>(i % 3))
                            : others[k % 5] ));

                if (i == 3 * _names.size())
                {
                    at.at(_names[k], 2.0);
                }

                if (i == (3 * _names.size()) + 1)
                {
                    at.at(_names[k], (k == 0) ? -3.0 : 3.0);
                }
            }

            made.push_back(at);
        }

        return made;
    }

    // d_tests_case_places_in
    //   each of _cases with a variable that is not x and nothing declared, at
    // each of the places above: its answer by cases right there, or with no
    // value; its answer with nothing taken for granted, where there is one,
    // right where it has a value, and with one; and the first that is not to
    // _wrong. How many places there were, to _places.
    void
    d_tests_case_places_in(
        const d_tests_integrand* _cases,
        std::size_t              _count,
        std::string&             _wrong,
        std::size_t&             _places
    )
    {
        m::expr_antiderivative_options split;
        m::expr_antiderivative_options strict;

        split.generic  = m::expr_generic::cases;
        strict.generic = m::expr_generic::refused;

        for (std::size_t i = 0; ( (_wrong.empty()) && (i < _count) ); ++i)
        {
            const m::expr                  read = m::parse(_cases[i].term);
            const m::expr_declarations     none;
            const std::vector<std::string> all  =
                m::expr_variables(read.term());
            std::vector<std::string>       names;

            for (std::size_t k = 0; k < all.size(); ++k)
            {
                if (all[k] != "x")
                {
                    names.push_back(all[k]);
                }
            }

            if ( (names.empty()) || (!read.declarations().empty()) )
            {
                continue;
            }

            const m::expr by[2]    = {
                read.antiderivative("x", none, split),
                read.antiderivative("x", none, strict) };
            const m::expr slope[2] = { by[0].diff("x"), by[1].diff("x") };
            const std::vector<m::expr_bindings> places =
                d_tests_case_places(names);

            for (std::size_t p = 0; p < places.size(); ++p)
            {
                for (int k = 0; k < 2; ++k)
                {
                    const int state =
                        ( (by[k].ok())
                              ? d_tests_case_state(by[k].term(),
                                                   slope[k].term(),
                                                   read.term(), places[p])
                              : 2 );

                    ++_places;
                    _wrong += ( ( (state == 0) || ( (k == 1) &&
                                                    (state == -1) ) )
                                    ? std::string(_cases[i].term) + " " +
                                          std::to_string(p) + ": " +
                                          by[k].str() + "; "
                                    : "" );
                }
            }
        }

        return;
    }

    // d_tests_case_integrands
    //   the tables of section 24, at the numbers their parts are 0 at.
    void
    d_tests_case_integrands()
    {
        std::string wrong;
        std::size_t places = 0;

        d_tests_case_places_in(d_tests_rational_integrands,
                               sizeof(d_tests_rational_integrands) /
                                   sizeof(d_tests_rational_integrands[0]),
                               wrong, places);
        d_tests_case_places_in(d_tests_wave_integrands,
                               sizeof(d_tests_wave_integrands) /
                                   sizeof(d_tests_wave_integrands[0]),
                               wrong, places);
        d_tests_case_places_in(d_tests_root_integrands,
                               sizeof(d_tests_root_integrands) /
                                   sizeof(d_tests_root_integrands[0]),
                               wrong, places);

        D_TESTS_EXPECT( (wrong.empty()) && (places > 500u),
                        ("by cases right where a part is 0, and with nothing "
                         "taken for granted right at all " + wrong).c_str());

        return;
    }

    // d_tests_case_reports
    //   a report given anew by each call; what an antiderivative there is none
    // of leaves in it; its steps; and the entries' own.
    void
    d_tests_case_reports()
    {
        const m::expr                        read = m::parse("x ^ n");
        const m::expr_declarations           none;
        const m::expr_antiderivative_options options;
        m::expr_antiderivative_report        report;

        static_cast<void>(read.antiderivative("x", none, options, &report));

        const std::size_t steps = report.steps;
        const bool        first = ( (report.assumed.size() == 1) &&
                                    (steps > 0) );

        static_cast<void>(m::parse("x ^ 2").antiderivative("x", none, options,
                                                           &report));
        D_TESTS_EXPECT( (first)                   &&
                        (report.assumed.empty())  &&
                        (report.steps > 0),
                        "a report given anew by each call");
        static_cast<void>(m::parse("exp(-n * x ^ 2)")
                              .antiderivative("x", none, options, &report));
        D_TESTS_EXPECT( (report.assumed.empty()) &&
                        (report.steps > 0),
                        "nothing taken for an antiderivative there is not");

        const m::expr_result<m::expr_term> whole = m::expr_integral(
            read.term(), "x", m::expr_number(m::value(1)),
            m::expr_number(m::value(2)), none, options, &report);

        D_TESTS_EXPECT( (whole.is_ok())                                     &&
                        (d_tests_told(report) == "n + 1")                   &&
                        (m::expr_antiderivative(read.term(), "x", none,
                                                options, &report).is_ok())  &&
                        (d_tests_told(report) == "n + 1"),
                        "and by the entries");

        return;
    }

    // d_tests_case_piecewise
    //   a call of piecewise simplified: without a branch whose condition is
    // false, and ended by one whose condition is true; the branches of one that
    // is its last among its own; and one of no branch left as it is.
    void
    d_tests_case_piecewise()
    {
        static const d_tests_integrand cases[] = {
            { "piecewise(when(1 < 0, x), otherwise(2 + 3))", "5" },
            { "piecewise(when(1 > 0, x), otherwise(1))", "x" },
            { "piecewise(when(a > 0, x), when(false, y), otherwise(z))",
              "piecewise(when(a > 0, x), otherwise(z))" },
            { "piecewise(when(a > 0, x), when(true, y), otherwise(z))",
              "piecewise(when(a > 0, x), otherwise(y))" },
            { "piecewise(when(a = 0, x), otherwise(piecewise(when(b = 0, y), "
              "otherwise(z))))",
              "piecewise(when(a = 0, x), when(b = 0, y), otherwise(z))" },
            { "piecewise(when(a = 0, piecewise(when(b = 0, y), "
              "otherwise(z))), otherwise(x))",
              "piecewise(when(a = 0, piecewise(when(b = 0, y), "
              "otherwise(z))), otherwise(x))" },
            { "piecewise(when(a > 0, x), when(false, y))",
              "piecewise(when(a > 0, x))" },
            { "piecewise(when(false, x))", "piecewise(when(false, x))" },
            { "piecewise(when(false, frob(x)), otherwise(1))",
              "piecewise(when(false, frob(x)), otherwise(1))" } };
        std::string                    wrong;

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            const std::string found = m::parse(cases[i].term).simplify().str();

            wrong += ( (found == cases[i].want)
                           ? ""
                           : std::string(cases[i].term) + ": " + found );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a call of piecewise simplified " + wrong).c_str());

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_CASE_HPP
