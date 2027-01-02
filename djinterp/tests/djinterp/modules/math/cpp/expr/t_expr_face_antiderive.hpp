/*******************************************************************************
* djinterp [math]                                     t_expr_face_antiderive.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 24: step 28 (4d), antiderivatives and integrals by them. The test
* includes the parts in order, one program; each part includes the one before
* it.
*   The options and the knobs; some 300 integrands, each antiderivative as the
* handle writes it, and its derivative's value the integrand's, below 0 and at
* complex numbers too; the integrands that have none in the language's
* functions, and what else is refused; how a logarithm is written, and what is
* taken for granted; the steps allowed, more and more of them; a term integrated
* by its parts, a literal, piecewise, a finite sum, a matrix' multiple; the
* derivatives of 500 random functions, and of every function of one number of
* every other, integrated back; some 90 integrals from one term to another, as
* terms, each its value the numeric rule's, across the jumps of an
* antiderivative too, and those that diverge or are not known; an integral as a
* value, exact where it is rational, and simplified; and the handle's members,
* and their errors passed on.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_antiderive.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_ANTIDERIVE_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_ANTIDERIVE_HPP 1

#include "./t_expr_face_integral.hpp"  // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>        // std::fabs, std::hypot, std::isfinite
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <utility>      // std::declval
// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/complex.hpp"


namespace
{
    //==========================================================================
    // 24. ANTIDERIVATIVES, AND INTEGRALS BY THEM
    //==========================================================================

    // d_tests_antiderivative_knobs
    //   the options made by default are the knobs'; the enum's values
    // cfg_expr.h's; and one of a logarithm, the rest as made by default.
    void
    d_tests_antiderivative_knobs()
    {
        const m::expr_antiderivative_options options;
        const m::expr_antiderivative_options plain(m::expr_logarithm::plain);
        const m::expr_quadrature_options     integral;

        D_TESTS_EXPECT( (static_cast<int>(options.logarithm) ==
                             D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM)      &&
                        (static_cast<int>(options.generic) ==
                             D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC)        &&
                        (options.proved ==
                             (D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED != 0))  &&
                        (options.steps ==
                             D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS)          &&
                        (plain.logarithm == m::expr_logarithm::plain)       &&
                        (plain.generic == options.generic)                  &&
                        (plain.proved == options.proved)                    &&
                        (plain.steps == options.steps),
                        "an antiderivative's options made by default, the "
                        "knobs'");
        D_TESTS_EXPECT( (static_cast<int>(m::expr_logarithm::declared) ==
                             D_CFG_MATH_EXPR_LOGARITHM_DECLARED)   &&
                        (static_cast<int>(m::expr_logarithm::plain) ==
                             D_CFG_MATH_EXPR_LOGARITHM_PLAIN)      &&
                        (static_cast<int>(m::expr_logarithm::magnitude) ==
                             D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE)  &&
                        (static_cast<int>(m::expr_generic::refused) ==
                             D_CFG_MATH_EXPR_GENERIC_REFUSED)      &&
                        (static_cast<int>(m::expr_generic::assumed) ==
                             D_CFG_MATH_EXPR_GENERIC_ASSUMED)      &&
                        (static_cast<int>(m::expr_generic::cases) ==
                             D_CFG_MATH_EXPR_GENERIC_CASES),
                        "each way to write a logarithm, and to take what may "
                        "be 0, cfg_expr.h's");
        D_TESTS_EXPECT( (integral.exact ==
                             (D_CFG_MATH_EXPR_QUADRATURE_EXACT != 0))  &&
                        (integral.exact_steps ==
                             D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS)   &&
                        (m::expr_quadrature_options(
                             m::expr_quadrature::romberg).exact ==
                             integral.exact),
                        "whether an integral is exact, and its steps, the "
                        "knobs'");

        return;
    }

    // d_tests_integrand
    //   struct: an integrand in x, with its declarations, and an
    // antiderivative of it as the language writes it.
    struct d_tests_integrand
    {
        const char* term;
        const char* want;
    };

    // d_tests_rational_integrands
    //   table: rational functions, powers and roots of x alone, and an
    // antiderivative of each as the language writes it.
    const d_tests_integrand d_tests_rational_integrands[] =
        {
            { "1", "x" },
            { "x", "x ^ 2 / 2" },
            { "x ^ 2 + 3 * x + 1", "x ^ 3 / 3 + (3/2) * x ^ 2 + x" },
            { "x ^ n", "x ^ (n + 1) / (n + 1)" },
            { "a * x ^ n", "a * x ^ (n + 1) / (n + 1)" },
            { "1 / x", "log(x)" },
            { "1 / x; x: real", "log(abs(x))" },
            { "1 / x; x: positive", "log(x)" },
            { "sqrt(x)", "(2/3) * x ^ (3/2)" },
            { "1 / sqrt(x)", "2 * sqrt(x)" },
            { "x ^ (3 / 2)", "(2/5) * x ^ (5/2)" },
            { "(sqrt(x) + 1) ^ 2 / x", "4 * sqrt(x) + x + log(x)" },
            { "sqrt(x ^ 2)", "x * sqrt(x ^ 2) / 2" },
            { "sqrt(x ^ 3)", "(2/5) * x * sqrt(x ^ 3)" },
            { "x ^ 2 * sqrt(x)", "(2/7) * x ^ (7/2)" },
            { "cbrt(x)", "(3/4) * x * cbrt(x)" },
            { "x * cbrt(x)", "(3/7) * x ^ 2 * cbrt(x)" },
            { "1 / (x + 1)", "log(x + 1)" },
            { "1 / (a * x + b)", "log(a * x + b) / a" },
            { "1 / (x ^ 2 + 1)", "atan(x)" },
            { "1 / (x ^ 2 - 1)", "log(x - 1) / 2 - log(x + 1) / 2" },
            { "1 / (x ^ 2 + a ^ 2)", "atan(x / a) / a" },
            { "1 / (x ^ 2 - a ^ 2)",
              "log(x - a) / (2 * a) - log(x + a) / (2 * a)" },
            { "1 / (a ^ 2 - x ^ 2)",
              "log(x + a) / (2 * a) - log(x - a) / (2 * a)" },
            { "1 / (a * x ^ 2 + b * x + c)",
              "2 * atan((2 * a * x + b) / sqrt(4 * a * c - b ^ 2)) / "
              "sqrt(4 * a * c - b ^ 2)" },
            { "1 / (x ^ 2 + a)", "atan(x / sqrt(a)) / sqrt(a)" },
            { "1 / (x ^ 2 - a)",
              "log(x - sqrt(a)) / (2 * sqrt(a)) - log(x + sqrt(a)) / (2 * "
              "sqrt(a))" },
            { "x / (x ^ 2 + 1)", "log(x ^ 2 + 1) / 2" },
            { "x / (x ^ 2 + 1) ^ 2", "(-1) / (2 * (x ^ 2 + 1))" },
            { "1 / (x ^ 2 + 1) ^ 2", "x / (2 * (x ^ 2 + 1)) + atan(x) / 2" },
            { "1 / (x ^ 2 + 1) ^ 3",
              "x / (4 * (x ^ 2 + 1) ^ 2) + 3 * x / (8 * (x ^ 2 + 1)) + "
              "(3/8) * atan(x)" },
            { "1 / (x ^ 3 + 1)",
              "atan((2 * x - 1) / sqrt(3)) / sqrt(3) + log(x + 1) / 3 - "
              "log(x ^ 2 - x + 1) / 6" },
            { "1 / (x ^ 3 - 1)",
              "log(x - 1) / 3 - atan((2 * x + 1) / sqrt(3)) / sqrt(3) - "
              "log(x ^ 2 + x + 1) / 6" },
            { "1 / (x ^ 4 - 1)",
              "log(x - 1) / 4 - log(x + 1) / 4 - atan(x) / 2" },
            { "1 / (x ^ 4 + x ^ 2 + 1)",
              "atan((2 * x - 1) / sqrt(3)) / (2 * sqrt(3)) + atan((2 * x + "
              "1) / sqrt(3)) / (2 * sqrt(3)) + log(x ^ 2 + x + 1) / 4 - "
              "log(x ^ 2 - x + 1) / 4" },
            { "1 / (x ^ 6 + 1)",
              "log(x ^ 2 + sqrt(3) * x + 1) / (4 * sqrt(3)) + atan(x) / 3 "
              "+ atan(2 * x + sqrt(3)) / 6 + atan(2 * x - sqrt(3)) / 6 - "
              "log(x ^ 2 - sqrt(3) * x + 1) / (4 * sqrt(3))" },
            { "x ^ 2 / (x ^ 6 + 1)", "atan(x ^ 3) / 3" },
            { "1 / (x ^ 3 - 2)",
              "log(x - 2 ^ (1/3)) / (3 * 2 ^ (2/3)) - atan((2 ^ (2/3) * x "
              "+ 1) / sqrt(3)) / (2 ^ (2/3) * sqrt(3)) - log(x ^ 2 + 2 ^ "
              "(1/3) * x + 2 ^ (2/3)) / (6 * 2 ^ (2/3))" },
            { "1 / (x ^ 4 - 2)",
              "log(x - 2 ^ (1/4)) / (4 * 2 ^ (3/4)) - atan(x / 2 ^ (1/4)) "
              "/ (2 * 2 ^ (3/4)) - log(x + 2 ^ (1/4)) / (4 * 2 ^ (3/4))" },
            { "1 / (x ^ 2 - 2)",
              "log(x - sqrt(2)) / (2 * sqrt(2)) - log(x + sqrt(2)) / (2 * "
              "sqrt(2))" },
            { "1 / (x ^ 2 + x + 1)",
              "2 * atan((2 * x + 1) / sqrt(3)) / sqrt(3)" },
            { "(x ^ 3 + 2) / (x ^ 2 - 3 * x + 2)",
              "x ^ 2 / 2 + 3 * x + 10 * log(x - 2) - 3 * log(x - 1)" },
            { "x ^ 4 / (x ^ 2 + 1)", "x ^ 3 / 3 + atan(x) - x" },
            { "1 / (x * (x + 1) ^ 2)", "1 / (x + 1) + log(x) - log(x + 1)" },
            { "1 / (x ^ 2 * (x ^ 2 + 1))", "(-1) / x - atan(x)" },
            { "1 / ((x - a) * (x - b))",
              "log(x - a) / (a - b) - log(x - b) / (a - b)" },
            { "1 / (x * (a * x + b))", "log(x) / b - log(a * x + b) / b" },
            { "x / (a * x + b) ^ 2",
              "b / (a ^ 2 * (a * x + b)) + log(a * x + b) / a ^ 2" },
            { "(x ^ 2 + 1) / (x ^ 4 + 1)",
              "atan(sqrt(2) * x + 1) / sqrt(2) + atan(sqrt(2) * x - 1) / "
              "sqrt(2)" },
            { "x ^ 3 / (x ^ 8 + 1)", "atan(x ^ 4) / 4" },
            { "1 / (x * (x ^ 5 + 1))", "log(x) - log(x ^ 5 + 1) / 5" },
            { "1 / (x ^ 2 - 2 * x + 1)", "(-1) / (x - 1)" },
            { "1 / (x ^ 2 - 2) ^ 2",
              "log(x + sqrt(2)) / (8 * sqrt(2)) - x / (4 * (x ^ 2 - 2)) - "
              "log(x - sqrt(2)) / (8 * sqrt(2))" },
            { "x / (x ^ 2 + 5 * x + 1) ^ 2",
              "(5 * x + 2) / (21 * (x ^ 2 + 5 * x + 1)) + 5 * log(2 * x + "
              "5 - sqrt(21)) / (21 * sqrt(21)) - 5 * log(2 * x + 5 + "
              "sqrt(21)) / (21 * sqrt(21))" },
            { "(2 * x + 5) / ((x ^ 2 + 5 * x + 1) ^ 2 + 1)",
              "atan(x ^ 2 + 5 * x + 1)" },
            { "(3 * x ^ 2 + 2) / ((x ^ 3 + 2 * x) ^ 2 + 1)",
              "atan(x ^ 3 + 2 * x)" },
            { "x / (x ^ 2 - a ^ 2) ^ 2", "(-1) / (2 * (x ^ 2 - a ^ 2))" },
            { "1 / (a ^ 2 - x ^ 2) ^ 2",
              "log(x + a) / (4 * a ^ 3) - x / (2 * a ^ 2 * (x ^ 2 - a ^ "
              "2)) - log(x - a) / (4 * a ^ 3)" },
            { "1 / (x ^ 2 + 2 * a * x + a ^ 2)", "(-1) / (x + a)" },
            { "1 / (x ^ 2 + 2 * a * x + b)",
              "atan((x + a) / sqrt(b - a ^ 2)) / sqrt(b - a ^ 2)" },
            { "1 / (x ^ 2 + (a + b) * x + a * b)",
              "log(x + b) / (a - b) - log(x + a) / (a - b)" },
            { "1 / (x ^ 3 + 3 * a * x ^ 2 + 3 * a ^ 2 * x + a ^ 3)",
              "(-1) / (2 * (x + a) ^ 2)" },
            { "1 / (x ^ 3 + a ^ 3)",
              "atan((2 * x - a) / (a * sqrt(3))) / (a ^ 2 * sqrt(3)) + "
              "log(x + a) / (3 * a ^ 2) - log(x ^ 2 - a * x + a ^ 2) / (6 "
              "* a ^ 2)" },
            { "1 / (x ^ 4 - a ^ 4)",
              "log(x - a) / (4 * a ^ 3) - log(x + a) / (4 * a ^ 3) - "
              "atan(x / a) / (2 * a ^ 3)" },
            { "x / (x ^ 4 + a ^ 4)", "atan(x ^ 2 / a ^ 2) / (2 * a ^ 2)" },
            { "1 / ((x + a) * (x + b) * (x + c))",
              "log(x + a) / ((a - b) * (a - c)) + log(x + c) / ((a - c) * "
              "(b - c)) - log(x + b) / ((a - b) * (b - c))" },
            { "x ^ 2 / ((x + a) ^ 2 * (x + b) ^ 2)",
              "2 * a * b * log(x + a) / (a - b) ^ 3 - 2 * a * b * log(x + "
              "b) / (a - b) ^ 3 - a ^ 2 / ((a - b) ^ 2 * (x + a)) - b ^ 2 "
              "/ ((a - b) ^ 2 * (x + b))" },
            { "1 / ((x ^ 2 + a ^ 2) * (x ^ 2 + b ^ 2))",
              "atan(x / b) / (b * (a ^ 2 - b ^ 2)) - atan(x / a) / (a * (a "
              "^ 2 - b ^ 2))" },
            { "x ^ 2 / ((x + b) ^ 2 * (x ^ 2 - b ^ 2))",
              "log(x - b) / (8 * b) + b / (4 * (x + b) ^ 2) - log(x + b) / "
              "(8 * b) - 3 / (4 * (x + b))" },
            { "x / ((a * x + b) * (c * x + n))",
              "n * log(c * x + n) / (c * (a * n - b * c)) - b * log(a * x "
              "+ b) / (a * (a * n - b * c))" },
            { "(a - 2 * x ^ 3 - a * x ^ 2) / ((x ^ 2 + 1) * (x + a)) ^ 2",
              "(a * x + 1) / ((a ^ 2 + 1) * (x ^ 2 + 1)) - a / ((a ^ 2 + "
              "1) * (x + a))" },
            { "(2 * a * x + b) / ((a * x ^ 2 + b * x + c) ^ 2 + 1)",
              "atan(a * x ^ 2 + b * x + c)" },
            { "2 * x * (sqrt(2) - a) / (x ^ 2 + sqrt(2)) ^ 2",
              "-(sqrt(2) - a) / (x ^ 2 + sqrt(2))" },
            { "x * sqrt(a) * sqrt(b)", "sqrt(a) * sqrt(b) * x ^ 2 / 2" } };

    // d_tests_wave_integrands
    //   table: exponentials, waves, logarithms, inverse functions, and those of
    // the reals.
    const d_tests_integrand d_tests_wave_integrands[] =
        {
            { "exp(x)", "exp(x)" },
            { "exp(a * x + b)", "exp(a * x + b) / a" },
            { "2 ^ x", "2 ^ x / log(2)" },
            { "a ^ x", "a ^ x / log(a)" },
            { "x * exp(x)", "(x - 1) * exp(x)" },
            { "x ^ 2 * exp(-x)", "-(x ^ 2 + 2 * x + 2) * exp(-x)" },
            { "x ^ 3 * exp(2 * x)",
              "(4 * x ^ 3 - 6 * x ^ 2 + 6 * x - 3) * exp(2 * x) / 8" },
            { "x * exp(x ^ 2)", "exp(x ^ 2) / 2" },
            { "x ^ 3 * exp(-x ^ 2)", "(-1/2) * (x ^ 2 + 1) * exp(-x ^ 2)" },
            { "(1 + 2 * x ^ 2) * exp(x ^ 2)", "x * exp(x ^ 2)" },
            { "x * 2 ^ x", "2 ^ x * (log(2) * x - 1) / log(2) ^ 2" },
            { "exp(x) * (1 / x - 1 / x ^ 2)", "exp(x) / x" },
            { "x * exp(x) / (x + 1) ^ 2", "exp(x) / (x + 1)" },
            { "exp(x) * sin(x)", "exp(x) * sin(x) / 2 - exp(x) * cos(x) / 2" },
            { "exp(a * x) * sin(b * x)",
              "a * exp(a * x) * sin(b * x) / (a ^ 2 + b ^ 2) - b * exp(a * "
              "x) * cos(b * x) / (a ^ 2 + b ^ 2)" },
            { "exp(-x) * cos(3 * x)",
              "(3/10) * exp(-x) * sin(3 * x) - exp(-x) * cos(3 * x) / 10" },
            { "x * exp(x) * sin(x)",
              "x * exp(x) * sin(x) / 2 - (x - 1) * exp(x) * cos(x) / 2" },
            { "1 / (1 + exp(x))", "x - log(exp(x) + 1)" },
            { "exp(x) / (1 + exp(x))", "log(exp(x) + 1)" },
            { "exp(2 * x) / (1 + exp(x))", "exp(x) - log(exp(x) + 1)" },
            { "1 / (exp(x) + exp(-x))", "atan(exp(x))" },
            { "sqrt(1 + exp(x))",
              "2 * sqrt(exp(x) + 1) + log(sqrt(exp(x) + 1) - 1) - "
              "log(sqrt(exp(x) + 1) + 1)" },
            { "exp(x) * cos(exp(x))", "sin(exp(x))" },
            { "exp(x) * sqrt(1 + exp(x))", "(2/3) * (exp(x) + 1) ^ (3/2)" },
            { "sqrt(exp(x))", "2 * sqrt(exp(x))" },
            { "exp(im * x)", "-im * exp(im * x)" },
            { "sin(x)", "-cos(x)" },
            { "cos(a * x + b)", "sin(a * x + b) / a" },
            { "tan(x)", "-log(cos(x))" },
            { "1 / tan(x)", "log(sin(x))" },
            { "1 / cos(x)", "log(sin(x) + 1) / 2 - log(1 - sin(x)) / 2" },
            { "1 / sin(x)", "log(1 - cos(x)) / 2 - log(cos(x) + 1) / 2" },
            { "sin(x) ^ 2", "x / 2 - sin(2 * x) / 4" },
            { "cos(x) ^ 2", "x / 2 + sin(2 * x) / 4" },
            { "sin(x) ^ 3", "cos(x) ^ 3 / 3 - cos(x)" },
            { "cos(x) ^ 4", "(3/8) * x + sin(4 * x) / 32 + sin(2 * x) / 4" },
            { "sin(x) ^ 2 * cos(x)", "sin(x) ^ 3 / 3" },
            { "sin(x) ^ 2 * cos(x) ^ 2", "x / 8 - sin(4 * x) / 32" },
            { "sin(x) ^ 3 * cos(x) ^ 2", "cos(x) ^ 5 / 5 - cos(x) ^ 3 / 3" },
            { "sin(a * x) * cos(b * x)",
              "-cos((a + b) * x) / (2 * (a + b)) - cos((a - b) * x) / (2 * "
              "(a - b))" },
            { "sin(3 * x) * cos(2 * x)", "(-1/10) * cos(5 * x) - cos(x) / 2" },
            { "1 / cos(x) ^ 2", "tan(x)" },
            { "tan(x) ^ 2", "tan(x) - x" },
            { "tan(x) ^ 3", "1 / (2 * cos(x) ^ 2) + log(cos(x))" },
            { "1 / cos(x) ^ 3",
              "1 / (4 * (1 - sin(x))) + log(sin(x) + 1) / 4 - 1 / (4 * "
              "(sin(x) + 1)) - log(1 - sin(x)) / 4" },
            { "1 / cos(x) ^ 4", "tan(x) ^ 3 / 3 + tan(x)" },
            { "1 / (1 + sin(x))", "tan(x) - 1 / cos(x)" },
            { "1 / (1 + cos(x))", "tan(x / 2)" },
            { "1 / (2 + cos(x))", "2 * atan(tan(x / 2) / sqrt(3)) / sqrt(3)" },
            { "1 / (3 + 5 * sin(x))",
              "log(3 * sin(x / 2) + cos(x / 2)) / 4 - log(sin(x / 2) + 3 * "
              "cos(x / 2)) / 4" },
            { "1 / (a + b * cos(x))",
              "2 * atan((a - b) * tan(x / 2) / sqrt(a ^ 2 - b ^ 2)) / "
              "sqrt(a ^ 2 - b ^ 2)" },
            { "sin(x) / (1 + cos(x))", "-log(cos(x) + 1)" },
            { "cos(x) / (1 + sin(x) ^ 2)", "atan(sin(x))" },
            { "1 / (1 + sin(x) ^ 2)", "atan(sqrt(2) * tan(x)) / sqrt(2)" },
            { "sin(x) / (sin(x) + cos(x))",
              "x / 2 - log(sin(x) + cos(x)) / 2" },
            { "x * sin(x)", "sin(x) - x * cos(x)" },
            { "x ^ 2 * cos(x)", "2 * x * cos(x) + (x ^ 2 - 2) * sin(x)" },
            { "x / cos(x) ^ 2", "x * tan(x) + log(cos(x))" },
            { "x * tan(x) ^ 2", "x * tan(x) + log(cos(x)) - x ^ 2 / 2" },
            { "x * cos(x ^ 2)", "sin(x ^ 2) / 2" },
            { "x ^ 3 * sin(x ^ 2)",
              "sin(x ^ 2) / 2 - x ^ 2 * cos(x ^ 2) / 2" },
            { "(x * cos(x) - sin(x)) / x ^ 2", "sin(x) / x" },
            { "exp(sin(x)) * cos(x)", "exp(sin(x))" },
            { "sin(x) * cos(cos(x))", "-sin(cos(x))" },
            { "cos(x) * sqrt(1 + sin(x))", "(2/3) * (sin(x) + 1) ^ (3/2)" },
            { "cos(x) / sqrt(1 + sin(x))", "2 * sqrt(sin(x) + 1)" },
            { "sin(sqrt(x))",
              "2 * sin(sqrt(x)) - 2 * sqrt(x) * cos(sqrt(x))" },
            { "sin(log(x)) / x", "-cos(log(x))" },
            { "sin(2 * x) / sin(x)", "2 * sin(x)" },
            { "1 / (sin(x) * cos(x))", "log(sin(x)) - log(cos(x))" },
            { "sinh(x)", "cosh(x)" },
            { "cosh(a * x)", "sinh(a * x) / a" },
            { "tanh(x)", "log(cosh(x))" },
            { "tanh(x) ^ 2", "x - tanh(x)" },
            { "1 / cosh(x)", "atan(sinh(x))" },
            { "1 / cosh(x) ^ 2", "tanh(x)" },
            { "1 / sinh(x)", "log(cosh(x) - 1) / 2 - log(cosh(x) + 1) / 2" },
            { "x * sinh(x)", "x * cosh(x) - sinh(x)" },
            { "sinh(x) ^ 2", "sinh(2 * x) / 4 - x / 2" },
            { "sinh(x) ^ 3", "cosh(x) ^ 3 / 3 - cosh(x)" },
            { "exp(x) * sinh(x)", "exp(2 * x) / 4 - x / 2" },
            { "1 / (2 + cosh(x))",
              "log(sinh(x / 2) + sqrt(3) * cosh(x / 2)) / sqrt(3) - "
              "log(sinh(x / 2) - sqrt(3) * cosh(x / 2)) / sqrt(3)" },
            { "sinh(x) * sin(x)",
              "sin(x) * cosh(x) / 2 - sinh(x) * cos(x) / 2" },
            { "log(x)", "x * log(x) - x" },
            { "log(2 * x)", "x * log(2 * x) - x" },
            { "log(x) ^ 2", "2 * x + x * log(x) ^ 2 - 2 * x * log(x)" },
            { "x * log(x)", "x ^ 2 * log(x) / 2 - x ^ 2 / 4" },
            { "x ^ n * log(x)",
              "x ^ (n + 1) * log(x) / (n + 1) - x ^ (n + 1) / (n + 1) ^ 2" },
            { "log(x) / x", "log(x) ^ 2 / 2" },
            { "log(x) / x ^ 2", "(-1) / x - log(x) / x" },
            { "log(x) / sqrt(x)", "2 * sqrt(x) * log(x) - 4 * sqrt(x)" },
            { "1 / (x * log(x))", "log(log(x))" },
            { "1 / (x * log(x) ^ 2)", "(-1) / log(x)" },
            { "log(log(x)) / x", "log(x) * log(log(x)) - log(x)" },
            { "log(x ^ 2 + 1)", "x * log(x ^ 2 + 1) + 2 * atan(x) - 2 * x" },
            { "log(x + 1)", "(x + 1) * log(x + 1) - x" },
            { "x * log(x + 1)",
              "x / 2 + (x ^ 2 - 1) * log(x + 1) / 2 - x ^ 2 / 4" },
            { "log(x) / (x + 1) ^ 2",
              "log(x) - log(x) / (x + 1) - log(x + 1)" },
            { "log(1 + sqrt(x))",
              "sqrt(x) + (x - 1) * log(sqrt(x) + 1) - x / 2" },
            { "atan(x)", "x * atan(x) - log(x ^ 2 + 1) / 2" },
            { "x * atan(x)", "(x ^ 2 + 1) * atan(x) / 2 - x / 2" },
            { "x ^ 2 * atan(x)",
              "x ^ 3 * atan(x) / 3 + log(x ^ 2 + 1) / 6 - x ^ 2 / 6" },
            { "atan(x) / (1 + x ^ 2)", "atan(x) ^ 2 / 2" },
            { "atan(sqrt(x))", "(x + 1) * atan(sqrt(x)) - sqrt(x)" },
            { "asin(x)", "x * asin(x) + sqrt(1 - x ^ 2)" },
            { "asin(x) ^ 2",
              "x * asin(x) ^ 2 + 2 * asin(x) * sqrt(1 - x ^ 2) - 2 * x" },
            { "x * asin(x)",
              "x * sqrt(1 - x ^ 2) / 4 + (2 * x ^ 2 - 1) * asin(x) / 4" },
            { "acos(x)", "x * acos(x) - sqrt(1 - x ^ 2)" },
            { "asinh(x)", "x * asinh(x) - sqrt(x ^ 2 + 1)" },
            { "acosh(x)", "x * acosh(x) - sqrt(x - 1) * sqrt(x + 1)" },
            { "atanh(x)", "x * atanh(x) + log(x ^ 2 - 1) / 2" },
            { "asin(x) / sqrt(1 - x ^ 2)", "asin(x) ^ 2 / 2" },
            { "log10(x)", "x * log(x) / log(10) - x / log(10)" },
            { "exp(x) * log(x) + exp(x) / x", "exp(x) * log(x)" },
            { "(log(x) + 1) * x ^ x", "x ^ x" },
            { "exp(atan(x)) / (1 + x ^ 2)", "exp(atan(x))" },
            { "log(x) ^ 3 * x ^ 2",
              "(2/9) * x ^ 3 * log(x) + x ^ 3 * log(x) ^ 3 / 3 - (2/27) * "
              "x ^ 3 - x ^ 3 * log(x) ^ 2 / 3" },
            { "(x ^ 2 + 1) ^ (3 / 2)",
              "x * (2 * x ^ 2 + 5) * sqrt(x ^ 2 + 1) / 8 + (3/8) * asinh(x)" },
            { "1 / (x ^ 2 + 1) ^ (3 / 2)", "x / sqrt(x ^ 2 + 1)" },
            { "1 / (x ^ 2 + 1) ^ (5 / 2)",
              "x / (3 * (x ^ 2 + 1) ^ (3/2)) + 2 * x / (3 * sqrt(x ^ 2 + "
              "1))" },
            { "exp(sqrt(x))",
              "2 * sqrt(x) * exp(sqrt(x)) - 2 * exp(sqrt(x))" },
            { "(x + 1) ^ 100", "(x + 1) ^ 101 / 101" },
            { "x * (x + 1) ^ 50", "(x + 1) ^ 51 * (51 * x - 1) / 2652" },
            { "x * (x + 1) ^ n",
              "(x + 1) ^ (n + 1) * ((n + 1) * x - 1) / ((n + 2) * (n + 1))" },
            { "x * (x ^ 2 + 1) ^ n", "(x ^ 2 + 1) ^ (n + 1) / (2 * (n + 1))" },
            { "abs(x); x: real", "x * abs(x) / 2" },
            { "x * abs(x); x: real", "x ^ 2 * abs(x) / 3" },
            { "abs(x - 1); x: real", "(x - 1) * abs(x - 1) / 2" },
            { "sign(x - 2) * x; x: real", "x ^ 2 * sign(x - 2) / 2" },
            { "max(x, 1); x: real",
              "x ^ 2 / 4 + x / 2 + (x - 1) * abs(x - 1) / 4" },
            { "exp(-abs(x)); x: real", "sign(x) - exp(-abs(x)) * sign(x)" },
            { "1 / x + 1 / (x - 1); x: real",
              "log(abs(x)) + log(abs(x - 1))" },
            { "tan(x); x: real", "-log(abs(cos(x)))" },
            { "log(abs(x)); x: real", "x * log(abs(x)) - x" },
            { "cbrt(-x)", "(-3/4) * x * cbrt(x)" },
            { "cbrt(1 - x)", "(-3/4) * (x - 1) * cbrt(x - 1)" },
            { "cbrt(x) + x ^ (1/3); x: positive", "(3/2) * x * cbrt(x)" },
            { "cos(sign(x)); x: real", "x * cos(sign(x))" },
            { "x * cos(sign(x - 1)); x: real",
              "x ^ 2 * cos(sign(x - 1)) / 2" },
            { "cos(abs(x)); x: real", "sign(x) * sin(abs(x))" },
            { "cbrt(a) * x", "cbrt(a) * x ^ 2 / 2" },
            { "cbrt(x) * x ^ n", "3 * x * cbrt(x) * x ^ n / (3 * n + 4)" },
            { "cbrt(x) + (x - 1) ^ (1/3); x: positive",
              "(3/4) * (x - 1) ^ (4/3) + (3/4) * x * cbrt(x)" },
            { "cbrt(x) / (x + 1)",
              "3 * cbrt(x) + log(cbrt(x) ^ 2 + 1 - cbrt(x)) / 2 - sqrt(3) "
              "* atan((2 * cbrt(x) - 1) / sqrt(3)) - log(cbrt(x) + 1)" },
            { "cbrt(sign(x)); x: real", "abs(x)" },
            { "abs(log(x ^ 2 + 1)) ^ 2 * x; x: real",
              "x ^ 2 + (x ^ 2 + 1) * log(x ^ 2 + 1) ^ 2 / 2 - (x ^ 2 + 1) "
              "* log(x ^ 2 + 1)" },
            { "x / ((x ^ 2 + 1) * log(x ^ 2 + 1)); x: real",
              "log(abs(log(x ^ 2 + 1))) / 2" },
            { "sign(x ^ 2 + 1) * x; x: real", "x ^ 2 / 2" },
            { "exp(x) * exp2(exp(x))", "2 ^ exp(x) / log(2)" },
            { "exp(x) * 2 ^ exp(x) * 3 ^ (2 ^ exp(x))",
              "3 ^ 2 ^ exp(x) / (log(2) * log(3))" },
            { "(x + 1) / (x ^ 2 + x + 1); x: real",
              "atan((2 * x + 1) / sqrt(3)) / sqrt(3) + log(x ^ 2 + x + 1) "
              "/ 2" },
            { "tan(tan(x)) ^ 2 * (1 + tan(x) ^ 2)", "tan(tan(x)) - tan(x)" },
            { "(1 + tan(x) ^ 2) / (1 + tan(x))",
              "log(sin(x) + cos(x)) - log(cos(x))" },
            { "(1 + tan(x) ^ 2) / sqrt(tan(x)) / (1 + tan(x))",
              "2 * atan(sqrt(tan(x)))" },
            { "1 / (cos(x) * (sin(x) + 2 * cos(x)))",
              "log(2 * cos(x) + sin(x)) - log(cos(x))" },
            { "exp(tan(x)) / cos(x) ^ 4",
              "3 * exp(tan(x)) + exp(tan(x)) * tan(x) ^ 2 - 2 * "
              "exp(tan(x)) * tan(x)" },
            { "exp(x) * cosh(exp(x)) * exp(sinh(exp(x)))",
              "exp(sinh(exp(x)))" },
            { "sin(log(x))", "x * sin(log(x)) / 2 - x * cos(log(x)) / 2" },
            { "x ^ n * cos(log(x))",
              "x ^ (n + 1) * (n + 1) * cos(log(x)) / (2 * n + n ^ 2 + 2) + "
              "x ^ (n + 1) * sin(log(x)) / (2 * n + n ^ 2 + 2)" },
            { "exp(asin(x))",
              "x * exp(asin(x)) / 2 + exp(asin(x)) * sqrt(1 - x ^ 2) / 2" },
            { "exp(atan(x)) / (1 + x ^ 2) ^ (3/2)",
              "(x + 1) * exp(atan(x)) / (2 * sqrt(x ^ 2 + 1))" },
            { "cos(asin(x))", "x * sqrt(1 - x ^ 2) / 2 + asin(x) / 2" },
            { "sin(2 * asinh(x))",
              "x * sin(2 * asinh(x)) / 5 - (2/5) * sqrt(x ^ 2 + 1) * cos(2 "
              "* asinh(x))" },
            { "sinh(acosh(x)) * x",
              "(x ^ 2 - 1) * sqrt(x - 1) * sqrt(x + 1) / 3" },
            { "sqrt(1 + cos(x))", "2 * tan(x / 2) * sqrt(cos(x) + 1)" },
            { "sqrt(1 - sin(x))",
              "(-2) * sqrt(1 - sin(x)) * cos(x / 2 - pi / 4) / sin(x / 2 - "
              "pi / 4)" },
            { "1 / sqrt(1 + cosh(x))",
              "sqrt(cosh(x) + 1) * atan(sinh(x / 2)) / cosh(x / 2)" },
            { "x * sqrt(1 - cos(x))",
              "4 * sqrt(1 - cos(x)) - 2 * x * sqrt(1 - cos(x)) * cos(x / "
              "2) / sin(x / 2)" },
            { "1 / (a * sin(x) + b * cos(x))",
              "log((a - sqrt(a ^ 2 + b ^ 2)) * cos(x / 2) - b * sin(x / "
              "2)) / sqrt(a ^ 2 + b ^ 2) - log((a + sqrt(a ^ 2 + b ^ 2)) * "
              "cos(x / 2) - b * sin(x / 2)) / sqrt(a ^ 2 + b ^ 2)" },
            { "cos(x) ^ 2 / sqrt(1 + sin(x))",
              "(4/3) * tan(x / 2 - pi / 4) * sqrt(sin(x) + 1) * sin(x / 2 "
              "- pi / 4) ^ 2" },
            { "sin(x) * sqrt(1 + sin(x))",
              "2 * tan(x / 2 - pi / 4) * sqrt(sin(x) + 1) - (4/3) * tan(x "
              "/ 2 - pi / 4) * sqrt(sin(x) + 1) * sin(x / 2 - pi / 4) ^ 2" },
            { "sinh(x) * cosh(x) * sqrt(1 + cosh(x))",
              "(2/15) * sqrt(cosh(x) + 1) + (2/5) * sinh(x) ^ 2 * "
              "sqrt(cosh(x) + 1) + (2/15) * cosh(x) * sqrt(cosh(x) + 1)" },
            { "atanh(x) + (x + 3) / (1 - x ^ 2)",
              "x * atanh(x) + (3/2) * log(x + 1) - (3/2) * log(x - 1)" },
            { "1 / ((4 * x - 1) ^ 2 * (x + 1)) - 8 * log(x + 1) / (4 * x - "
              "1) ^ 3",
              "log(x + 1) / (4 * x - 1) ^ 2" },
            { "x * atan(a * x + b)",
              "(a ^ 2 * x ^ 2 + 1 - b ^ 2) * atan(a * x + b) / (2 * a ^ 2) "
              "+ b * log(a ^ 2 * x ^ 2 + 2 * a * b * x + 1 + b ^ 2) / (2 * "
              "a ^ 2) - x / (2 * a)" },
            { "x * log(a * x + b)",
              "b * x / (2 * a) + (a ^ 2 * x ^ 2 - b ^ 2) * log(a * x + b) "
              "/ (2 * a ^ 2) - x ^ 2 / 4" },
            { "1 / (a ^ 2 * sin(x) ^ 2 + b ^ 2 * cos(x) ^ 2)",
              "atan(a * tan(x) / b) / (a * b)" } };

    // d_tests_root_integrands
    //   table: roots of lines and of quadratics, and great powers.
    const d_tests_integrand d_tests_root_integrands[] =
        {
            { "sqrt(x + 1)", "(2/3) * (x + 1) ^ (3/2)" },
            { "x * sqrt(x + 1)", "(2/15) * (3 * x - 2) * (x + 1) ^ (3/2)" },
            { "x / sqrt(x + 1)", "(2/3) * (x - 2) * sqrt(x + 1)" },
            { "sqrt(a * x + b)", "2 * (a * x + b) ^ (3/2) / (3 * a)" },
            { "sqrt(1 - x ^ 2)", "x * sqrt(1 - x ^ 2) / 2 + asin(x) / 2" },
            { "1 / sqrt(1 - x ^ 2)", "asin(x)" },
            { "sqrt(x ^ 2 + 1)", "x * sqrt(x ^ 2 + 1) / 2 + asinh(x) / 2" },
            { "1 / sqrt(x ^ 2 + 1)", "asinh(x)" },
            { "sqrt(x ^ 2 - 1)",
              "x * sqrt(x ^ 2 - 1) / 2 - log(x + sqrt(x ^ 2 - 1)) / 2" },
            { "1 / sqrt(x ^ 2 - 1)", "log(x + sqrt(x ^ 2 - 1))" },
            { "1 / sqrt(x ^ 2 - 1); x: real", "log(x + sqrt(x ^ 2 - 1))" },
            { "sqrt(a ^ 2 - x ^ 2)",
              "x * sqrt(a ^ 2 - x ^ 2) / 2 + a ^ 2 * atan(x / sqrt(a ^ 2 - "
              "x ^ 2)) / 2" },
            { "sqrt(a ^ 2 - x ^ 2); a: positive",
              "x * sqrt(a ^ 2 - x ^ 2) / 2 + a ^ 2 * asin(x / a) / 2" },
            { "1 / sqrt(x ^ 2 + a ^ 2)", "log(x + sqrt(x ^ 2 + a ^ 2))" },
            { "1 / sqrt(x ^ 2 + a ^ 2); a: positive", "asinh(x / a)" },
            { "1 / sqrt(a * x ^ 2 + b * x + c)",
              "log(2 * a * x + 2 * sqrt(a) * sqrt(a * x ^ 2 + b * x + c) + "
              "b) / sqrt(a)" },
            { "x * sqrt(1 + x ^ 2)", "(x ^ 2 + 1) ^ (3/2) / 3" },
            { "x ^ 2 * sqrt(1 + x ^ 2)",
              "x * (2 * x ^ 2 + 1) * sqrt(x ^ 2 + 1) / 8 - asinh(x) / 8" },
            { "x ^ 3 * sqrt(1 + x ^ 2)",
              "(3 * x ^ 2 - 2) * (x ^ 2 + 1) ^ (3/2) / 15" },
            { "x ^ 2 / sqrt(1 - x ^ 2)",
              "asin(x) / 2 - x * sqrt(1 - x ^ 2) / 2" },
            { "1 / (x * sqrt(x ^ 2 - 1))", "atan(sqrt(x ^ 2 - 1))" },
            { "1 / (x * sqrt(x ^ 2 + 1))",
              "log(x) - log(sqrt(x ^ 2 + 1) + 1)" },
            { "1 / (x ^ 2 * sqrt(x ^ 2 + 1))", "-sqrt(x ^ 2 + 1) / x" },
            { "1 / ((x - 1) * sqrt(x ^ 2 + 1))",
              "log(x - 1) / sqrt(2) - log(x + sqrt(2) * sqrt(x ^ 2 + 1) + "
              "1) / sqrt(2)" },
            { "1 / ((x + 1) * sqrt(1 - x ^ 2))",
              "-sqrt(1 - x ^ 2) / (x + 1)" },
            { "1 / ((x ^ 2 + 1) * sqrt(x ^ 2 + 2))",
              "atan(x / sqrt(x ^ 2 + 2))" },
            { "x / ((x ^ 2 + 1) * sqrt(x ^ 2 + 2))",
              "log(sqrt(x ^ 2 + 2) - 1) / 2 - log(sqrt(x ^ 2 + 2) + 1) / 2" },
            { "sqrt(x) / (1 + x)", "2 * sqrt(x) - 2 * atan(sqrt(x))" },
            { "1 / (1 + sqrt(x))", "2 * sqrt(x) - 2 * log(sqrt(x) + 1)" },
            { "1 / (x * sqrt(x + 1))",
              "log(sqrt(x + 1) - 1) - log(sqrt(x + 1) + 1)" },
            { "sqrt((x - 1) / (x + 1))",
              "log(sqrt((x - 1) / (x + 1)) - 1) - 1 / (sqrt((x - 1) / (x + "
              "1)) + 1) - 1 / (sqrt((x - 1) / (x + 1)) - 1) - log(sqrt((x "
              "- 1) / (x + 1)) + 1)" },
            { "sqrt(x + sqrt(x))",
              "(8 * x - 3) * sqrt(sqrt(x) + x) / 12 + sqrt(x) * "
              "sqrt(sqrt(x) + x) / 6 + log(2 * sqrt(x) + 2 * sqrt(sqrt(x) "
              "+ x) + 1) / 8" },
            { "x / sqrt(1 - x ^ 4)", "asin(x ^ 2) / 2" },
            { "x ^ 5 * sqrt(1 + x ^ 3)",
              "(2/45) * (3 * x ^ 3 - 2) * (x ^ 3 + 1) ^ (3/2)" },
            { "1 / (sqrt(x - 1) * sqrt(x + 1))",
              "2 * asinh(sqrt(x - 1) / sqrt(2))" },
            { "sqrt(2 * x - x ^ 2)",
              "(x - 1) * sqrt(2 * x - x ^ 2) / 2 + asin(x - 1) / 2" },
            { "sqrt(x ^ 2 + 2 * x + 5)",
              "(x + 1) * sqrt(x ^ 2 + 2 * x + 5) / 2 + 2 * asinh((x + 1) / "
              "2)" },
            { "sqrt(x ^ 2); x: real", "x * abs(x) / 2" },
            { "1 / (sqrt(x) + cbrt(x)); x: positive",
              "6 * x ^ (1/6) + 2 * sqrt(x) - 3 * cbrt(x) - 6 * log(x ^ "
              "(1/6) + 1)" },
            { "cbrt(x) * sqrt(x)", "(6/11) * x ^ (3/2) * cbrt(x)" },
            { "cbrt(sqrt(x))", "(6/7) * x ^ (7/6)" },
            { "1 / (sqrt(x) + cbrt(x))",
              "6 * sqrt(x) / cbrt(x) + 2 * sqrt(x) - 3 * cbrt(x) - 6 * "
              "log(sqrt(x) / cbrt(x) + 1)" },
            { "sqrt(cbrt(x) + 1)",
              "(2/35) * (15 * x + 8) * sqrt(cbrt(x) + 1) + (6/35) * "
              "cbrt(x) ^ 2 * sqrt(cbrt(x) + 1) - (8/35) * cbrt(x) * "
              "sqrt(cbrt(x) + 1)" },
            { "cbrt(x ^ 2 + 1) * sqrt(x ^ 2 + 1) * x",
              "(3/11) * (x ^ 2 + 1) ^ (3/2) * cbrt(x ^ 2 + 1)" },
            { "sqrt(sign(x)); x: real", "x * sqrt(sign(x))" },
            { "x / (x ^ 2 + 3 * x + sqrt(2)); x: real",
              "3 * log(abs(2 * x + 3 + sqrt(9 - 4 * sqrt(2)))) / (2 * "
              "sqrt(9 - 4 * sqrt(2))) + log(abs(x ^ 2 + 3 * x + sqrt(2))) "
              "/ 2 - 3 * log(abs(2 * x + 3 - sqrt(9 - 4 * sqrt(2)))) / (2 "
              "* sqrt(9 - 4 * sqrt(2)))" } };

    // d_tests_slope_at
    //   whether _slope and _term are one number in Number where the variables
    // have the values _at: within 1e-9 of the greater of its magnitude and 1,
    // and then one more in _good; or no finite number, either of them.
    template<typename Number>
    bool
    d_tests_slope_at(
        const m::expr_term&     _slope,
        const m::expr_term&     _term,
        const m::expr_bindings& _at,
        int&                    _good
    )
    {
        const m::expr_result<Number> f = m::expr_evaluate<Number>(_term, _at);
        const m::expr_result<Number> g = m::expr_evaluate<Number>(_slope, _at);

        if ( (f.is_err()) || (g.is_err()) )
        {
            return true;
        }

        const m::complex<long double> y(f.value());
        const m::complex<long double> z(g.value());
        const long double             size = std::hypot(y.real(), y.imag());
        const long double             off  =
            std::hypot(y.real() - z.real(), y.imag() - z.imag());

        if ( (!std::isfinite(size)) || (!std::isfinite(off)) )
        {
            return true;
        }

        ++_good;

        return (off <= 1.0e-9L * ( (size > 1.0L) ? size : 1.0L ));
    }

    // d_tests_letters
    //   numbers for a, b, c and n, with _declared, the _way-th of three: above
    // 0; below 0, where that is not declared otherwise; and numbers that are
    // not real, where nothing is.
    m::expr_bindings
    d_tests_letters(
        const m::expr_declarations& _declared,
        std::size_t                 _way
    )
    {
        static const char* const names[]       = { "a", "b", "c", "n" };
        static const double      values[][3][2] =
            { { { 2.3, 0.0 }, { -1.4, 0.0 }, {  0.8,  0.6 } },
              { { 0.6, 0.0 }, { -0.7, 0.0 }, { -1.1,  0.4 } },
              { { 1.7, 0.0 }, { -0.9, 0.0 }, { -0.5, -1.2 } },
              { { 2.5, 0.0 }, { -2.5, 0.0 }, {  1.5, -0.5 } } };
        const m::expr            pair          = m::parse("p + q * im");
        m::expr_bindings         made;

        for (std::size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            const m::expr_domain domain =
                m::expr_domain_of(_declared, names[i]).domain;
            const std::size_t    way    =
                ( (domain == m::expr_domain::complex)
                      ? _way
                      : ( ( (_way > 0) && (domain == m::expr_domain::real) )
                              ? 1 : 0 ) );

            made.at(names[i],
                    (way < 2) ? m::value(values[i][way][0])
                              : pair.eval(m::at("p", values[i][way][0])
                                              .at("q", values[i][way][1]))
                                    .value());
        }

        return made;
    }

    // d_tests_slope_is
    //   whether the derivative by x of _found is _term, both with _declared, at
    // numbers for the other variables three ways (d_tests_letters) and for x,
    // two of which at least give finite ones: real ones, below 0 too but where
    // x is declared positive; in complex numbers two between -1 and 0, or
    // beside a function's branch cut there, on which its derivative is not its
    // slope; and where it is not declared, three that are not real.
    bool
    d_tests_slope_is(
        const m::expr_term&         _found,
        const m::expr_term&         _term,
        const m::expr_declarations& _declared
    )
    {
        static const double points[]  = { 0.3, 0.7, 0.9, 1.3, 1.9, 2.6, 3.4,
                                          5.1, -0.3, -0.7, -1.6, -2.9 };
        static const double pairs[][2] = { { -0.4,  0.0 }, { -0.8,   0.0  },
                                           {  0.3,  0.8 }, { -0.6, -0.45 },
                                           {  1.2, -0.7 } };
        const m::expr_domain               domain =
            m::expr_domain_of(_declared, "x").domain;
        const m::expr_result<m::expr_term> slope  =
            m::expr_derivative(_found, "x", _declared);
        const m::expr                      pair   = m::parse("p + q * im");
        const std::size_t                  count  =
            ( (domain == m::expr_domain::positive)
                  ? 0
                  : ( (domain == m::expr_domain::complex) ? 5 : 2 ) );
        const std::size_t                  many   =
            sizeof(points) / sizeof(points[0]);
        bool                               same   = slope.is_ok();
        int                                good   = 0;

        for (std::size_t i = 0; ( (same) && (i < 2 * many) ); ++i)
        {
            const double x = points[i % many];

            if ( (x > 0.0) || (count > 0) )
            {
                same = d_tests_slope_at<long double>(
                           slope.value(), _term,
                           d_tests_letters(_declared, i / many).at("x", x),
                           good);
            }
        }

        for (std::size_t i = 0; ( (same) && (i < 3 * count) ); ++i)
        {
            const double* const at = pairs[i % count];

            for (int off = 0; off < ( (at[1] == 0.0) ? 2 : 1 ); ++off)
            {
                const int      before = good;
                const m::value x      =
                    ( ( (at[1] == 0.0) && (off == 0) )
                          ? m::value(at[0])
                          : pair.eval(m::at("p", at[0])
                                          .at("q", at[1] + 1.0e-6 * off))
                                .value() );

                same = ( (d_tests_slope_at<m::complex<long double> >(
                              slope.value(), _term,
                              d_tests_letters(_declared, i / count)
                                  .at("x", x),
                              good)) &&
                         ( (off == 0) || (good > before) ) );

                if (same)
                {
                    break;
                }
            }
        }

        return ( (same) && (good >= 2) );
    }

    // d_tests_integrands
    //   each of _cases integrated: written as it is there, or else, so that a
    // better one is no fault, at least one whose derivative is the integrand;
    // the first that is neither, and the first written otherwise, named.
    void
    d_tests_integrands(
        const d_tests_integrand* _cases,
        std::size_t              _count,
        const char*              _what
    )
    {
        std::string wrong;
        std::string other;

        for (std::size_t i = 0; ( (wrong.empty()) && (i < _count) ); ++i)
        {
            const m::expr read  = m::parse(_cases[i].term);
            const m::expr found = read.antiderivative("x");

            if ( (!found.ok()) ||
                 (!d_tests_slope_is(found.term(), read.term(),
                                    read.declarations())) )
            {
                wrong = std::string(_cases[i].term) + ": " + found.str();
            }
            else if ( (other.empty()) &&
                      (m::expr_render(found.term()) != _cases[i].want) )
            {
                other = std::string(_cases[i].term) + ": " + found.str();
            }
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        (std::string(_what) + ", its derivative the "
                                              "integrand " + wrong).c_str());
        D_TESTS_EXPECT( (other.empty()),
                        (std::string(_what) + ", as it is written " + other)
                            .c_str());

        return;
    }

    // d_tests_antiderivative_tables
    //   the three tables'.
    void
    d_tests_antiderivative_tables()
    {
        d_tests_integrands(d_tests_rational_integrands,
                           sizeof(d_tests_rational_integrands) /
                               sizeof(d_tests_rational_integrands[0]),
                           "a rational function's antiderivative");
        d_tests_integrands(d_tests_wave_integrands,
                           sizeof(d_tests_wave_integrands) /
                               sizeof(d_tests_wave_integrands[0]),
                           "a wave's, a logarithm's, an inverse function's");
        d_tests_integrands(d_tests_root_integrands,
                           sizeof(d_tests_root_integrands) /
                               sizeof(d_tests_root_integrands[0]),
                           "a root's");

        return;
    }

    // d_tests_no_antiderivative
    //   whether an antiderivative of the text _text in x is refused with
    // _status.
    bool
    d_tests_no_antiderivative(
        const char*   _text,
        m::expr_status _status
    )
    {
        const m::expr found = m::parse(_text).antiderivative("x");

        return ( (!found.ok()) &&
                 (found.error().status == _status) );
    }

    // d_tests_antiderivative_refused
    //   integrands with no antiderivative among the language's functions, and
    // one the rules do not find; the errors of a fold; a matrix or a quaternion
    // for the variable; and the steps spent, which the message says.
    void
    d_tests_antiderivative_refused()
    {
        const m::expr_status              none  =
            m::expr_status::no_closed_form;
        const m::expr                     hard  =
            m::parse("asinh(x) / (x ^ 2 + 4 * x + 5) ^ 2");
        m::expr_antiderivative_options    few;

        few.steps = 100;

        D_TESTS_EXPECT( (d_tests_no_antiderivative("exp(-x ^ 2)", none))  &&
                        (d_tests_no_antiderivative("exp(x) / x", none))   &&
                        (d_tests_no_antiderivative("sin(x) / x", none))   &&
                        (d_tests_no_antiderivative("log(x) / (x + 1)",
                                                   none))                 &&
                        (d_tests_no_antiderivative("x ^ x", none))        &&
                        (d_tests_no_antiderivative("x!", none))           &&
                        (d_tests_no_antiderivative("floor(x); x: real",
                                                   none))                 &&
                        (d_tests_no_antiderivative("x + exp(x ^ 2)", none)),
                        "no antiderivative among the language's functions, or "
                        "none the rules find");
        D_TESTS_EXPECT( (d_tests_no_antiderivative(
                             "cbrt(x) * (x ^ (1/3) + 1)", none))  &&
                        (d_tests_no_antiderivative(
                             "sqrt(cbrt(x))", none))              &&
                        (m::parse("cbrt(x) * (x ^ (1/3) + 1); "
                                  "x: positive")
                             .antiderivative("x").ok())           &&
                        (m::parse("sqrt(cbrt(x)); x: positive")
                             .antiderivative("x").ok()),
                        "a real cube root beside the principal one, or a root "
                        "of it, of a number that may be below 0");
        D_TESTS_EXPECT( (d_tests_no_antiderivative(
                             "frob(x)", m::expr_status::unknown_name))   &&
                        (d_tests_no_antiderivative(
                             "sin(x, 2)", m::expr_status::wrong_arity))  &&
                        (d_tests_no_antiderivative("x; x: matrix(2, 2)",
                                                   none))                &&
                        (d_tests_no_antiderivative("2 * x; x: quaternion",
                                                   none))                &&
                        (m::expr_antiderivative(m::expr_term(), "x")
                             .error().status ==
                             m::expr_status::missing_operand),
                        "the errors of a fold; a matrix or a quaternion to "
                        "integrate by; and a term made by default");
        D_TESTS_EXPECT( (hard.antiderivative("x", m::expr_declarations(), few)
                             .str() ==
                             "expr_antiderivative: no antiderivative by the "
                             "rules in the steps allowed")  &&
                        (m::parse("exp(-x ^ 2)").antiderivative("x").str() ==
                             "expr_antiderivative: no antiderivative by the "
                             "rules"),
                        "the steps spent, and not");

        return;
    }

    // d_tests_antiderivative_options
    //   each way to write a logarithm; what is taken not to be 0, and what is
    // not where the options say so; an answer as the rules make it, not proved;
    // and declarations given beside the text's.
    void
    d_tests_antiderivative_options()
    {
        const m::expr                        over    = m::parse("1 / x");
        const m::expr                        real    =
            m::parse("1 / (x - 1); x: real");
        const m::expr_declarations           none;
        const m::expr_antiderivative_options plain(m::expr_logarithm::plain);
        const m::expr_antiderivative_options size(
            m::expr_logarithm::magnitude);
        m::expr_antiderivative_options       strict;
        m::expr_antiderivative_options       made;

        strict.generic = m::expr_generic::refused;
        made.proved    = false;

        D_TESTS_EXPECT( (over.antiderivative("x").str() == "log(x)")  &&
                        (over.antiderivative("x", none, size).str() ==
                             "log(abs(x))")                           &&
                        (real.antiderivative("x").str() ==
                             "log(abs(x - 1)); x: real")              &&
                        (real.antiderivative("x", none, plain).str() ==
                             "log(x - 1); x: real")                   &&
                        (over.antiderivative(
                             "x", m::declare("x", m::expr_domain::real))
                             .str() == "log(abs(x)); x: real")        &&
                        (over.antiderivative(
                             "x", m::declare("x", m::expr_domain::positive),
                             size).str() == "log(x); x: positive"),
                        "a logarithm by the variable's domain, plain, or of a "
                        "magnitude");
        D_TESTS_EXPECT( (m::parse("x ^ n").antiderivative("x", none, strict)
                             .error().status ==
                             m::expr_status::no_closed_form)             &&
                        (m::parse("x ^ n; n: positive")
                             .antiderivative("x", none, strict).str() ==
                             "x ^ (n + 1) / (n + 1); n: positive")       &&
                        (m::parse("exp(a * x)")
                             .antiderivative("x", none, strict).error()
                             .status == m::expr_status::no_closed_form)  &&
                        (m::parse("exp(a * x)").antiderivative("x").str() ==
                             "exp(a * x) / a"),
                        "another variable taken not to be where the rule has "
                        "no answer, or not");
        D_TESTS_EXPECT( (m::parse("x * sin(x)")
                             .antiderivative("x", none, made).str() ==
                             m::parse("x * sin(x)").antiderivative("x")
                                 .str())                        &&
                        (m::parse("1 / (2 + cos(x))")
                             .integral("x", m::expr_number(m::value(0)),
                                       m::parse("2 * pi").term(), none, made)
                             .str() == "(2/3) * pi * sqrt(3)")  &&
                        (m::parse("exp(-x ^ 2)")
                             .antiderivative("x", none, made).error()
                             .status == m::expr_status::no_closed_form),
                        "as the rules make it, not proved");

        return;
    }

    // d_tests_antiderivative_steps
    //   integrands that take some steps, each allowed more and more of them:
    // refused, until it has an antiderivative, the same as with no limit.
    void
    d_tests_antiderivative_steps()
    {
        static const char* const texts[] =
            { "cos(3 * x + 2) / cos(x + 5)", "x ^ 3 * exp(2 * x) * sin(x)",
              "1 / (x ^ 3 + 1) ^ 2", "x ^ 2 * sqrt(x ^ 2 + 1)",
              "log(x) ^ 2 * atan(x) * 0 + log(x) ^ 3",
              "1 / (2 + cos(x)) ^ 2" };
        std::string wrong;

        for (std::size_t i = 0; ( (wrong.empty()) &&
                                  (i < sizeof(texts) / sizeof(texts[0])) ); ++i)
        {
            const m::expr                  read  = m::parse(texts[i]);
            const m::expr                  whole = read.antiderivative("x");
            m::expr_antiderivative_options few;
            m::expr                        found =
                m::expr(m::expr_error());

            for (few.steps = 1; ( (!found.ok()) && (few.steps < 1000000) );
                 few.steps += 1 + few.steps / 5)
            {
                found = read.antiderivative("x", m::expr_declarations(), few);

                if ( (!found.ok()) &&
                     (found.error().status != m::expr_status::no_closed_form) )
                {
                    break;
                }
            }

            wrong = ( ( (whole.ok()) && (found.ok())  &&
                        (found.str() == whole.str())  &&
                        (d_tests_slope_is(found.term(), read.term(),
                                          read.declarations())) )
                          ? wrong
                          : std::string(texts[i]) + ": " + found.str() );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("refused, and then found, by the steps allowed " +
                             wrong).c_str());

        return;
    }

    // d_tests_antiderivative_deep
    //   functions in one another, whose parts are many times as many as they
    // are: those of 60 and of 200 end within the steps, none found; and the
    // derivatives of fewer have what they are the derivatives of.
    void
    d_tests_antiderivative_deep()
    {
        static const char* const around[][2] =
            { { "tan(", ")" }, { "sin(", ")" }, { "(x + sinh(", "))" },
              { "(exp(x) + exp(", "))" }, { "(x + 1 / cos(", "))" },
              { "sqrt(1 + ", ")" } };
        static const struct
        {
            const char* before;
            const char* after;
            std::size_t n;
        } back[] =
            { { "sin(", ")", 6 }, { "exp(", ")", 12 }, { "tan(", ")", 4 },
              { "sqrt(", " + 1)", 12 } };
        std::string wrong;

        for (std::size_t i = 0; i < sizeof(around) / sizeof(around[0]); ++i)
        {
            for (std::size_t n = 60; n <= 200; n += 140)
            {
                const m::expr found =
                    m::parse(d_tests_nested(around[i][0], around[i][1], n))
                        .antiderivative("x");

                wrong += ( ( (!found.ok()) &&
                             (found.error().status ==
                                  m::expr_status::no_closed_form) )
                               ? ""
                               : around[i][0] );
            }
        }

        for (std::size_t i = 0; i < sizeof(back) / sizeof(back[0]); ++i)
        {
            const m::expr read  = m::parse(
                d_tests_nested(back[i].before, back[i].after, back[i].n));
            const m::expr found = read.diff("x").antiderivative("x");

            wrong += ( ( (found.ok()) &&
                         (found.str() == read.simplify().str()) )
                           ? ""
                           : back[i].before + found.str() );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a deep term given up by its steps, or found " +
                             wrong).c_str());

        return;
    }

    // d_tests_antiderivative_parts
    //   integrals of a term by its parts, where the rules do not read it whole:
    // a literal's elements; a matrix' multiple, on its side; piecewise of
    // conditions that do not read x, and of numbers x is below or above, made
    // continuous; a finite sum's body, and an integral's over another variable;
    // and those refused.
    void
    d_tests_antiderivative_parts()
    {
        static const d_tests_integrand cases[] = {
            { "[x, sin(x); 1, exp(x)]", "[x ^ 2 / 2, -cos(x); x, exp(x)]" },
            { "A * x; A: matrix(2, 2)", "A * (x ^ 2 / 2)" },
            { "x * A + sin(x) * B; A: matrix(2, 2); B: matrix(2, 2)",
              "(1/2) * x ^ 2 * A - cos(x) * B" },
            { "A / 2; A: matrix(2, 2)", "A / 2 * x" },
            { "piecewise(when(a > 0, x), otherwise(x ^ 2))",
              "piecewise(when(a > 0, x ^ 2 / 2), otherwise(x ^ 3 / 3))" },
            { "piecewise(when(x < 0, x), otherwise(x ^ 2))",
              "piecewise(when(x < 0, x ^ 2 / 2), otherwise(x ^ 3 / 3))" },
            { "piecewise(when(x < 0, 0), when(x < 1, x), "
              "when(x < 2, 2 - x), otherwise(0))",
              "piecewise(when(x < 0, 0), when(x < 1, x ^ 2 / 2), "
              "when(x < 2, 2 * x - x ^ 2 / 2 + (-1)), otherwise(1))" },
            { "piecewise(when(x > 1, x), when(x > 0, 1))",
              "piecewise(when(x > 1, x ^ 2 / 2), when(x > 0, x + (-1/2)))" },
            { "sum(x ^ k, k, 0, 3)",
              "sum(x ^ (k + 1) / (k + 1), k, 0, 3)" },
            { "integral(exp(-t ^ 2) * x, t, 0, 1)",
              "integral(x ^ 2 * exp(-t ^ 2) / 2, t, 0, 1)" } };
        std::string                    wrong;

        for (std::size_t i = 0; ( (wrong.empty()) &&
                                  (i < sizeof(cases) / sizeof(cases[0])) ); ++i)
        {
            const m::expr found =
                m::parse(cases[i].term).antiderivative("x");

            wrong = ( ( (found.ok()) &&
                        (m::expr_render(found.term()) == cases[i].want) )
                          ? wrong
                          : std::string(cases[i].term) + ": " + found.str() );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("by parts, as it is written " + wrong).c_str());
        D_TESTS_EXPECT( (d_tests_no_antiderivative(
                             "piecewise(when(x ^ 2 < 1, x), otherwise(1))",
                             m::expr_status::no_closed_form))  &&
                        (d_tests_no_antiderivative(
                             "piecewise(when(x < 1, x), when(x < 0, 2), "
                             "otherwise(1))",
                             m::expr_status::no_closed_form))  &&
                        (d_tests_no_antiderivative(
                             "sum(x ^ k, k, 0, x)",
                             m::expr_status::no_closed_form))  &&
                        (d_tests_no_antiderivative(
                             "series(x ^ k / k, k, 1)",
                             m::expr_status::no_closed_form)),
                        "conditions of no order, bounds that hold the "
                        "variable, and a series, refused");
        D_TESTS_EXPECT( (d_tests_no_antiderivative(
                             "x + 0 / 0",
                             m::expr_status::no_closed_form))  &&
                        (d_tests_no_antiderivative(
                             "x * log(0)",
                             m::expr_status::no_closed_form))  &&
                        (d_tests_no_antiderivative(
                             "x ^ (0 / 0)",
                             m::expr_status::no_closed_form)),
                        "and an integrand that has no value");

        return;
    }

    // d_tests_function_text
    //   a function drawn with _rng, of the _kind-th kind, as a text: a
    // polynomial times a wave or over another; one times a logarithm, a root,
    // an inverse or a hyperbolic function; a function of a function; a power of
    // a polynomial times a function; and a function over another.
    std::string
    d_tests_function_text(
        d_tests_rng& _rng,
        unsigned     _kind
    )
    {
        static const char* const numbers[] = { "2", "3", "1", "5", "1/2",
                                               "(-1)", "(-2)", "4", "3/2" };
        static const char* const waves[]   = { "exp", "sin", "cos" };
        static const char* const others[]  = { "log", "atan", "sqrt", "asin",
                                               "asinh", "tan", "sinh", "cosh",
                                               "tanh" };
        std::string              number[4];
        std::string              line[2];
        std::string              poly[2];
        std::string              name[2];

        for (int i = 0; i < 4; ++i)
        {
            number[i] = numbers[_rng.below(9)];
        }

        for (int i = 0; i < 2; ++i)
        {
            const unsigned shape = _rng.below(4);

            line[i] = ( (shape == 0)
                            ? std::string("x")
                            : ( (shape == 1)
                                    ? "(" + number[i] + " * x)"
                                    : ( (shape == 2)
                                            ? "(x + " + number[i] + ")"
                                            : "(" + number[i] + " * x + " +
                                                  number[i + 2] + ")" ) ) );
        }

        for (int i = 0; i < 2; ++i)
        {
            const unsigned shape = _rng.below(4);

            poly[i] = ( (shape == 0)
                            ? line[i]
                            : ( (shape == 1)
                                    ? "(x ^ 2 + " + number[i + 1] + ")"
                                    : ( (shape == 2)
                                            ? "(x ^ 3 - " + number[i + 1] +
                                                  " * x)"
                                            : "(x ^ 2 + " + number[i + 1] +
                                                  " * x + " + number[i + 2] +
                                                  ")" ) ) );
            name[i] = ( (_rng.below(2) == 0) ? waves[_rng.below(3)]
                                             : others[_rng.below(9)] );
        }

        // by kind
        switch (_kind)
        {
            case 0:
                return poly[0] + ( (_rng.below(2) == 0)
                                       ? " / " + poly[1]
                                       : " * " + (waves[_rng.below(3)] +
                                                  ("(" + line[0] + ")")) );
            case 1:
                return line[0] + " * " + others[_rng.below(9)] + "(" +
                       line[1] + ")";
            case 2:
                return name[0] + "(" + name[1] + "(" + line[0] + "))";
            case 3:
                return poly[0] + " ^ (" + number[0] + ") * " + name[0] +
                       "(" + line[1] + ")";
            default:
                break;
        }

        return name[0] + "(" + line[0] + ") / " + name[1] + "(" + line[1] +
               ")";
    }

    // d_tests_integrated_back
    //   whether the derivative _slope of the function _drawn is integrated, and
    // its answer's derivative's value is its own, where both are finite at two
    // of the points; and the answer, or why there is none, to _back.
    bool
    d_tests_integrated_back(
        const m::expr& _drawn,
        const m::expr& _slope,
        std::string&   _back
    )
    {
        const m::expr back = _slope.antiderivative("x");

        _back = back.str();

        // where it is not a number at two of the points, nothing to compare
        return ( (back.ok())    &&
                 (_slope.ok())  &&
                 ( (d_tests_slope_is(back.term(), _slope.term(),
                                     m::expr_declarations())) ||
                   (!d_tests_slope_is(_drawn.term(), _slope.term(),
                                      m::expr_declarations())) ) );
    }

    // d_tests_antiderivative_random
    //   the derivatives of 500 random functions, 100 of each kind, integrated
    // back; the first that is not, named.
    void
    d_tests_antiderivative_random()
    {
        d_tests_rng rng(20261224u);
        std::string wrong;
        std::string back;
        unsigned    found = 0;

        for (unsigned i = 0; ( (wrong.empty()) && (i < 500) ); ++i)
        {
            // in brackets, as a text may begin with one, a declaration's
            const std::string text  =
                "(" + d_tests_function_text(rng, i % 5) + ")";
            const m::expr     drawn = m::parse(text);
            const bool        near_ = d_tests_integrated_back(
                drawn, drawn.diff("x"), back);

            found += ( (near_) ? 1u : 0u );
            wrong  = ( (near_) ? wrong : text + ": " + back );
        }

        D_TESTS_EXPECT( ( (wrong.empty()) && (found == 500u) ),
                        ("500 random functions' derivatives integrated back " +
                             wrong).c_str());

        return;
    }

    // d_tests_antiderivative_chains
    //   the derivative of every function of one number of every other, where it
    // has one of an x that may be any number, integrated back; but for a root's
    // of a cube root, which is refused (S798). The first that is not, named.
    void
    d_tests_antiderivative_chains()
    {
        static const char* const names[] =
            { "sqrt",  "cbrt", "exp",   "expm1", "exp2",  "log",  "log1p",
              "log2",  "log10", "sin",  "cos",   "tan",   "asin", "acos",
              "atan",  "sinh", "cosh",  "tanh",  "asinh", "acosh",
              "atanh" };
        const std::size_t        count   = sizeof(names) / sizeof(names[0]);
        std::string              wrong;
        std::string              back;
        unsigned                 found   = 0;
        unsigned                 refused = 0;

        for (std::size_t i = 0; ( (wrong.empty()) && (i < count * count) ); ++i)
        {
            const std::string text  = std::string(names[i / count]) + "(" +
                                      names[i % count] + "(x))";
            const m::expr     drawn = m::parse(text);
            const bool        root  = ( (i / count < 2) && (i % count == 1) );
            const bool        near_ = d_tests_integrated_back(
                drawn, drawn.diff("x"), back);

            found   += ( (near_) ? 1u : 0u );
            refused += ( ( (root) && (!near_) ) ? 1u : 0u );
            wrong    = ( ( (near_) || (root) ) ? wrong : text + ": " + back );
        }

        D_TESTS_EXPECT( ( (wrong.empty()) && (found == 439u) &&
                          (refused == 2u) ),
                        ("every function of every other, its derivative "
                         "integrated back " + wrong).c_str());

        return;
    }

    // d_tests_definite
    //   struct: an integrand in x, with its declarations; two bounds; and its
    // integral between them as the language writes it, or why there is none.
    struct d_tests_definite
    {
        const char* term;
        const char* from;
        const char* to;
        const char* want;
    };

    // d_tests_definites
    //   table: integrals between numbers and between terms, over an infinite
    // range, down as up, across a jump of the antiderivative and a corner of
    // the integrand; those that diverge; and those not known.
    const d_tests_definite d_tests_definites[] =
        {
            { "x ^ 2", "0", "1", "(1/3)" },
            { "sin(x)", "0", "pi", "2" },
            { "1 / (1 + x ^ 2)", "0", "1", "pi / 4" },
            { "exp(-x)", "0", "inf", "1" },
            { "1 / (1 + x ^ 2)", "-inf", "inf", "pi" },
            { "x", "a", "b", "b ^ 2 / 2 - a ^ 2 / 2" },
            { "x ^ 2 * exp(x)", "a", "b",
              "(b ^ 2 - 2 * b + 2) * exp(b) - (a ^ 2 - 2 * a + 2) * exp(a)" },
            { "1 / x", "1", "2", "log(2)" },
            { "1 / x", "-1", "1", "diverges" },
            { "1 / x", "a", "b", "not known" },
            { "1 / x ^ 2", "1", "inf", "1" },
            { "1 / x ^ 2", "-1", "1", "diverges" },
            { "log(x)", "0", "1", "(-1)" },
            { "sqrt(x)", "0", "4", "(16/3)" },
            { "1 / sqrt(x)", "0", "1", "2" },
            { "1 / (2 + cos(x))", "0", "2 * pi", "(2/3) * pi * sqrt(3)" },
            { "1 / (2 + cos(x))", "0", "pi", "pi * sqrt(3) / 3" },
            { "sqrt(1 - x ^ 2)", "-1", "1", "pi / 2" },
            { "abs(x)", "-1", "2", "(5/2)" },
            { "x * exp(-a * x)", "0", "inf", "not known" },
            { "exp(-x ^ 2)", "0", "1", "not known" },
            { "cos(x) ^ 2", "0", "pi", "pi / 2" },
            { "atan(x)", "0", "1", "pi / 4 - log(2) / 2" },
            { "x ^ n", "0", "1", "not known" },
            { "1 / (x ^ 4 + 1)", "0", "1",
              "pi * sqrt(2) / 8 + sqrt(2) * log(sqrt(2) + 2) / 8 - sqrt(2) "
              "* log(2 - sqrt(2)) / 8" },
            { "1", "0", "0", "0" },
            { "1 / (2 + cos(x))", "0", "6 * pi", "2 * pi * sqrt(3)" },
            { "1 / (2 + cos(x))", "-pi", "3 * pi", "(4/3) * pi * sqrt(3)" },
            { "1 / (5 + 3 * sin(x))", "0", "2 * pi", "pi / 2" },
            { "tan(x)", "0", "pi / 4", "log(2) / 2" },
            { "tan(x)", "0", "pi", "diverges" },
            { "x ^ n; n: positive", "0", "1", "1 / (n + 1)" },
            { "x * exp(-a * x); a: positive", "0", "inf", "1 / a ^ 2" },
            { "1 / x; a: positive; b: positive", "a", "b", "log(b) - log(a)" },
            { "1 / x ^ 2; a: positive; b: positive", "a", "b",
              "1 / a - 1 / b" },
            { "1 / (x ^ 2 + a ^ 2); a: positive", "0", "inf", "pi / (2 * a)" },
            { "1 / (x ^ 4 + 1)", "0", "inf", "pi * sqrt(2) / 4" },
            { "1 / (x ^ 3 + 1)", "0", "inf", "(2/9) * pi * sqrt(3)" },
            { "1 / (x ^ 6 + 1)", "0", "inf", "pi / 3" },
            { "1 / x ^ 2", "2", "1", "(-1/2)" },
            { "1 / (x ^ 2 - 1)", "2", "3", "log((3/2)) / 2" },
            { "1 / (x ^ 2 - 1)", "0", "2", "diverges" },
            { "1 / (x ^ 2 - 2)", "0", "1",
              "sqrt(2) * log(sqrt(2) - 1) / 4 - sqrt(2) * log(sqrt(2) + 1) "
              "/ 4" },
            { "sqrt(abs(x))", "-1", "1", "(4/3)" },
            { "1 / sqrt(abs(x))", "-1", "1", "4" },
            { "asin(x)", "0", "1", "pi / 2 - 1" },
            { "acos(x)", "0", "1/2", "pi / 6 + 1 - sqrt(3) / 2" },
            { "x * sin(x)", "0", "pi", "pi" },
            { "sin(x) ^ 2 * cos(x) ^ 2", "0", "pi / 2", "pi / 16" },
            { "exp(-x) * sin(x)", "0", "inf", "(1/2)" },
            { "exp(-a * x) * sin(b * x); a: positive; b: real", "0", "inf",
              "b / (b ^ 2 + a ^ 2)" },
            { "log(x) ^ 2", "0", "1", "2" },
            { "x ^ 2 / (exp(x))", "0", "inf", "2" },
            { "1 / (x * log(x) ^ 2)", "2", "inf", "1 / log(2)" },
            { "sign(x)", "-1", "3", "2" },
            { "piecewise(when(x < 1, x), otherwise(1 / x))", "0", "2",
              "log(2) + (1/2)" },
            { "piecewise(when(x < 0, 1 / 0), otherwise(x))", "0", "1",
              "(1/2)" },
            { "[x, sin(x)]", "0", "1", "[(1/2), 1 - cos(1)]" },
            { "cos(n * x)", "0", "pi", "sin(pi * n) / n" },
            { "cos(n * x); n: integer", "0", "pi", "0" },
            { "1 / (1 + sin(x) ^ 2)", "0", "2 * pi", "pi * sqrt(2)" },
            { "sqrt(x ^ 2 + 1)", "0", "1", "sqrt(2) / 2 + asinh(1) / 2" },
            { "x / (x ^ 2 + 1)", "-1", "1", "0" },
            { "x * sin(n * x); n: integer", "0", "pi", "-pi * (-1) ^ n / n" },
            { "x ^ 2 * cos(n * x); n: integer", "-pi", "pi",
              "4 * pi * (-1) ^ n / n ^ 2" },
            { "1 / (1 + exp(x))", "0", "inf", "log(2)" },
            { "1 / cosh(x)", "-inf", "inf", "pi" },
            { "1 / sqrt(4 - x ^ 2)", "0", "1", "pi / 6" },
            { "x ^ 3 * exp(-x ^ 2)", "0", "inf", "(1/2)" },
            { "log(x) / x ^ 2", "1", "inf", "1" },
            { "sqrt(x) / (1 + x)", "0", "1", "2 - pi / 2" },
            { "abs(x - 1)", "0", "3", "(5/2)" },
            { "abs(sin(x))", "0", "2 * pi", "4" },
            { "max(x, 1 - x)", "0", "1", "(3/4)" },
            { "x * log(x)", "0", "1", "(-1/4)" },
            { "sin(x) / (1 + cos(x) ^ 2)", "0", "pi", "pi / 2" },
            { "2 ^ x", "0", "1", "1 / log(2)" },
            { "4 ^ x", "0", "1", "3 / log(4)" },
            { "1 / (x ^ 2 + x + 1)", "-inf", "inf", "(2/3) * pi * sqrt(3)" },
            { "exp(x) * cos(x)", "0", "pi / 2", "exp(pi / 2) / 2 - (1/2)" },
            { "A * x; A: matrix(2, 2)", "0", "1", "(1/2) * A" },
            { "floor(x)", "0", "3", "not known" },
            { "abs(x ^ 2 - 1)", "-2", "2", "4" },
            { "abs(cos(x))", "0", "2 * pi", "4" },
            { "sign(sin(x))", "0", "3 * pi / 2", "pi / 2" },
            { "abs(x) * exp(-abs(x))", "-inf", "inf", "2" },
            { "cbrt(x)", "-8", "1", "(-45/4)" },
            { "cbrt(1 - x)", "0", "9", "(-45/4)" },
            { "cos(sign(x))", "-1", "2", "3 * cos(1)" },
            { "cbrt(sign(x + 2))", "2", "-1", "(-3)" },
            { "2 * x / (x ^ 2 + 1)", "a", "b",
              "log(b ^ 2 + 1) - log(a ^ 2 + 1)" },
            { "x / sqrt(x ^ 2 + 1)", "a", "b",
              "sqrt(b ^ 2 + 1) - sqrt(a ^ 2 + 1)" },
            { "log(x ^ 2 + 1)", "a", "b",
              "b * log(b ^ 2 + 1) + 2 * atan(b) + 2 * a - 2 * b - a * "
              "log(a ^ 2 + 1) - 2 * atan(a)" },
            { "2 * x / (x ^ 2 - 1)", "a", "b", "not known" },
            { "sqrt(1 + cos(x))", "0", "2 * pi", "4 * sqrt(2)" },
            { "sin(log(x))", "0", "1", "(-1/2)" },
            { "exp(atan(x)) / (1 + x ^ 2) ^ (3/2)", "0", "inf",
              "exp(pi / 2) / 2 - (1/2)" } };

    // d_tests_definite_written
    //   a case's integral as it is written; "diverges", or "not known".
    std::string
    d_tests_definite_written(
        const d_tests_definite& _case
    )
    {
        const m::expr found = m::parse(_case.term)
                                  .integral("x",
                                            m::parse(_case.from).term(),
                                            m::parse(_case.to).term());

        if (found.ok())
        {
            return m::expr_render(found.term());
        }

        return ( (found.error().status == m::expr_status::no_convergence)
                     ? std::string("diverges")
                     : ( (found.error().status ==
                              m::expr_status::no_closed_form)
                             ? std::string("not known")
                             : found.error().message ) );
    }

    // d_tests_definite_is_near
    //   whether a case's integral, where it and its bounds are numbers, is the
    // one the rules of points compute, in long double, within 1e-9 of the
    // greater of its magnitude and 1; true where they are not.
    bool
    d_tests_definite_is_near(
        const d_tests_definite& _case
    )
    {
        const m::expr                     read = m::parse(_case.term);
        const m::expr_result<long double> from =
            m::parse(_case.from).eval<long double>();
        const m::expr_result<long double> to   =
            m::parse(_case.to).eval<long double>();
        const m::expr                     made =
            read.integral("x",
                          m::parse(_case.from).term(),
                          m::parse(_case.to).term());

        if ( (from.is_err()) || (to.is_err()) || (!made.ok()) )
        {
            return true;
        }

        const m::expr_result<long double> want = made.eval<long double>();
        const m::expr_result<long double> got  =
            read.integrate<long double>("x", from.value(), to.value());

        // one that holds another variable, or none the rules of points settle
        if ( (want.is_err()) || (got.is_err()) )
        {
            return true;
        }

        return (std::fabs(got.value() - want.value()) <=
                    1.0e-9L * ( (std::fabs(want.value()) > 1.0L)
                                    ? std::fabs(want.value())
                                    : 1.0L ));
    }

    // d_tests_definite_integrals
    //   each case's integral, as it is written, and near the number the rules
    // of points compute; the first that is not, named.
    void
    d_tests_definite_integrals()
    {
        const std::size_t count = sizeof(d_tests_definites) /
                                  sizeof(d_tests_definites[0]);
        std::string       wrong;
        std::string       far_;

        for (std::size_t i = 0; ( (wrong.empty()) && (i < count) ); ++i)
        {
            const std::string found =
                d_tests_definite_written(d_tests_definites[i]);

            wrong = ( (found == d_tests_definites[i].want)
                          ? wrong
                          : std::string(d_tests_definites[i].term) + " to " +
                                d_tests_definites[i].to + ": " + found );
            far_  = ( ( (!far_.empty()) ||
                        (d_tests_definite_is_near(d_tests_definites[i])) )
                          ? far_
                          : std::string(d_tests_definites[i].term) );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("an integral as a term " + wrong).c_str());
        D_TESTS_EXPECT( (far_.empty()),
                        ("an integral as the rules of points have it " +
                             far_).c_str());

        return;
    }

    // d_tests_definite_refused
    //   what no integral is given of: a term made by default; a function there
    // is not, in the integrand or a bound; and a bound that holds the variable.
    void
    d_tests_definite_refused()
    {
        const m::expr_term x    = m::expr_variable("x");
        const m::expr_term zero = m::expr_number(m::value(0));
        const m::expr_term one  = m::expr_number(m::value(1));
        const m::expr      read = m::parse("x ^ 2");

        D_TESTS_EXPECT( (m::expr_integral(m::expr_term(), "x", zero, one)
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (m::expr_integral(x, "x", m::expr_term(), one)
                             .error().status ==
                             m::expr_status::missing_operand)  &&
                        (m::expr_integral(x, "x", zero, x)
                             .error().status ==
                             m::expr_status::bad_binding)      &&
                        (read.integral("x", zero,
                                       m::parse("frob(1)").term())
                             .error().status ==
                             m::expr_status::unknown_name)     &&
                        (m::parse("frob(x)").integral("x", zero, one)
                             .error().status ==
                             m::expr_status::unknown_name)     &&
                        (m::parse("x +").integral("x", zero, one)
                             .error().status ==
                             m::parse("x +").error().status)   &&
                        (m::parse("x +").antiderivative("x")
                             .error().status ==
                             m::parse("x +").error().status),
                        "a term made by default, a function there is not, a "
                        "bound that holds the variable, and an error passed "
                        "on");
        D_TESTS_EXPECT( (read.integral("t", zero, one).str() == "x ^ 2")  &&
                        (read.integral("x", one, one).str() == "0")       &&
                        (m::parse("x ^ 2; a: real")
                             .integral("x", zero, m::parse("a").term())
                             .str() == "a ^ 3 / 3; a: real"),
                        "in a variable it does not hold; over no range; and "
                        "its declarations kept");

        return;
    }

    // d_tests_integral_as_value
    //   an integral in a text as a value: the rational number it is, its other
    // variables given exact ones, where the options ask for it; a long double
    // where it is no rational number, a variable's value is not exact, or they
    // do not ask; and in a type, that type's.
    void
    d_tests_integral_as_value()
    {
        m::expr_context plain;

        plain.integrals.exact = false;

        const m::expr read = m::parse("integral(a * x ^ 2, x, 0, b)");

        D_TESTS_EXPECT( (d_tests_valued("integral(x ^ 2, x, 0, 1)",
                                        m::value::ratio(1, 3)))   &&
                        (d_tests_valued("integral(sin(x), x, 0, pi)",
                                        m::value(2)))             &&
                        (d_tests_valued("integral(log(x), x, 0, 1)",
                                        m::value(-1)))            &&
                        (d_tests_valued("integral(sqrt(x), x, 0, 4)",
                                        m::value::ratio(16, 3)))  &&
                        (d_tests_valued("integral(x * exp(-x), x, 0, inf)",
                                        m::value(1)))             &&
                        (d_tests_valued("integral(1 / x ^ 2, x, 2, 1)",
                                        m::value::ratio(-1, 2)))  &&
                        (d_tests_valued("integral(abs(x - 1), x, 0, 3)",
                                        m::value::ratio(5, 2)))   &&
                        (d_tests_valued("sum(integral(x ^ k, x, 0, 1), "
                                        "k, 1, 3)",
                                        m::value::ratio(13, 12))),
                        "as a value, the rational number it is");
        D_TESTS_EXPECT( (read.eval(m::at("a", 3).at("b", 2)).value() ==
                             m::value(8))           &&
                        (!read.eval(m::at("a", 3.0).at("b", 2)).value()
                              .is_exact())          &&
                        (!m::parse("integral(1 / x, x, 1, 2)").eval()
                              .value().is_exact())  &&
                        (!m::parse("integral(x ^ 2, x, 0, 1)")
                              .eval(m::expr_bindings(), plain).value()
                              .is_exact())          &&
                        (std::fabs(m::parse("integral(x ^ 2, x, 0, 1)")
                                       .eval<double>().value() -
                                   (1.0 / 3.0)) <= 1.0e-15),
                        "of exact values alone, where it is asked, and is one");
#if D_INTERNAL_MATH_EXPR_DEFINED
        D_TESTS_EXPECT( (m::internal::expr_is_near_ratio(0.25L))         &&
                        (m::internal::expr_is_near_ratio(-7.0L / 3.0L))  &&
                        (m::internal::expr_is_near_ratio(0.0L))          &&
                        (m::internal::expr_is_near_ratio(
                             5000.0L / 9999.0L))                         &&
                        (!m::internal::expr_is_near_ratio(
                              3.14159265358979323846L))                  &&
                        (!m::internal::expr_is_near_ratio(1.0e20L)),
                        "a number near a fraction of a denominator to 10000, "
                        "or not");
#endif  // D_INTERNAL_MATH_EXPR_DEFINED

        return;
    }

    // d_tests_integral_simplified
    //   an integral in a text simplified: what an antiderivative makes of it,
    // where that is no longer than the call; the call where it is, where there
    // is none, or where it takes a variable not to be 0; and a sine's of turns,
    // and a power of 0, which such integrals come to.
    void
    d_tests_integral_simplified()
    {
        static const d_tests_integrand cases[] = {
            { "integral(x ^ 2 + 0 * x, x, 0, 1 + 1)", "(8/3)" },
            { "integral(1 / x, x, 1, 2)", "log(2)" },
            { "integral(sin(x), x, 0, a)", "1 - cos(a)" },
            { "integral(1 / (1 + x ^ 2), x, 0, 1)", "pi / 4" },
            { "3 * integral(x, x, 0, 1) + 1", "(5/2)" },
            { "integral(1 / x, x, -1, 1)", "integral(1 / x, x, (-1), 1)" },
            { "integral(exp(-x ^ 2), x, 0, 1)",
              "integral(exp(-x ^ 2), x, 0, 1)" },
            { "integral(x ^ 2 * exp(x), x, a, b)",
              "integral(x ^ 2 * exp(x), x, a, b)" },
            { "integral(cos(n * x), x, 0, 1)",
              "integral(cos(n * x), x, 0, 1)" },
            { "integral(cos(n * x), x, 0, 1); n: positive", "sin(n) / n" },
            { "sin(pi)", "0" },
            { "cos(3 * pi)", "(-1)" },
            { "sin(5 * pi / 6) + cos(pi / 3)", "1" },
            { "tan(3 * pi / 4)", "(-1)" },
            { "tan(pi / 2)", "tan(pi / 2)" },
            { "sin(pi / 5)", "sin(pi / 5)" },
            { "sin(2 * pi * n); n: integer", "0" },
            { "cos(pi * n); n: integer", "(-1) ^ n" },
            { "cos(2 * n * pi); n: integer", "1" },
            { "cos(pi * n)", "cos(pi * n)" },
            { "0 ^ a; a: positive", "0" },
            { "0 ^ a", "0 ^ a" } };
        std::string                    wrong;

        for (std::size_t i = 0; ( (wrong.empty()) &&
                                  (i < sizeof(cases) / sizeof(cases[0])) ); ++i)
        {
            const m::expr found = m::parse(cases[i].term).simplify();

            wrong = ( (m::expr_render(found.term()) == cases[i].want)
                          ? wrong
                          : std::string(cases[i].term) + ": " + found.str() );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("simplified " + wrong).c_str());

        return;
    }

    // d_tests_antiderivative_types
    //   by static assertion, each entry's type and each member's.
    void
    d_tests_antiderivative_types()
    {
        D_STATIC_ASSERT(
            (std::is_same<decltype(m::expr_antiderivative(
                              std::declval<const m::expr_term&>(),
                              std::declval<const std::string&>())),
                          m::expr_result<m::expr_term> >::value),
            "expr_antiderivative gives a term, or an error.");
        D_STATIC_ASSERT(
            (std::is_same<decltype(m::expr_integral(
                              std::declval<const m::expr_term&>(),
                              std::declval<const std::string&>(),
                              std::declval<const m::expr_term&>(),
                              std::declval<const m::expr_term&>())),
                          m::expr_result<m::expr_term> >::value),
            "expr_integral gives a term, or an error.");
        D_STATIC_ASSERT(
            (std::is_same<decltype(std::declval<const m::expr&>()
                                       .antiderivative(
                                           std::declval<
                                               const std::string&>())),
                          m::expr>::value),
            "expr::antiderivative gives a handle.");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_ANTIDERIVE_HPP
