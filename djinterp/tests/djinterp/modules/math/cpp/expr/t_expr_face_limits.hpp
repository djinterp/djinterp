/*******************************************************************************
* djinterp [math]                                         t_expr_face_limits.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 22: step 27 (4c), its fourth part, chunk 104. The test includes the
* parts in order, one program; each part includes the one before it.
*   The options and the knobs; limits by rules, some 150 of them, the 21 of
* Gruntz's thesis among them, each as the handle writes it, and those that
* have none or are not known; what the rules take for granted, by option and
* by declaration; limits by each method in each type, and as values, the
* numeric one's to the type's last place in pairs of doubles; its report; the
* limits simplification writes and the derivative takes; a compiled term, its
* bodies compiled at each time; a branch of piecewise not taken not computed,
* and its errors found still; finite sums and products in pairs; and a Taylor
* polynomial's coefficients as numbers.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_limits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_LIMITS_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_LIMITS_HPP 1

#include "./t_expr_face_series.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::fabs, std::isnan, std::isinf
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector


namespace
{
    //==========================================================================
    // 22. LIMITS BY RULES, AND THE BRANCH TAKEN
    //==========================================================================

    // d_tests_limits_knobs
    //   the options made by default are the knobs'; each enum's values
    // cfg_expr.h's; and what a tolerance is, given, in epsilons, or neither.
    void
    d_tests_limits_knobs()
    {
        typedef m::expr_limit_method method;

        const m::expr_limit_options  limit;
        const m::expr_taylor_options taylor;
        const long double            unit = 0.0009765625L;

        D_TESTS_EXPECT( (limit.method == method::automatic)           &&
                        (limit.side == m::expr_limit_side::both)      &&
                        (limit.precision ==
                             m::expr_working_precision::pairs)        &&
                        (limit.tolerance ==
                             D_CFG_MATH_EXPR_LIMIT_TOLERANCE)         &&
                        (limit.epsilons ==
                             D_CFG_MATH_EXPR_LIMIT_EPSILONS)          &&
                        (limit.steps == D_CFG_MATH_EXPR_LIMIT_STEPS)  &&
                        (limit.generic ==
                             (D_CFG_MATH_EXPR_LIMIT_GENERIC != 0))    &&
                        (static_cast<int>(limit.method) ==
                             D_CFG_MATH_EXPR_LIMIT)                   &&
                        (static_cast<int>(limit.precision) ==
                             D_CFG_MATH_EXPR_LIMIT_PRECISION)         &&
                        (static_cast<int>(taylor.coefficients) ==
                             D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS)     &&
                        (taylor.coefficients ==
                             m::expr_coefficients::symbolic)          &&
                        (D_CFG_MATH_EXPR_BODIES ==
                             D_CFG_MATH_EXPR_BODIES_WITH_TERM),
                        "a limit's and a Taylor polynomial's options made by "
                        "default, the knobs'");
        D_TESTS_EXPECT( (static_cast<int>(method::numeric) ==
                             D_CFG_MATH_EXPR_LIMIT_NUMERIC)        &&
                        (static_cast<int>(method::symbolic) ==
                             D_CFG_MATH_EXPR_LIMIT_SYMBOLIC)       &&
                        (static_cast<int>(m::expr_summation::pairs) ==
                             D_CFG_MATH_EXPR_SUMMATION_PAIRS)      &&
                        (static_cast<int>(
                             m::expr_coefficients::numbers) ==
                             D_CFG_MATH_EXPR_TAYLOR_NUMBERS)       &&
                        (static_cast<int>(
                             m::expr_compiling::at_first_run) ==
                             D_CFG_MATH_EXPR_BODIES_AT_FIRST_RUN)  &&
                        (static_cast<int>(
                             m::expr_compiling::at_each_run) ==
                             D_CFG_MATH_EXPR_BODIES_AT_EACH_RUN),
                        "each enum's values cfg_expr.h's");
        D_TESTS_EXPECT( (m::internal::expr_tolerance_of(0.25L, 16, unit) ==
                             0.25L)         &&
                        (m::internal::expr_tolerance_of(0.0L, 16, unit) ==
                             16.0L * unit)  &&
                        (m::internal::expr_tolerance_of(0.0L, 0, 2.0L *
                                                                 unit) ==
                             0.03125L),
                        "a tolerance: given, of epsilons, or half the digits");

        return;
    }

    // d_tests_limit_case
    //   struct: a term, with its declarations; the variable and the point it
    // nears; the side, 0 both, 1 above, 2 below; and the limit as the handle
    // writes it, "differs" where the two sides do, or "unknown".
    struct d_tests_limit_case
    {
        const char* term;
        const char* variable;
        const char* point;
        int         side;
        const char* want;
    };

    static const d_tests_limit_case d_tests_limit_cases[] =
        {
            { "sin(x)/x", "x", "0", 0, "1" },
            { "(1 - cos(x))/x^2", "x", "0", 0, "(1/2)" },
            { "(1 + a/x)^x", "x", "inf", 0, "exp(a)" },
            { "(1 + 1/x)^x", "x", "inf", 0, "e" },
            { "(x^2 - a^2)/(x - a)", "x", "a", 0, "2 * a" },
            { "1/x", "x", "0", 0, "differs" },
            { "1/x", "x", "0", 1, "inf" },
            { "1/x", "x", "0", 2, "-inf" },
            { "1/x^2", "x", "0", 0, "inf" },
            { "x*log(x)", "x", "0", 1, "0" },
            { "x*sin(1/x)", "x", "0", 0, "0" },
            { "sin(1/x)", "x", "0", 0, "unknown" },
            { "atan(x)", "x", "inf", 0, "pi / 2" },
            { "atan(x)", "x", "-inf", 0, "(-1/2) * pi" },
            { "x/abs(x)", "x", "0", 0, "differs" },
            { "abs(x)", "x", "0", 0, "0" },
            { "sqrt(x^2 + x) - x", "x", "inf", 0, "(1/2)" },
            { "x^x", "x", "0", 1, "1" },
            { "x^(1/x)", "x", "inf", 0, "1" },
            { "log(x)/x", "x", "inf", 0, "0" },
            { "exp(x)/x^100", "x", "inf", 0, "inf" },
            { "x^100/exp(x)", "x", "inf", 0, "0" },
            { "(exp(x) - 1 - x)/x^2", "x", "0", 0, "(1/2)" },
            { "tan(x)", "x", "pi/2", 0, "differs" },
            { "tan(x)", "x", "pi/2", 2, "inf" },
            { "(tan(x) - sin(x))/x^3", "x", "0", 0, "(1/2)" },
            { "sin(pi*x)/(x - 1)", "x", "1", 0, "-pi" },
            { "n!/n^n", "n", "inf", 0, "0" },
            { "(n!)^(1/n)/n", "n", "inf", 0, "1 / e" },
            { "n!/(n^n*exp(-n)*sqrt(n))", "n", "inf", 0, "sqrt(2 * pi)" },
            { "floor(x)", "x", "2", 0, "differs" },
            { "floor(x)", "x", "2", 2, "1" },
            { "floor(x)/x", "x", "inf", 0, "1" },
            { "(2^x - 1)/x", "x", "0", 0, "log(2)" },
            { "(a^x - 1)/x", "x", "0", 0, "unknown" },
            { "(cos(x))^(1/x^2)", "x", "0", 0, "exp((-1/2))" },
            { "x^2 + 3*x + 1", "x", "2", 0, "11" },
            { "piecewise(when(x < 0, -1), otherwise(1))",
              "x", "0", 2, "(-1)" },
            { "piecewise(when(x < 0, -1), otherwise(1))",
              "x", "0", 0, "differs" },
            { "exp(-1/x^2)/x^50", "x", "0", 0, "0" },
            { "asin(x)", "x", "1", 2, "pi / 2" },
            { "acos(x)/sqrt(1 - x)", "x", "1", 2, "sqrt(2)" },
            { "tanh(x)", "x", "inf", 0, "1" },
            { "sinh(x)/exp(x)", "x", "inf", 0, "(1/2)" },
            { "asinh(x) - log(x)", "x", "inf", 0, "log(2)" },
            { "acosh(x) - log(x)", "x", "inf", 0, "log(2)" },
            { "atanh(x)/x", "x", "0", 0, "1" },
            { "(sum(x^k/k!, k, 0, 5) - exp(x))/x^6", "x", "0", 0, "(-1/720)" },
            { "exp(x)*(exp(1/x - exp(-x)) - exp(1/x))",
              "x", "inf", 0, "(-1)" },
            { "exp(x)*(exp(1/x + exp(-x) + exp(-x^2)) - exp(1/x - "
              "exp(-exp(x))))",
              "x", "inf", 0, "1" },
            { "exp(exp(x - exp(-x))/(1 - 1/x)) - exp(exp(x))",
              "x", "inf", 0, "inf" },
            { "exp(exp(exp(x)/(1 - 1/x))) - exp(exp(exp(x)/(1 - 1/x - "
              "log(x)^(-log(x)))))",
              "x", "inf", 0, "-inf" },
            { "exp(exp(exp(x + exp(-x))))/exp(exp(exp(x)))",
              "x", "inf", 0, "inf" },
            { "exp(exp(exp(x)))/exp(exp(exp(x - exp(-exp(x)))))",
              "x", "inf", 0, "inf" },
            { "exp(exp(exp(x)))/exp(exp(exp(x - exp(-exp(exp(x))))))",
              "x", "inf", 0, "1" },
            { "exp(exp(x))/exp(exp(x - exp(-exp(exp(x)))))",
              "x", "inf", 0, "1" },
            { "log(x)^2*exp(sqrt(log(x))*log(log(x))^2*exp(sqrt(log(log(x)))*"
              "log(log(log(x)))^3))/sqrt(x)",
              "x", "inf", 0, "0" },
            { "(x*log(x)*log(x*exp(x) - x^2)^2)/log(log(x^2 + "
              "2*exp(exp(3*x^3*log(x)))))",
              "x", "inf", 0, "(1/3)" },
            { "(exp(x*exp(-x)/(exp(-x) + exp(-2*x^2/(x+1)))) - exp(x))/x",
              "x", "inf", 0, "-exp(2)" },
            { "(3^x + 5^x)^(1/x)", "x", "inf", 0, "5" },
            { "x/log(x^(log(x^(log(2)/log(x)))))", "x", "inf", 0, "inf" },
            { "exp(exp(2*log(x^5 + "
              "x)*log(log(x))))/exp(exp(10*log(x)*log(log(x))))",
              "x", "inf", 0, "inf" },
            { "4/9*exp(exp(5/2*x^(-5/7) + 21/8*x^(6/11) + 2*x^(-8) + "
              "54/17*x^(49/45)))^8/log(log(-log(4/3*x^(-5/14))))^(7/6)",
              "x", "inf", 0, "inf" },
            { "(exp(4*x*exp(-x)/(1/exp(x) + 1/exp(2*x^2/(x+1)))) - "
              "exp(x))/exp(x)^4",
              "x", "inf", 0, "1" },
            { "exp(x*exp(-x)/(exp(-x) + exp(-2*x^2/(x+1))))/exp(x)",
              "x", "inf", 0, "1" },
            { "log(x)*(log(log(x) + log(log(x))) - log(log(x)))/log(log(x) + "
              "log(log(log(x))))",
              "x", "inf", 0, "1" },
            { "exp(log(log(x + exp(log(x)*log(log(x)))))/log(log(log(exp(x) "
              "+ x + log(x)))))",
              "x", "inf", 0, "e" },
            { "max(x, exp(x))/log(min(exp(-x), exp(-exp(x))))",
              "x", "inf", 0, "(-1)" },
            { "sin(x)*im/x", "x", "0", 0, "im" },
            { "(exp(im*x) - 1)/x", "x", "0", 0, "im" },
            { "1/(1 + (im + x)^2)", "x", "0", 1, "unknown" },
            { "im^2*x/x", "x", "1", 0, "im ^ 2" },
            { "x*im", "x", "inf", 0, "unknown" },
            { "a*x/(a*x + x^2)", "x", "0", 0, "unknown" },
            { "(1 + im*a/x)^x", "x", "inf", 0, "exp(im * a)" },
            { "exp(im*x)/x", "x", "inf", 0, "unknown" },
            { "(x^3 - 8)/(x - 2)", "x", "2", 0, "12" },
            { "(sqrt(1 + x) - 1)/x", "x", "0", 0, "(1/2)" },
            { "(sqrt(x + h) - sqrt(x))/h; x: positive",
              "h", "0", 0, "1 / (2 * sqrt(x)); x: positive" },
            { "((x + h)^3 - x^3)/h", "h", "0", 0, "3 * x ^ 2" },
            { "(exp(x + h) - exp(x))/h", "h", "0", 0, "exp(x)" },
            { "(sin(x + h) - sin(x))/h", "h", "0", 0, "cos(x)" },
            { "(log(1 + x) - x)/x^2", "x", "0", 0, "(-1/2)" },
            { "(x - sin(x))/x^3", "x", "0", 0, "(1/6)" },
            { "x^2*(1 - cos(1/x))", "x", "inf", 0, "(1/2)" },
            { "(3*x^2 + x)/(2*x^2 - 5)", "x", "inf", 0, "(3/2)" },
            { "(2*x + 1)/(x^2 + 1)", "x", "-inf", 0, "0" },
            { "sqrt(x^2 + 1) + x", "x", "-inf", 0, "0" },
            { "sqrt(x + sqrt(x + sqrt(x))) - sqrt(x)",
              "x", "inf", 0, "(1/2)" },
            { "(1 + sin(x))^(1/x)", "x", "0", 0, "e" },
            { "(x/(x + 1))^x", "x", "inf", 0, "1 / e" },
            { "(a^x - b^x)/x; a: positive; b: positive",
              "x", "0", 0, "log(a) - log(b); a: positive; b: positive" },
            { "(x^a - 1)/a; x: positive", "a", "0", 0, "log(x); x: positive" },
            { "sin(a*x)/sin(b*x); b: positive",
              "x", "0", 0, "a / b; b: positive" },
            { "log(x)^10/x", "x", "inf", 0, "0" },
            { "x^10*exp(-x)", "x", "inf", 0, "0" },
            { "exp(1/x)", "x", "0", 1, "inf" },
            { "exp(1/x)", "x", "0", 2, "0" },
            { "1/(1 + exp(1/x))", "x", "0", 0, "differs" },
            { "1/(1 + exp(1/x))", "x", "0", 2, "1" },
            { "abs(x - 2)/(x - 2)", "x", "2", 2, "(-1)" },
            { "floor(x) + floor(-x)", "x", "3", 0, "(-1)" },
            { "x*floor(1/x)", "x", "0", 0, "1" },
            { "round(x)", "x", "5/2", 2, "2" },
            { "trunc(x)", "x", "0", 0, "0" },
            { "ceil(x)/x", "x", "inf", 0, "1" },
            { "x mod 3", "x", "3", 2, "3" },
            { "max(x, 1/x)", "x", "1", 0, "1" },
            { "min(x, 1 - x)/x", "x", "inf", 0, "(-1)" },
            { "atan2(x, -1)", "x", "0", 1, "pi" },
            { "atan2(x, -1)", "x", "0", 2, "-pi" },
            { "hypot(x, 3) - x", "x", "inf", 0, "0" },
            { "log(x)*tan(x)", "x", "0", 1, "0" },
            { "(asin(x) - x)/x^3", "x", "0", 0, "(1/6)" },
            { "(atan(x) - pi/2)*x", "x", "inf", 0, "(-1)" },
            { "acosh(x)/sqrt(x - 1)", "x", "1", 1, "sqrt(2)" },
            { "(cosh(x) - 1)/x^2", "x", "0", 0, "(1/2)" },
            { "(exp2(x) - 1)/x", "x", "0", 0, "log(2)" },
            { "log2(x)/log(x)", "x", "inf", 0, "1 / log(2)" },
            { "log10(1 + x)/x", "x", "0", 0, "1 / log(10)" },
            { "cbrt(x^3 + x^2) - x", "x", "inf", 0, "(1/3)" },
            { "expm1(x)/log1p(x)", "x", "0", 0, "1" },
            { "sin(x)^2/x", "x", "inf", 0, "0" },
            { "(x + sin(x))/x", "x", "inf", 0, "1" },
            { "cos(x)", "x", "inf", 0, "unknown" },
            { "tan(x)/x", "x", "inf", 0, "unknown" },
            { "0.1*x/x", "x", "0", 0, "(1/10)" },
            { "sin(x)", "x", "pi/6", 0, "(1/2)" },
            { "tan(x)", "x", "pi/4", 0, "1" },
            { "sin(x)/(x - pi)", "x", "pi", 0, "(-1)" },
            { "(x^2 - 2)/(x - sqrt(2))", "x", "sqrt(2)", 0, "2 * sqrt(2)" },
            { "sqrt(a) * x/x", "x", "0", 0, "sqrt(a)" },
            { "1/(a + x)", "x", "0", 0, "unknown" },
            { "1/(a + x); a: positive", "x", "0", 0, "1 / a; a: positive" },
            { "a*x", "x", "inf", 0, "unknown" },
            { "exp(x)/exp(x + a)", "x", "inf", 0, "exp(-a)" },
            { "n!/(n^n*exp(-n)*sqrt(2*pi*n))", "n", "inf", 0, "1" },
            { "(2*n)!/(n!^2*4^n)*sqrt(n)", "n", "inf", 0, "1 / sqrt(pi)" },
            { "((n + 1)!/n!)/n", "n", "inf", 0, "1" },
            { "product(1 + x*k, k, 1, 3)", "x", "0", 0, "1" },
            { "(product(1 + x*k, k, 1, 3) - 1)/x", "x", "0", 0, "6" },
            { "piecewise(when(x < 1, x), otherwise(2 - x))",
              "x", "1", 0, "1" },
            { "[x, 1]", "x", "0", 0, "unknown" },
            { "f(x)", "x", "0", 0, "unknown" },
            { "x^x^x", "x", "0", 1, "0" },
            { "x^(x^x) - x", "x", "0", 1, "0" },
            { "(x^(1/x) - 1)*x/log(x)", "x", "inf", 0, "1" },
            { "exp(-x^2)*exp(x)^100", "x", "inf", 0, "0" },
            { "log(log(x))/log(x)", "x", "inf", 0, "0" },
            { "x^(1/log(x))", "x", "0", 1, "e" },
            { "(1/x - 1/sin(x))", "x", "0", 0, "0" },
            { "(1/x^2 - 1/sin(x)^2)", "x", "0", 0, "(-1/3)" },
            { "(pi/2 - x)*tan(x)", "x", "pi/2", 0, "1" },
            { "x*(log(x + 1) - log(x))", "x", "inf", 0, "1" }
        };

    // d_tests_limit_written
    //   the limit of _case's term by rules, as the handle writes it, or
    // "differs" or "unknown" by its error's status.
    std::string
    d_tests_limit_written(
        const d_tests_limit_case& _case
    )
    {
        const m::expr_limit_side sides[3] = { m::expr_limit_side::both,
                                              m::expr_limit_side::right,
                                              m::expr_limit_side::left };
        const m::expr            found    =
            m::parse(_case.term)
                .limit(_case.variable,
                       m::parse(_case.point).term(),
                       m::expr_limit_options(sides[_case.side]));

        if (found.ok())
        {
            return found.str();
        }

        return ( (found.error().status == m::expr_status::no_convergence)
                     ? "differs"
                     : ( (found.error().status ==
                              m::expr_status::no_closed_form)
                             ? "unknown"
                             : found.error().message ) );
    }

    // d_tests_limits_ruled
    //   every case's limit as it is written there; the first that is not named
    // in the failure.
    void
    d_tests_limits_ruled()
    {
        const std::size_t count = sizeof(d_tests_limit_cases) /
                                  sizeof(d_tests_limit_cases[0]);
        std::string       wrong;

        for (std::size_t i = 0; ( (wrong.empty()) && (i < count) ); ++i)
        {
            const std::string found =
                d_tests_limit_written(d_tests_limit_cases[i]);

            wrong = ( (found == d_tests_limit_cases[i].want)
                          ? wrong
                          : std::string(d_tests_limit_cases[i].term) + ": " +
                                found );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("limits by rules " + wrong).c_str());

        return;
    }

    // d_tests_limits_granted
    //   what the rules take for granted: nothing of a variable not declared;
    // one above 0 by its declaration; any not 0 where the options say so; the
    // steps they may take; and terms and points made by default.
    void
    d_tests_limits_granted()
    {
        const m::expr         read = m::parse("x / (a * x + x ^ 2)");
        const m::expr_term    zero = m::expr_number(m::value(0));
        m::expr_limit_options generic;
        m::expr_limit_options few;

        generic.generic = true;
        few.steps       = 3;

        D_TESTS_EXPECT( (read.limit("x", zero).error().status ==
                             m::expr_status::no_closed_form)  &&
                        (read.limit("x", zero, generic).str() ==
                             "1 / a")                         &&
                        (read.limit("x", zero, m::expr_limit_options(),
                                    m::declare("a",
                                               m::expr_domain::positive))
                             .str() == "1 / a; a: positive")  &&
                        (m::parse("a * x").limit("x",
                                                 m::expr_constant("inf"),
                                                 generic)
                             .error().status ==
                             m::expr_status::no_closed_form),
                        "a variable not declared taken for nothing; declared "
                        "positive, or by option, not 0; its sign never "
                        "guessed");
        D_TESTS_EXPECT( (m::parse("sin(x) / x").limit("x", zero, few)
                             .error().status ==
                             m::expr_status::no_closed_form)   &&
                        (m::expr_limit(m::expr_term(), "x", zero)
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (m::expr_limit(zero, "x", m::expr_term())
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (m::parse("x +").limit("x", zero).error().status ==
                             m::parse("x +").error().status),
                        "the steps spent; a term or a point made by default; "
                        "an error passed on");

        return;
    }

    // d_tests_limits_deep
    //   limits of 60 functions in one another, each held twice by the
    // exponentials of the next, by the rules alone: of tanh(t) + cos(x) and
    // of sinh(t) / 4 + exp(x) / 4 at 0 the numbers t that they come to.
    void
    d_tests_limits_deep()
    {
        static const struct
        {
            const char* before;
            const char* after;
            long double limit;
        } cases[] =
            { { "(tanh(", ") + cos(x))", 1.96117975137153947e+0L },
              { "(sinh(", ") / 4 + exp(x) / 4)", 3.35442073841612823e-1L } };
        m::expr_limit_options rules;
        std::string           wrong;

        rules.method = m::expr_limit_method::symbolic;

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            const m::expr_result<double> found =
                m::parse(d_tests_nested(cases[i].before, cases[i].after, 60))
                    .limit<double>("x", 0.0, m::expr_bindings(), rules);

            wrong += ( ( (found.is_ok()) &&
                         (std::fabs(found.value() - cases[i].limit) <
                              1e-15L * cases[i].limit) )
                           ? ""
                           : cases[i].before );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("the limit of a deep term by the rules " +
                             wrong).c_str());

        return;
    }

    // d_tests_limit_number
    //   struct: a term of x, the point, the side, and its limit to 40 digits.
    struct d_tests_limit_number
    {
        const char*        term;
        long double        point;
        m::expr_limit_side side;
        long double        want;
    };

    // d_tests_limits_methods_in
    //   in Type: limits by the numeric rule alone, by the rules alone and by
    // both, each within _places epsilons of its value, of its magnitude or 1,
    // and the report's method and precision as they were asked.
    template<typename Type>
    bool
    d_tests_limits_methods_in(
        long double _places
    )
    {
        typedef m::expr_limit_side   side;
        typedef m::expr_limit_method method;

        const long double          inf     =
            std::numeric_limits<long double>::infinity();
        const d_tests_limit_number cases[] = {
            { "sin(x) / x", 0.0L, side::both, 1.0L },
            { "(1 - cos(x)) / x ^ 2", 0.0L, side::both, 0.5L },
            { "(x ^ 2 - 9) / (x - 3)", 3.0L, side::both, 6.0L },
            { "(1 + 1 / x) ^ x", inf, side::both,
              2.718281828459045235360287471352662497757L },
            { "atan(x)", -inf, side::both,
              -1.570796326794896619231321691639751442099L },
            { "(exp(x) - 1 - x) / x ^ 2", 0.0L, side::both, 0.5L },
            { "(tan(x) - sin(x)) / x ^ 3", 0.0L, side::both, 0.5L },
            { "sqrt(x ^ 2 + x) - x", inf, side::both, 0.5L },
            { "cos(x) ^ (1 / x ^ 2)", 0.0L, side::both,
              0.6065306597126334236037995349911804534419L },
            { "x * (log(x + 1) - log(x))", inf, side::both, 1.0L },
            { "1 / x - 1 / sin(x)", 0.0L, side::both, 0.0L },
            { "(x ^ 4 - 1 / 16) / (x - 1 / 2)", 0.5L, side::left, 0.5L } };
        const long double          epsilon = static_cast<long double>(
            std::numeric_limits<Type>::epsilon());
        bool                       fine    = true;

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            for (int by = 1; by <= 3; ++by)
            {
                const method               asked = static_cast<method>(by);
                m::expr_limit_report       report;
                const m::expr_result<Type> found =
                    m::parse(cases[i].term)
                        .limit<Type>("x", static_cast<Type>(cases[i].point),
                                     m::expr_bindings(),
                                     m::expr_limit_options(cases[i].side,
                                                           asked),
                                     &report);
                const long double          size  =
                    ( (std::fabs(cases[i].want) > 1.0L)
                          ? std::fabs(cases[i].want)
                          : 1.0L );

                fine = ( (fine)                                         &&
                         (found.is_ok())                                &&
                         (std::fabs(static_cast<long double>(
                                        found.value()) - cases[i].want)
                              <= _places * epsilon * size)              &&
                         (report.method == ( (asked == method::numeric)
                                                 ? method::numeric
                                                 : method::symbolic ))  &&
                         ( (asked != method::numeric) ||
                           (report.precision ==
                                m::expr_working_precision::pairs) ) );
            }
        }

        return fine;
    }

    // d_tests_limits_methods
    //   each method in each type, to its last place where pairs hold; what the
    // numeric one refuses and the rules give; each working precision; and the
    // tolerance.
    void
    d_tests_limits_methods()
    {
        typedef m::expr_limit_side        side;
        typedef m::expr_limit_method      method;
        typedef m::expr_working_precision precision;

        const m::expr_limit_options numeric(side::right, method::numeric);
        const m::expr_limit_options ruled(side::right, method::symbolic);
        m::expr_limit_options       own(side::both, method::numeric);
        m::expr_limit_options       loose(side::both, method::numeric);
        m::expr_limit_report        report;

        own.precision   = precision::own;
        loose.precision = precision::own;
        loose.epsilons  = 0;

#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( d_tests_limits_methods_in<float>(1.0L),
                        "limits in float to its last place, by each method");
        D_TESTS_EXPECT( d_tests_limits_methods_in<double>(1.0L),
                        "limits in double to its last place, by each method");
        D_TESTS_EXPECT( (std::numeric_limits<long double>::digits > 64) ||
                        (d_tests_limits_methods_in<long double>(2.0L)),
                        "limits in long double to its last place, by each "
                        "method");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (m::parse("x * log(x)")
                             .limit<double>("x", 0.0, m::expr_bindings(),
                                            numeric).is_err())      &&
                        (m::parse("x * log(x)")
                             .limit<double>("x", 0.0, m::expr_bindings(),
                                            ruled).value() == 0.0)  &&
                        (d_tests_is_error(
                             m::parse("sin(1 / x)")
                                 .limit<double>("x", 0.0,
                                                m::expr_bindings(), ruled),
                             m::expr_status::no_closed_form,
                             m::expr_no_offset,
                             "limit over x: a limit the rules do not know")),
                        "a limit the numeric rule refuses, and one the rules "
                        "do not know");
        // 0.1 rounded is not the term's 1 / 10, nor told from it
        D_TESTS_EXPECT( (m::parse("(x ^ 2 - 1 / 100) / (x - 1 / 10)")
                             .limit<double>("x", 0.1, m::expr_bindings(),
                                            ruled).is_err())           &&
                        (d_tests_near(
                             m::parse("(x ^ 2 - 1 / 100) / (x - 1 / 10)")
                                 .limit<double>("x", 0.1),
                             0.2L, 1.0e-15L))                          &&
                        (m::parse("1 / (x - 1 / 3)")
                             .limit<double>("x", 1.0 / 3.0,
                                            m::expr_bindings(),
                                            m::expr_limit_options(
                                                side::right)).value() ==
                             std::numeric_limits<double>::infinity())  &&
                        (d_tests_near(
                             m::parse("log(1 - x)")
                                 .limit<double>("x", 0.1,
                                                m::expr_bindings(), ruled),
                             -0.1053605156578263012275009808393L,
                             1.0e-15L)),
                        "a point that is no short binary fraction: numeric "
                        "where the rules cannot tell it from another");
#if D_INTERNAL_MATH_EXPR_PAIRS
        // where the term is continuous, its own value, whose terms cancel
        D_TESTS_EXPECT( (d_tests_near(
                             m::parse("limit((1 - cos(x)) / x ^ 2, x, "
                                      "1 / 10 ^ 6)").eval<double>(),
                             0.499999999999958333333333L, 2.3e-16L))  &&
                        (d_tests_near(
                             m::parse("(1 - cos(x)) / x ^ 2")
                                 .limit<double>("x", 0.000001,
                                                m::expr_bindings(), ruled,
                                                &report),
                             0.499999999999958333333333L, 2.3e-16L))  &&
                        (report.precision == precision::pairs)        &&
                        (report.method == method::symbolic)           &&
                        (d_tests_near(
                             m::parse("limit((1 - cos(x)) / x ^ 2, x, "
                                      "1 / 10 ^ 6)").eval().value(),
                             0.499999999999958333333333L, 2.3e-16L)),
                        "a limit by the rules computed in pairs of doubles, "
                        "to the type's last place");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (m::parse("(1 - cos(x)) / x ^ 2")
                             .limit<double>("x", 0.0, m::expr_bindings(), own)
                             .is_err())                       &&
                        (d_tests_near(
                             m::parse("(1 - cos(x)) / x ^ 2")
                                 .limit<double>("x", 0.0, m::expr_bindings(),
                                                loose, &report),
                             0.5L,
                             d_tests_half_digits<double>()))  &&
                        (report.precision == precision::own)  &&
                        (report.error > 0.0L),
                        "in the type's own digits, refused by 16 epsilons "
                        "and given by half its digits");

        return;
    }

    // d_tests_limit_kind
    //   whether _text's value, of _bindings, is exact and _want's.
    bool
    d_tests_limit_kind(
        const char*             _text,
        const char*             _want,
        const m::expr_bindings& _bindings = m::expr_bindings()
    )
    {
        return d_tests_call_value(_text, _want, _bindings);
    }

    // d_tests_limits_in_terms
    //   a text's own limits: as values, exact where the rules make them so, of
    // variables bound; in a complex type; simplified and differentiated, or
    // left; a limit inside a series and a series inside a limit.
    void
    d_tests_limits_in_terms()
    {
        typedef m::complex<double> number;

        m::expr_context              numeric;
        const m::expr_result<number> turned =
            m::parse("limit(sin(x) * im / x, x, 0)").eval<number>();

        numeric.limits.method = m::expr_limit_method::numeric;

        D_TESTS_EXPECT( (d_tests_limit_kind("limit(sin(x) / x, x, 0)",
                                            "1"))                     &&
                        (d_tests_limit_kind("limit((x ^ 2 - a ^ 2) / "
                                            "(x - a), x, a)", "2 / 3",
                                            m::at("a", m::value::ratio(
                                                           1, 3))))   &&
                        (d_tests_limit_kind("limit(1 / x ^ 2, x, 0) > 5",
                                            "true"))                  &&
                        (d_tests_limit_kind("limit(im * sin(b * x) / x, x, "
                                            "0)", "3 * im",
                                            m::at("b", 3)))           &&
                        (!m::parse("limit(sin(x) / x, x, 0)")
                              .eval(m::expr_bindings(), numeric).value()
                              .is_exact())                            &&
                        (d_tests_call_nowhere("limit(1 / x, x, 0)"))  &&
                        (d_tests_call_nowhere("limit(cos(x), x, inf)")),
                        "limits as values: exact by the rules, of variables "
                        "bound; a long double numerically");
        D_TESTS_EXPECT( (turned.is_ok())                            &&
                        (turned.value().real() == 0.0)              &&
                        (turned.value().imag() == 1.0)              &&
                        (d_tests_call_error("limit(a * x / x, x, 0)",
                                            m::expr_status::
                                                unbound_variable))  &&
                        (d_tests_call_error("limit(nothing(x), x, 0)",
                                            m::expr_status::
                                                unknown_name)),
                        "a limit in a complex type; an unbound variable and "
                        "an unknown name errors though the rules drop them");
        D_TESTS_EXPECT( (m::parse("limit(sin(a * x) / x, x, 0) + a")
                             .simplify().str() == "2 * a")       &&
                        (m::parse("limit(1 / x, x, 0, left)").simplify()
                             .str() == "-inf")                   &&
                        (m::parse("limit(cos(x), x, inf)").simplify()
                             .str() == "limit(cos(x), x, inf)")  &&
                        (m::parse("limit(sin(a * x) / x, x, 0) * a")
                             .diff("a").str() == "2 * a")        &&
                        (m::parse("limit(x ^ 2, x, a)").diff("a").str() ==
                             "2 * a")                            &&
                        (m::parse("limit(cos(a * x), x, inf)").diff("a")
                             .error().status ==
                             m::expr_status::not_differentiable),
                        "a limit simplified and differentiated as the term it "
                        "is, and left where it is not known");
        D_TESTS_EXPECT( (d_tests_near(
                             m::parse("series(limit(sin(x * k) / (x * k ^ 3)"
                                      ", x, 0), k, 1)").eval<double>(),
                             1.644934066848226436472415166646L,
                             1.0e-14L))                                   &&
                        (d_tests_near(
                             m::parse("limit(series(x / k ^ 2, k, 1), x, 1)")
                                 .eval<double>(),
                             1.644934066848226436472415166646L,
                             1.0e-7L)),
                        "a limit in a series, and a series in a limit");

        return;
    }

    // d_tests_limits_compiled
    //   a term of a limit, a series and a sum compiled with its bodies made at
    // each time: every run the fold's bits, a run after another among them,
    // and copies of a program; its context's method and steps heeded.
    void
    d_tests_limits_compiled()
    {
        typedef m::expr_compiling compiling;

        const m::expr   read    =
            m::parse("limit(sin(a * x) / x, x, 0) + series(a / k ^ 2, k, 1) "
                     "+ sum(a / k, k, 1, 9) + limit(x ^ x, x, 1)");
        const double    want    = read.eval<double>(m::at("a", 3)).value();
        const double    a       = 3.0;
        bool            fine    = true;
        m::expr_context context;

        for (int when = 1; when <= 3; ++when)
        {
            const m::expr_result<m::expr_program<double> > made =
                read.compile<double>(static_cast<compiling>(when));
            const m::expr_program<double>                  copy =
                made.value();

            context.limits.steps = 500000;

            fine = ( (fine)                          &&
                     (made.value().run(&a) == want)  &&
                     (made.value().run(&a) == want)  &&
                     (copy.run(&a) == want)          &&
                     (copy.run(&a, context) == want) );
        }

        const m::expr_program<double> program =
            m::parse("limit(x * log(x), x, 0, right)").compile<double>()
                .value();
        m::expr_context               numeric;

        numeric.limits.method = m::expr_limit_method::numeric;

        D_TESTS_EXPECT( (fine)                                  &&
                        (program.run(&a) == 0.0)                &&
                        (std::isnan(program.run(&a, numeric)))  &&
                        (read.compile<float>(
                             std::vector<std::string>(1, "a"),
                             compiling::at_first_run).is_ok()),
                        "a program's bodies compiled with it, at a first run "
                        "and at each, the fold's bits; the context's method");

        return;
    }

    // d_tests_branches_in
    //   in Type: piecewise's value where a branch not taken, or a condition
    // past one that is, would fail or never end; folded and compiled.
    template<typename Type>
    bool
    d_tests_branches_in()
    {
        const struct
        {
            const char* term;
            double      want;
        } cases[] = {
            { "piecewise(when(x > 0, x), otherwise(series(1, k, 0)))", 2.0 },
            { "piecewise(when(x < 0, sum(k, k, 1, 5 / 2)), when(x > 0, 7))",
              7.0 },
            { "piecewise(when(x < 0, 1), when(x > 5, 3), otherwise(x + 1))",
              3.0 },
            { "piecewise(when(x > 0, 1), when(product(k, k, 1, 10 ^ 9) > 0, "
              "2), otherwise(3))", 1.0 },
            { "2 * piecewise(when(x > 1, piecewise(when(x > 3, 1), "
              "otherwise(5))), otherwise(0)) + x", 12.0 } };
        m::expr_context context;
        bool            fine = true;

        context.failures = m::expr_failure::error;

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            const m::expr              read     = m::parse(cases[i].term);
            const m::expr_result<Type> folded   =
                read.eval<Type>(m::at("x", 2), context);
            const m::expr_result<Type> compiled =
                read.compile<Type>().value().run(m::at("x", 2), context);

            fine = ( (fine)                                   &&
                     (folded.is_ok())                         &&
                     (compiled.is_ok())                       &&
                     (folded.value() == Type(cases[i].want))  &&
                     (compiled.value() == folded.value()) );
        }

        return fine;
    }

    // d_tests_branches
    //   the branch taken alone computed, in each type and as a value; a
    // condition that is a NaN or an error; no branch; and every error a branch
    // not taken holds found still, the first in the text's order.
    void
    d_tests_branches()
    {
        typedef m::complex<double> number;

        m::expr_context              context;
        const m::expr                none = m::parse("piecewise(when(x < 0, "
                                                     "1))");
        const m::expr_result<number> real =
            m::parse("piecewise(when(x > 0, 1), otherwise(im))")
                .eval<number>(m::at("x", 2));

        context.failures = m::expr_failure::error;

        D_TESTS_EXPECT( (d_tests_branches_in<float>())        &&
                        (d_tests_branches_in<double>())       &&
                        (d_tests_branches_in<long double>())  &&
                        (d_tests_branches_in<number>())       &&
                        (m::parse("piecewise(when(x > 0, 1 / 3), "
                                  "otherwise(limit(1 / y, y, 0)))")
                             .eval(m::at("x", 2), context).value() ==
                             m::value::ratio(1, 3)),
                        "piecewise's branch taken, and no other computed");
        D_TESTS_EXPECT( (std::isnan(none.eval<double>(m::at("x", 2))
                                        .value()))                     &&
                        (std::isnan(none.compile<double>().value()
                                        .run(m::at("x", 2)).value()))  &&
                        (d_tests_call_nowhere("piecewise(when(1 > 2, 1))"))
                                                                       &&
                        (std::isnan(m::parse("piecewise(when(log(-1), 1), "
                                             "otherwise(2))")
                                        .eval<double>().value()))      &&
                        (real.value().real() == 1.0)                   &&
                        (real.value().imag() == 0.0),
                        "no branch, and a condition that is a NaN");
        D_TESTS_EXPECT( (d_tests_call_error("piecewise(when(1 < 2, 1), "
                                            "otherwise(nothing(3)))",
                                            m::expr_status::unknown_name))
                                                                    &&
                        (d_tests_call_error("piecewise(when(1 < 2, 1), "
                                            "otherwise(y))",
                                            m::expr_status::
                                                unbound_variable))  &&
                        (d_tests_call_error("piecewise(when(1 < 2, 1), "
                                            "when(z > 0, y))",
                                            m::expr_status::
                                                unbound_variable))  &&
                        (m::parse("piecewise(when(1 < 2, 1), otherwise("
                                  "[1, 2]))").eval<double>().error()
                             .status == m::expr_status::bad_shape)  &&
                        (m::parse("piecewise(when(1 < 2, 1), otherwise("
                                  "[1, 2]))").eval().value() ==
                             m::value(1)),
                        "a branch not taken: its unknown name, its unbound "
                        "variable and its matrix errors still");

        return;
    }

    // d_tests_folds_in_pairs
    //   finite sums and products in pairs of doubles: e^-20 by its terms, and
    // 1001 by a product, in each type, by the entries, in a text and as a
    // value; an exact sum exact still.
    void
    d_tests_folds_in_pairs()
    {
#if D_INTERNAL_MATH_EXPR_PAIRS
        const m::expr_sum_options pairs(m::expr_summation::pairs);
        const m::expr             terms = m::parse("(-20) ^ k / k!");
        const m::expr             ratio = m::parse("1 + 1 / k");
        const m::expr             text  =
            m::parse("sum((-20) ^ k / k!, k, 0, 120)");
        const long double         want  = 2.061153622438557827965940e-9L;
        m::expr_context           context;

        context.sums = pairs;

        D_TESTS_EXPECT( (d_tests_near(terms.sum<double>(
                                          "k", 0, 120, m::expr_bindings(),
                                          pairs), want, 1.0e-15L))  &&
                        (d_tests_near(terms.sum<float>(
                                          "k", 0, 120, m::expr_bindings(),
                                          pairs), want, 1.0e-7L))   &&
                        (d_tests_near(text.eval<double>(m::expr_bindings(),
                                                        context),
                                      want, 1.0e-15L))              &&
                        (!d_tests_near(terms.sum<double>("k", 0, 120),
                                       want, 1.0e-12L))             &&
                        (ratio.product<double>("k", 1, 1000,
                                               m::expr_bindings(), pairs)
                             .value() == 1001.0)                    &&
                        (ratio.product<float>("k", 1, 1000,
                                              m::expr_bindings(), pairs)
                             .value() == 1001.0f)                   &&
                        (m::parse("sum(1 / k, k, 1, 10)")
                             .eval(m::expr_bindings(), context).value()
                             .is_exact())                           &&
                        (d_tests_near(m::parse("sum(exp(k) - exp(k - 1), k, "
                                               "1, 30)")
                                          .eval(m::expr_bindings(), context)
                                          .value(),
                                      10686474581523.46214699L, 1.0e-17L)),
                        "finite sums and products in pairs of doubles, to the "
                        "last place where large terms cancel");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

        return;
    }

    // d_tests_taylor_near
    //   whether _found is the _count coefficients at _want, each within an
    // epsilon of it.
    template<typename Type>
    bool
    d_tests_taylor_near(
        const m::expr_result<std::vector<Type> >& _found,
        const long double*                        _want,
        std::size_t                               _count
    )
    {
        const long double epsilon = static_cast<long double>(
            std::numeric_limits<Type>::epsilon());

        if ( (_found.is_err()) || (_found.value().size() != _count) )
        {
            return false;
        }

        for (std::size_t k = 0; k < _count; ++k)
        {
            const long double x = static_cast<long double>(
                _found.value()[k]);

            if (!(std::fabs(x - _want[k]) <= epsilon * std::fabs(_want[k])))
            {
                return false;
            }
        }

        return true;
    }

    // d_tests_taylor_numbers
    //   a Taylor polynomial's coefficients as numbers: of exp about 0 and of a
    // composite about 1/2 in each type, against mpmath's; with a variable
    // bound; each error; and a polynomial with numbers for coefficients, or
    // terms where another variable is read.
    void
    d_tests_taylor_numbers()
    {
        // of tan(x) atan(x) + x^x about 1/2, to order 5
        static const long double about[6] = {
            0.9603986243938081626634427580249677991422L,
            1.256041274929361939300084340191681286948L,
            1.933223108313171821991159828270149175506L,
            0.2579871269447509413790598558058971981161L,
            1.489056649180720151541557928029914562416L,
            -0.07732626670915091459592390911753985110831L };
        static const long double powers[6] = {
            1.0L, 1.0L, 0.5L, 0.1666666666666666666666666666666667L,
            0.04166666666666666666666666666666667L,
            0.008333333333333333333333333333333333L };

        const m::expr                read = m::parse("tan(x) * atan(x) + "
                                                     "x ^ x");
        const m::expr_taylor_options numbers(m::expr_coefficients::numbers);
        const m::expr_term           zero = m::expr_number(m::value(0));
        const m::expr                poly =
            m::parse("cos(x)").taylor("x", zero, 4, m::expr_declarations(),
                                      numbers);

        const m::expr_result<std::vector<double> > bound =
            m::parse("sum(a * x ^ k, k, 0, 3)")
                .taylor_coefficients<double>("x", 0.0, 3, m::at("a", 7));

        D_TESTS_EXPECT( (d_tests_taylor_near(
                             m::parse("exp(x)").taylor_coefficients<float>(
                                 "x", 0.0f, 5), powers, 6))  &&
                        (d_tests_taylor_near(
                             m::parse("exp(x)").taylor_coefficients<double>(
                                 "x", 0.0, 5), powers, 6))   &&
                        (d_tests_taylor_near(
                             read.taylor_coefficients<float>("x", 0.5f, 5),
                             about, 6))                      &&
                        (bound.is_ok())                      &&
                        (bound.value().size() == 4)          &&
                        (bound.value()[3] == 7.0),
                        "a Taylor polynomial's coefficients as numbers");
#if D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (d_tests_taylor_near(
                             read.taylor_coefficients<double>("x", 0.5, 5),
                             about, 6))                                &&
                        ( (std::numeric_limits<long double>::digits > 64) ||
                          (d_tests_taylor_near(
                               read.taylor_coefficients<long double>(
                                   "x", 0.5L, 5), about, 6)) ),
                        "coefficients to the last place of each type, in "
                        "pairs of doubles");
#endif  // D_INTERNAL_MATH_EXPR_PAIRS
        D_TESTS_EXPECT( (m::parse("log(x)").taylor_coefficients<double>(
                             "x", 0.0, 3).error().status ==
                             m::expr_status::not_differentiable)  &&
                        (m::parse("abs(x)").taylor_coefficients<double>(
                             "x", 0.0, 3).error().status ==
                             m::expr_status::not_differentiable)  &&
                        (m::parse("a * x").taylor_coefficients<double>(
                             "x", 0.0, 3).error().status ==
                             m::expr_status::unbound_variable)    &&
                        (m::parse("nothing(x)").taylor_coefficients<double>(
                             "x", 0.0, 3).error().status ==
                             m::expr_status::unknown_name)        &&
                        (m::expr_taylor_coefficients<double>(
                             m::expr_term(), "x", 0.0, 3).is_err()),
                        "no coefficients at a pole or a corner, or of a term "
                        "with an error");
        D_TESTS_EXPECT( (poly.ok())               &&
                        (d_tests_near(poly.eval<double>(m::at("x", 2)),
                                      -0.333333333333333333333L,
                                      1.0e-15L))  &&
                        (m::parse("cos(a * x)")
                             .taylor("x", zero, 2, m::expr_declarations(),
                                     numbers).str() ==
                             m::parse("cos(a * x)").taylor("x", zero, 2)
                                 .str())          &&
                        (m::parse("1 / x").taylor("x", zero, 2,
                                                  m::expr_declarations(),
                                                  numbers)
                             .error().status ==
                             m::expr_status::not_differentiable),
                        "a polynomial with numbers for coefficients, and "
                        "with terms where another variable is read");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_LIMITS_HPP
