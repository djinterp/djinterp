/*******************************************************************************
* djinterp [math]                                       t_expr_face_rewrites.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 10: substitution and simplification, with declared domains. The test
* includes the parts in order, one program; each part includes the one before
* it.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_rewrites.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.21
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_REWRITES_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_REWRITES_HPP 1

#include "./t_expr_face_parsing.hpp"    // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


namespace
{

    //==========================================================================
    // 10. REWRITES
    //==========================================================================

    // d_tests_substitutes
    //   whether _text, with the variable _variable replaced by the term of
    // _by, is written _want.
    bool
    d_tests_substitutes(
        const char* _text,
        const char* _variable,
        const char* _by,
        const char* _want
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);
        const m::expr_result<m::expr_term> by   = m::expr_parse(_by);

        return ( (term.is_ok())  &&
                 (by.is_ok())    &&
                 (m::expr_render(m::expr_substitute(term.value(),
                                                    _variable,
                                                    by.value())) == _want) );
    }

    // d_tests_simplifies
    //   whether _text, simplified, is written _want.
    bool
    d_tests_simplifies(
        const char* _text,
        const char* _want
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);

        return ( (term.is_ok()) &&
                 (m::expr_render(m::expr_simplify(term.value())) == _want) );
    }

    // d_tests_finite
    //   whether a fold's answer is a finite number or a boolean.
    bool
    d_tests_finite(
        const m::expr_result<m::value>& _answer
    )
    {
        bool        truth = false;
        long double real  = 0.0L;

        // no value
        if (_answer.is_err())
        {
            return false;
        }

        return ( (_answer.value().to(truth)) ||
                 ( (_answer.value().is_number())  &&
                   (_answer.value().to(real))     &&
                   (std::isfinite(real)) ) );
    }

    // d_tests_parts_finite
    //   whether each part of _term has a finite value at _bindings, as a
    // value: a number or a boolean, no error, infinity or NaN.
    bool
    d_tests_parts_finite(
        const m::expr_term&     _term,
        const m::expr_bindings& _bindings
    )
    {
        // each operand's parts
        if (m::expr_is_application(_term))
        {
            const std::vector<m::expr_term> operands =
                m::expr_operands_of(_term);

            for (std::size_t i = 0; i < operands.size(); ++i)
            {
                if (!d_tests_parts_finite(operands[i], _bindings))
                {
                    return false;
                }
            }
        }

        return d_tests_finite(m::expr_evaluate(_term,
                                               _bindings,
                                               m::expr_context()));
    }

    // d_tests_kept
    //   whether a simplified term's value is _was, the term's, as
    // simplify.hpp's banner has it: the same boolean; the same number,
    // exactly, where _was is exact; and where it is not, a number within a
    // billionth of it, relatively.
    bool
    d_tests_kept(
        const m::value&                 _was,
        const m::expr_result<m::value>& _now
    )
    {
        bool        truth_was = false;
        bool        truth_now = false;
        long double was       = 0.0L;
        long double now       = 0.0L;

        // no value now
        if (_now.is_err())
        {
            return false;
        }

        if (_was.to(truth_was))
        {
            return ( (_now.value().to(truth_now)) &&
                     (truth_now == truth_was) );
        }

        if (_was.is_exact())
        {
            return m::internal::expr_same_number(_was, _now.value());
        }

        return ( (_was.to(was))              &&
                 (_now.value().is_number())  &&
                 (_now.value().to(now))      &&
                 (std::fabs(now - was) <=
                      1e-9L * std::fmax(1.0L, std::fabs(was))) );
    }

    // d_tests_random_bindings
    //   each name of the alphabets bound to an exact number n / d, n from
    // -4 to 4 and d from 1 to 3, drawn in turn.
    m::expr_bindings
    d_tests_random_bindings(
        d_tests_rng& _rng
    )
    {
        static const char* const names[] = { "a", "b", "x", "y_1", "mod2",
                                             "when" };
        m::expr_bindings         bindings;

        for (std::size_t i = 0; i < 6; ++i)
        {
            const dj_math_imax numerator   =
                static_cast<dj_math_imax>(_rng.below(9)) - 4;
            const dj_math_imax denominator =
                static_cast<dj_math_imax>(_rng.below(3)) + 1;

            bindings.at(names[i],
                        m::value::ratio(numerator, denominator));
        }

        return bindings;
    }

    // d_tests_arithmetic
    //   the alphabet of arithmetic: the round trip's literals and names,
    // + - * / mod ^ and the unary - and +, and the constants pi and e,
    // whose values are inexact.
    d_tests_alphabet
    d_tests_arithmetic()
    {
        static const char* const     literals[]  = { "0", "1", "2", "10",
                                                     "0.5", "1.25", "3e2",
                                                     "007", ".5", "5.",
                                                     "1e-3", "123456789" };
        static const char* const     names[]     = { "a", "b", "x", "y_1",
                                                     "mod2", "when" };
        static const m::expr_op_kind kinds[]     = {
            m::expr_op_kind::add, m::expr_op_kind::sub, m::expr_op_kind::mul,
            m::expr_op_kind::div, m::expr_op_kind::mod, m::expr_op_kind::pow,
            m::expr_op_kind::neg, m::expr_op_kind::pos };
        static const char* const     constants[] = { "pi", "e" };
        const d_tests_alphabet       alphabet    = { literals, 12,
                                                     names, 6,
                                                     kinds, 8,
                                                     constants, 2,
                                                     D_NULLPTR, 0 };

        return alphabet;
    }

    // d_tests_substitute
    //   expr_substitute: the variable replaced, every other node as it was;
    // a constant and a function's name no variable; the replacement put in
    // whole; terms made by default.
    void
    d_tests_substitute()
    {
        const m::expr_term sum   = d_tests_x_plus_1();
        const m::expr_term two   = m::expr_number(m::value(2), "2");
        const m::expr_term none;

        D_TESTS_EXPECT( (d_tests_same(m::expr_substitute(sum, "x", two),
                                      d_tests_apply(m::expr_op_kind::add,
                                                    two,
                                                    m::expr_number(
                                                        m::value(1),
                                                        "1")))),
                        "the variable replaced, every other node as it "
                        "was");
        D_TESTS_EXPECT( (d_tests_same(m::expr_substitute(sum, "y", two),
                                      sum)),
                        "a variable the term has not: the term as it was");
        D_TESTS_EXPECT( (d_tests_substitutes("x ^ 2 * sin(x)",
                                             "x",
                                             "t + 1",
                                             "(t + 1) ^ 2 * sin(t + 1)")),
                        "roadmap Phase 2's example: x ^ 2 * sin(x), x by "
                        "t + 1");
        D_TESTS_EXPECT( (d_tests_substitutes("x * x",
                                             "x",
                                             "x + 1",
                                             "(x + 1) * (x + 1)")),
                        "the replacement put in whole, and not searched "
                        "again");
        D_TESTS_EXPECT( (d_tests_substitutes("pi * f(x) + true",
                                             "pi",
                                             "3",
                                             "pi * f(x) + true"))  &&
                        (d_tests_substitutes("pi * f(x) + true",
                                             "f",
                                             "3",
                                             "pi * f(x) + true"))  &&
                        (d_tests_substitutes("pi * f(x) + true",
                                             "true",
                                             "3",
                                             "pi * f(x) + true")),
                        "a constant, and a function's name, no variable");
        D_TESTS_EXPECT( (d_tests_substitutes(
                             "piecewise(when(x < 0, -x), otherwise(x))",
                             "x",
                             "y - 1",
                             "piecewise(when(y - 1 < 0, -(y - 1)), "
                             "otherwise(y - 1))")),
                        "in a call's arguments, and in piecewise's "
                        "branches");
        D_TESTS_EXPECT( (m::expr_substitute(none, "x", two).empty())  &&
                        (m::expr_substitute(sum, "x", none).empty())  &&
                        (d_tests_same(m::expr_substitute(sum, "y", none),
                                      sum))                           &&
                        (m::expr_render(m::expr_substitute(
                             d_tests_parsed("pi + 1"),
                             "pi",
                             none)) == "pi + 1"),
                        "terms made by default: none in none; none put in "
                        "for a variable the term has, none; for one it has "
                        "not, or a constant, the term");

        return;
    }

    // d_tests_substitute_random
    //   1,000 random terms of 2d's language (d_tests_language), x replaced
    // in each by a random term of arithmetic (d_tests_arithmetic): at a
    // random binding to exact numbers, each with x put in has the value the
    // term has with x bound to the replacement's value, or fails as it.
    void
    d_tests_substitute_random()
    {
        const d_tests_alphabet language   = d_tests_language();
        const d_tests_alphabet arithmetic = d_tests_arithmetic();
        d_tests_rng            rng(20261025u);
        std::size_t            same       = 0;

        for (unsigned i = 0; i < 1000; ++i)
        {
            const m::expr_term             term        =
                d_tests_random_term(rng,
                                    language,
                                    1 + (i % 5));
            const m::expr_term             replacement =
                d_tests_random_term(rng,
                                    arithmetic,
                                    i % 3);
            m::expr_bindings               at          =
                d_tests_random_bindings(rng);
            const m::expr_result<m::value> put         =
                m::expr_evaluate(replacement, at, m::expr_context());
            const m::expr_result<m::value> replaced    =
                m::expr_evaluate(m::expr_substitute(term, "x", replacement),
                                 at,
                                 m::expr_context());

            // x bound to the replacement's value, which it has
            if (put.is_err())
            {
                continue;
            }

            at.at("x", put.value());

            const m::expr_result<m::value> bound =
                m::expr_evaluate(term, at, m::expr_context());

            same += ( ( ( (replaced.is_err())  &&
                          (bound.is_err())     &&
                          (replaced.error() == bound.error()) ) ||
                        ( (replaced.is_ok())  &&
                          (bound.is_ok())     &&
                          (m::internal::expr_same_number(
                               replaced.value(),
                               bound.value())) ) ) ? 1 : 0 );
        }

        D_TESTS_EXPECT( (same == 1000),
                        "1,000 random terms, x replaced: each with the "
                        "value it has with x bound to the replacement's");

        return;
    }

    // d_tests_simplify_constants
    //   the constants folded, exactly, booleans as true and false; where a
    // value is inexact, an error, or none, the node as it is.
    void
    d_tests_simplify_constants()
    {
        const m::expr_result<m::expr_term> sixth =
            m::expr_parse("1/3 + 1/6");
        const m::expr_result<m::expr_term> tenths =
            m::expr_parse("0.1 + 0.2");

        D_TESTS_EXPECT( (sixth.is_ok()) &&
                        (d_tests_same(m::expr_simplify(sixth.value()),
                                      m::expr_number(
                                          m::value::ratio(1, 2)))),
                        "1/3 + 1/6: the number 1/2, exact, with no "
                        "literal");
        D_TESTS_EXPECT( (d_tests_simplifies("sqrt(4)", "2"))        &&
                        (d_tests_simplifies("sin(0)", "0"))         &&
                        (d_tests_simplifies("4 ^ 0.5", "2"))        &&
                        (d_tests_simplifies("7.5 mod 2", "(3/2)"))  &&
                        (d_tests_simplifies("10!", "3628800"))      &&
                        (d_tests_simplifies("-(3)", "(-3)")),
                        "calls, ^, mod, the factorial and -, folded where "
                        "exact");
        D_TESTS_EXPECT( (d_tests_same(m::expr_simplify(
                                          d_tests_parsed("1 < 2")),
                                      m::expr_constant("true")))         &&
                        (d_tests_simplifies("not true", "false"))        &&
                        (d_tests_simplifies("true and false", "false"))  &&
                        (d_tests_simplifies("1 = 1.0", "true"))          &&
                        (d_tests_simplifies("all_of(true, 1 < 2)",
                                            "true"))                     &&
                        (d_tests_simplifies("piecewise(when(false, 1), "
                                            "otherwise(2))",
                                            "2")),
                        "relations, logic and piecewise, folded to true, "
                        "false or a number");
        D_TESTS_EXPECT( (d_tests_simplifies("sqrt(2)", "sqrt(2)"))  &&
                        (d_tests_simplifies("25!", "25!"))          &&
                        (d_tests_simplifies("2 ^ 100", "2 ^ 100"))  &&
                        (d_tests_simplifies("2 * pi", "2 * pi")),
                        "an inexact value not folded: sqrt(2), 25!, 2 ^ 100, "
                        "2 * pi");
        D_TESTS_EXPECT( (d_tests_simplifies("pi < 4", "pi < 4")) &&
                        (d_tests_simplifies("1e400 = 1e400",
                                            "1e400 = 1e400")),
                        "no operand of a fold but an exact number, true or "
                        "false: pi < 4, and 1e400 = 1e400, as they are");
        D_TESTS_EXPECT( (d_tests_simplifies("1 / 0", "1 / 0"))        &&
                        (d_tests_simplifies("log(0)", "log(0)"))      &&
                        (d_tests_simplifies("true + 1", "true + 1"))  &&
                        (d_tests_simplifies("f(1)", "f(1)"))          &&
                        (d_tests_simplifies("atan2(1)", "atan2(1)")),
                        "an error's node, or a fold that fails, as it is");
        D_TESTS_EXPECT( (d_tests_simplifies("(1 + 2) * x", "3 * x")) &&
                        (d_tests_simplifies("abs(-3) + x", "3 + x")),
                        "a constant folded inside a term");
        D_TESTS_EXPECT( (tenths.is_ok())                                 &&
                        (d_tests_typed<double>("0.1 + 0.2",
                                               0.30000000000000004))     &&
                        (m::expr_evaluate<double>(
                             m::expr_simplify(tenths.value())).is_ok())  &&
                        (d_tests_same_real(
                             m::expr_evaluate<double>(
                                 m::expr_simplify(tenths.value())).value(),
                             0.3)),
                        "0.1 + 0.2 folded to 3/10: 0.3 in double, where the "
                        "doubles' sum is 0.30000000000000004");

        return;
    }

    // d_tests_simplify_powers
    //   x ^ 1, x ^ 0 and 1 ^ x; and the last two only where x is well
    // formed.
    void
    d_tests_simplify_powers()
    {
        D_TESTS_EXPECT( (d_tests_simplifies("x ^ 1", "x")) &&
                        (d_tests_simplifies("(x + y) ^ 1", "x + y")),
                        "x ^ 1 is x");
        D_TESTS_EXPECT( (d_tests_simplifies("x ^ 0", "1"))  &&
                        (d_tests_simplifies("1 ^ x", "1"))  &&
                        (d_tests_simplifies("sqrt(x) ^ 0", "1")),
                        "x ^ 0 and 1 ^ x are 1");
        D_TESTS_EXPECT( (d_tests_simplifies("f(x) ^ 0", "f(x) ^ 0")) &&
                        (d_tests_simplifies("1 ^ atan2(x)", "1 ^ atan2(x)")),
                        "x ^ 0 and 1 ^ x as they are where x is not well "
                        "formed");
        D_TESTS_EXPECT( (d_tests_simplifies("x ^ 2", "x ^ 2")) &&
                        (d_tests_simplifies("0 ^ x", "0 ^ x")),
                        "no other power changed");

        return;
    }

    // d_tests_simplify_roots
    //   a rational number times one square root, to a whole power; the sines,
    // cosines and tangents that D_CFG_MATH_EXPR_ANGLES has written as roots;
    // and a magnitude whose sign D_CFG_MATH_EXPR_COMPUTED_SIGNS has computed.
    void
    d_tests_simplify_roots()
    {
        D_TESTS_EXPECT( (d_tests_simplifies("sqrt(2) ^ 2", "2"))          &&
                        (d_tests_simplifies("(sqrt(2) / 2) ^ 2",
                                            "(1/2)"))                     &&
                        (d_tests_simplifies("(-3 * sqrt(5)) ^ 2", "45"))  &&
                        (d_tests_simplifies("(sqrt(2) / 2) ^ 3",
                                            "sqrt(2) / 4"))               &&
                        (d_tests_simplifies("(2 / sqrt(3)) ^ (-3)",
                                            "(3/8) * sqrt(3)"))           &&
                        (d_tests_simplifies("(-sqrt(5) / 3) ^ 3",
                                            "(-5/27) * sqrt(5)")),
                        "a number of one square root to a whole power");
        D_TESTS_EXPECT( (d_tests_simplifies("(sqrt(2) + 1) ^ 2",
                                            "(sqrt(2) + 1) ^ 2"))      &&
                        (d_tests_simplifies("(x * sqrt(2)) ^ 2",
                                            "(x * sqrt(2)) ^ 2"))      &&
                        (d_tests_simplifies("(sqrt(2) / 2) ^ (1 / 2)",
                                            "(sqrt(2) / 2) ^ (1/2)"))  &&
                        (d_tests_simplifies("(sqrt(2) / 2) ^ 1000",
                                            "(sqrt(2) / 2) ^ 1000"))   &&
                        (d_tests_simplifies("(sqrt(2) / 0) ^ 2",
                                            "(sqrt(2) / 0) ^ 2")),
                        "and none of another kind, or no exact one");
        D_TESTS_EXPECT( (d_tests_simplifies("sin(pi / 6)", "(1/2)"))       &&
                        (d_tests_simplifies("cos(2 * pi / 3)", "(-1/2)"))  &&
                        (d_tests_simplifies("tan(3 * pi / 4)", "(-1)"))    &&
                        (d_tests_simplifies("tan(pi / 2)", "tan(pi / 2)")),
                        "an angle whose sine is rational, in each");
#if ( D_CFG_MATH_EXPR_ANGLES == D_CFG_MATH_EXPR_ANGLES_RATIONAL )
        D_TESTS_EXPECT( (d_tests_simplifies("sin(pi / 4)", "sin(pi / 4)")) &&
                        (d_tests_simplifies("cos(pi / 6)", "cos(pi / 6)")),
                        "no other, where only those are asked for");
#else
        D_TESTS_EXPECT( (d_tests_simplifies("sin(pi / 4)", "sqrt(2) / 2"))  &&
                        (d_tests_simplifies("cos(pi / 6)", "sqrt(3) / 2"))  &&
                        (d_tests_simplifies("tan(pi / 3)", "sqrt(3)"))      &&
                        (d_tests_simplifies("tan(pi / 6)", "sqrt(3) / 3"))  &&
                        (d_tests_simplifies("cos(5 * pi / 4)",
                                            "(-1/2) * sqrt(2)"))            &&
                        (d_tests_simplifies("sin(1000001 * pi / 4)",
                                            "sqrt(2) / 2"))                 &&
                        (d_tests_simplifies("sin(pi / 4) ^ 2 + cos(pi / 3) "
                                            "^ 2", "(3/4)")),
                        "the common angles'");
#endif  // D_CFG_MATH_EXPR_ANGLES
#if ( D_CFG_MATH_EXPR_ANGLES == D_CFG_MATH_EXPR_ANGLES_ALL )
        D_TESTS_EXPECT( (d_tests_simplifies("sin(pi / 5)",
                                            "sqrt(10 - 2 * sqrt(5)) / 4"))  &&
                        (d_tests_simplifies("cos(pi / 12)",
                                            "(sqrt(2) + sqrt(6)) / 4"))     &&
                        (d_tests_simplifies("sin(pi / 8)",
                                            "sqrt(2 - sqrt(2)) / 2")),
                        "and each that square roots write");
#else
        D_TESTS_EXPECT( (d_tests_simplifies("sin(pi / 5)", "sin(pi / 5)")) &&
                        (d_tests_simplifies("sin(pi / 8)", "sin(pi / 8)")),
                        "and none that takes more than one root");
#endif  // D_CFG_MATH_EXPR_ANGLES
#if D_CFG_MATH_EXPR_COMPUTED_SIGNS
        D_TESTS_EXPECT( (d_tests_simplifies("abs(9 - 4 * sqrt(2))",
                                            "9 - 4 * sqrt(2)"))  &&
                        (d_tests_simplifies("abs(pi - 3)", "pi - 3")),
                        "a magnitude of what is computed to be above 0");
#else
        D_TESTS_EXPECT( (d_tests_simplifies("abs(9 - 4 * sqrt(2))",
                                            "abs(9 - 4 * sqrt(2))")) &&
                        (d_tests_simplifies("abs(pi - 3)", "abs(pi - 3)")),
                        "no sign computed, where none is to be");
#endif  // D_CFG_MATH_EXPR_COMPUTED_SIGNS

        return;
    }

    // d_tests_simplify_complex
    //   a complex number that simplification writes, as sqrt(-4)'s: itself in a
    // complex type, folded and compiled, and a NaN in a real one.
    void
    d_tests_simplify_complex()
    {
        typedef m::complex<double> complex;

        const m::expr          made = m::parse("sqrt(-4) * x").simplify();
        const m::expr_bindings at   = m::at("x", 1.5);
        const complex          want(0.0, 3.0);

        D_TESTS_EXPECT( (made.str() == "(0 + 2 * im) * x")        &&
                        (made.eval<complex>(at).value() == want)  &&
                        (made.compile<complex>().value().run(at)
                             .value() == want)                    &&
                        (std::isnan(made.eval<double>(at).value())),
                        "a complex number simplification writes, in each "
                        "type");

        return;
    }

    // d_tests_simplify_sums
    //   a sum's terms collected: the identities of + and -, like terms, the
    // exact numbers, terms of coefficient 0, in the order each first
    // stands.
    void
    d_tests_simplify_sums()
    {
        D_TESTS_EXPECT( (d_tests_simplifies("x + 0", "x"))   &&
                        (d_tests_simplifies("0 + x", "x"))   &&
                        (d_tests_simplifies("x - 0", "x"))   &&
                        (d_tests_simplifies("0 - x", "-x"))  &&
                        (d_tests_simplifies("-(-x)", "x"))   &&
                        (d_tests_simplifies("+x", "x")),
                        "x + 0, 0 + x and x - 0 are x, 0 - x is -x, -(-x) "
                        "and +x are x");
        D_TESTS_EXPECT( (d_tests_simplifies("x + x", "2 * x"))          &&
                        (d_tests_simplifies("2 * x + 3 * x", "5 * x"))  &&
                        (d_tests_simplifies("x * 2 + x", "3 * x"))      &&
                        (d_tests_simplifies("3 * x - 2 * x", "x"))      &&
                        (d_tests_simplifies("x - 3 * x", "(-2) * x")),
                        "like terms collected, their coefficients summed");
        D_TESTS_EXPECT( (d_tests_simplifies("x * y + y * x",
                                            "2 * x * y"))               &&
                        (d_tests_simplifies("(x + 1) * 2 + (x + 1) * 3",
                                            "5 * (x + 1)"))             &&
                        (d_tests_simplifies("x * 0.5 + x * 0.25",
                                            "(3/4) * x"))               &&
                        (d_tests_simplifies("x / 2 + x / 2", "x"))      &&
                        (d_tests_simplifies("2 / y + 1 / y", "3 / y"))  &&
                        (d_tests_simplifies("x / y + x / y",
                                            "2 * x / y"))               &&
                        (d_tests_simplifies("x / 0 + x / 0",
                                            "2 * x / 0"))               &&
                        (d_tests_simplifies("1 / y + 0", "1 / y")),
                        "factors in any order, sums for factors, rational "
                        "coefficients, and division");
        D_TESTS_EXPECT( (d_tests_simplifies("x * y + x / y",
                                            "x * y + x / y")) &&
                        (d_tests_simplifies("x + x * y", "x + x * y")),
                        "terms alike only in all their factors, each "
                        "dividing as it does");
        D_TESTS_EXPECT( (d_tests_simplifies("x + 1 + x", "2 * x + 1"))    &&
                        (d_tests_simplifies("1 + x + 2", "3 + x"))        &&
                        (d_tests_simplifies("1 + 2 + 3", "6"))            &&
                        (d_tests_simplifies("x - (y - x)", "2 * x - y"))  &&
                        (d_tests_simplifies("-(x + y) + x", "-y"))        &&
                        (d_tests_simplifies("x + -y", "x - y")),
                        "the exact numbers summed into one; in the order "
                        "each first stands; through -, brackets and the "
                        "unary -");
        D_TESTS_EXPECT( (d_tests_simplifies("x - x", "0"))            &&
                        (d_tests_simplifies("x + y - x - y", "0"))    &&
                        (d_tests_simplifies("sin(x) - sin(x)", "0"))  &&
                        (d_tests_simplifies("pi - pi", "0")),
                        "a term of coefficient 0 dropped");
        D_TESTS_EXPECT( (d_tests_simplifies("f(x) - f(x)", "0 * f(x)")) &&
                        (d_tests_simplifies("atan2(x) + 1 - atan2(x)",
                                            "0 * atan2(x) + 1")),
                        "a term of coefficient 0 kept where it is not well "
                        "formed");
        D_TESTS_EXPECT( (d_tests_simplifies("1 + x", "1 + x"))          &&
                        (d_tests_simplifies("a - b + c", "a - b + c"))  &&
                        (d_tests_simplifies("a - (b - c)", "a - (b - c)")),
                        "a sum with nothing to collect as it was");
        D_TESTS_EXPECT( (d_tests_simplifies(
                             "4611686018427387904 * x * 4 + y",
                             "4611686018427387904 * x * 4 + y")) &&
                        (d_tests_simplifies(
                             "4611686018427387904 * x + "
                             "4611686018427387904 * x",
                             "4611686018427387904 * x + "
                             "4611686018427387904 * x")),
                        "a sum as it was where a term's coefficient, or a "
                        "sum of them, passes the family's integers");

        return;
    }

    // d_tests_simplify_products
    //   a product's exact numbers multiplied into one coefficient, first; 1 *
    // x, x / 1 and 0 * x; and a quotient written as one.
    void
    d_tests_simplify_products()
    {
        D_TESTS_EXPECT( (d_tests_simplifies("2 * x * 3", "6 * x"))      &&
                        (d_tests_simplifies("x / 2 * 4", "2 * x"))      &&
                        (d_tests_simplifies("2 * x / 4", "(1/2) * x"))  &&
                        (d_tests_simplifies("2 * -x", "(-2) * x"))      &&
                        (d_tests_simplifies("-(2 * x)", "(-2) * x")),
                        "the exact numbers multiplied into one coefficient, "
                        "first, and the signs");
        D_TESTS_EXPECT( (d_tests_simplifies("1 * x", "x"))  &&
                        (d_tests_simplifies("x * 1", "x"))  &&
                        (d_tests_simplifies("x / 1", "x")),
                        "1 * x, x * 1 and x / 1 are x");
        D_TESTS_EXPECT( (d_tests_simplifies("0 * x", "0"))  &&
                        (d_tests_simplifies("x * 0", "0"))  &&
                        (d_tests_simplifies("0 / x", "0"))  &&
                        (d_tests_simplifies("2 * x * 0 * sin(y)", "0")),
                        "a product of an exact 0 is 0");
        D_TESTS_EXPECT( (d_tests_simplifies("0 * f(x)", "0 * f(x)")) &&
                        (d_tests_simplifies("x / 0", "x / 0")),
                        "0 * f(x) kept, f not well formed; x / 0 as it is");
        D_TESTS_EXPECT( (d_tests_simplifies("x * 2", "x * 2"))              &&
                        (d_tests_simplifies("x * (2 * y)", "x * (2 * y)"))  &&
                        (d_tests_simplifies("2 ^ 62 * x * 4",
                                            "4611686018427387904 * x * 4")),
                        "a product as it was where the collected one is no "
                        "smaller, or its coefficient passes the family's "
                        "integers");
        D_TESTS_EXPECT( (d_tests_simplifies("1 / (4 * a * b)",
                                            "1 / (4 * a * b)"))    &&
                        (d_tests_simplifies("2 * x / (4 * a)",
                                            "x / (2 * a)"))        &&
                        (d_tests_simplifies("1 / (4 * a) / b",
                                            "1 / (4 * a * b)"))    &&
                        (d_tests_simplifies("a * b / (a ^ 2 * (x + 1))",
                                            "b / (a * (x + 1))"))  &&
                        (d_tests_simplifies("2 * (-x * y / (8 * a))",
                                            "-x * y / (4 * a)"))   &&
                        (d_tests_simplifies("3 / (-6 * x)",
                                            "(-1) / (2 * x)")),
                        "a quotient with a number beneath, or of one bar, as "
                        "one: its number reduced, the denominator beneath, a "
                        "minus before the first factor above");
        D_TESTS_EXPECT( (d_tests_simplifies("x / a / b", "x / a / b"))  &&
                        (d_tests_simplifies("(1/2) / sqrt(x)",
                                            "(1/2) / sqrt(x)"))         &&
                        (d_tests_simplifies("x / (a * 2)",
                                            "x / (a * 2)"))             &&
                        (d_tests_simplifies("x + x + (1/2) / y",
                                            "2 * x + (1/2) / y"))       &&
                        (d_tests_simplifies("x + x + 1 / (2 * y)",
                                            "2 * x + 1 / (2 * y)")),
                        "quotients one after another, and a number before "
                        "one, as they are written");
        D_TESTS_EXPECT( (d_tests_simplifies("2 * x ^ (2 - 1) * 1",
                                            "2 * x")) &&
                        (d_tests_simplifies("2 * (x + x)", "4 * x")),
                        "the rules together: a derivative's shape, and a "
                        "sum inside a product");
        D_TESTS_EXPECT( (d_tests_simplifies("-1 * (x * 2 - (5 - y))",
                                            "(-2) * x + 5 - y")),
                        "a sum a product's collection makes, collected in "
                        "the next pass");

        return;
    }

    // d_tests_simplify_values
    //   what the value kept means, by examples: where each part is finite,
    // the same value; where a part is an error or infinite, another; a term
    // made by default; and the handle.
    void
    d_tests_simplify_values()
    {
        long double infinity = 0.0L;

        D_TESTS_EXPECT( (d_tests_simplifies("0 * (1 / x)", "0"))  &&
                        (d_tests_valued("0 * (1 / x)",
                                        m::value(0),
                                        m::at("x", 2)))           &&
                        (d_tests_value_of("0 * (1 / x)",
                                          m::at("x", 0)).kind() ==
                             D_MATH_VALUE_ERROR),
                        "0 * (1 / x) is 0: its value where x is not 0, and "
                        "at x = 0, where it was a pole error, 0");
        D_TESTS_EXPECT( (d_tests_simplifies("1 / (pi - pi)", "1 / 0"))    &&
                        (d_tests_value_of("1 / (pi - pi)").to(infinity))  &&
                        (std::isinf(infinity))                            &&
                        (d_tests_value_of("1 / 0").kind() ==
                             D_MATH_VALUE_ERROR),
                        "1 / (pi - pi) is 1 / 0, pi - pi the exact 0: a "
                        "pole error, where it was an infinity");
        D_TESTS_EXPECT( (m::expr_simplify(m::expr_term()).empty()),
                        "a term made by default: one made by default");
        D_TESTS_EXPECT( (m::parse("x + x").simplify().str() == "2 * x") &&
                        (m::parse("x ^ 2 * sin(x)").subs(
                             "x",
                             m::parse("t + 1")).simplify().str() ==
                             "(t + 1) ^ 2 * sin(t + 1)"),
                        "the handle's simplify and subs, its entries'");

        return;
    }

    // d_tests_simplify_lacking
    //   what has no value whatever its variables are stays, beside a factor 0,
    // in a difference of the same, to the power 0 and in a quotient of itself:
    // an operation on numbers that is an error, and an infinity's that is a
    // NaN. And what has one, or may have one, drops as it did.
    void
    d_tests_simplify_lacking()
    {
        static const struct
        {
            const char* text;
            const char* want;
        } cases[] =
            {
                { "0 / 0",                    "0 / 0" },
                { "sin(0) / 0",               "0 / 0" },
                { "x + 0 / 0",                "x + 0 / 0" },
                { "x * 0 / 0",                "0 / 0" },
                { "(x - x) / (y - y)",        "0 / 0" },
                { "x ^ (0 / 0)",              "x ^ (0 / 0)" },
                { "min(0 / 0, 1)",            "min(0 / 0, 1)" },
                { "x * log(0) - log(0) * x",  "0 * log(0)" },
                { "log(0) / log(0)",          "log(0) / log(0)" },
                { "(1 / 0) ^ 0",              "(1 / 0) ^ 0" },
                { "(0 ^ (-2)) ^ 0",           "(0 ^ (-2)) ^ 0" },
                { "1 ^ (1 / 0)",              "1 ^ (1 / 0)" },
                { "0 / (2 / 0)",              "0 / (2 / 0)" },
                { "0 / 0 ^ (-2)",             "0 / 0 ^ (-2)" },
                { "0 * 0 ^ (-sqrt(2))",       "0 * 0 ^ (-sqrt(2))" },
                { "sign(1 / 0)",              "sign(1 / 0)" },
                { "inf - inf",                "0 * inf" },
                { "0 * inf",                  "0 * inf" },
                { "inf / inf",                "inf / inf" },
                { "0 * exp(-inf)",            "0" },
                { "0 / inf",                  "0" },
                { "inf ^ 0",                  "1" },
                { "0 * 10 ^ 10000",           "0" },
                { "0 * (1 / x)",              "0" },
                { "0 ^ x / 0 ^ x",            "1" },
                { "piecewise(when(1 > 0, 1), otherwise(0 / 0))", "1" },
                { "0 * piecewise(when(x > 0, 1 / 0), otherwise(1))", "0" },
                { "integral(exp(-x * t ^ 3), t, 0, inf) - "
                  "integral(exp(-x * t ^ 3), t, 0, inf)",            "0" }
            };
        std::string wrong;

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            wrong += ( (d_tests_simplifies(cases[i].text, cases[i].want))
                           ? ""
                           : std::string(cases[i].text) + "; " );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("what has no value stays, and what may have one "
                         "drops " + wrong).c_str());

        // a 0 of a type, as a caller puts one
        const m::expr zero(m::expr_number(m::value(0.0)));

        D_TESTS_EXPECT( (m::parse("x / x").subs("x", zero)
                             .simplify().str() == "0 / 0")       &&
                        (m::parse("sin(x) / x").subs("x", zero)
                             .simplify().str() == "sin(0) / 0")  &&
                        (m::parse("0 * (y / x)").subs("x", zero)
                             .simplify().str() == "0 / 0"),
                        "nor what a 0 of a type divides");

        return;
    }

    // d_tests_simplify_random
    //   random terms of 2d's language and of arithmetic, each simplified:
    // no larger; a fixed point; its text, read back and simplified,
    // written the same; and at three random bindings to exact numbers,
    // where each part of the term has a finite value, the value it had.
    void
    d_tests_simplify_random()
    {
        const d_tests_alphabet alphabets[2] = { d_tests_language(),
                                                d_tests_arithmetic() };
        d_tests_rng            rng(20261024u);
        std::size_t            smaller      = 0;
        std::size_t            fixed        = 0;
        std::size_t            read         = 0;
        std::size_t            compared     = 0;
        std::size_t            kept         = 0;
        std::size_t            exact        = 0;
        std::size_t            inexact      = 0;
        std::size_t            truths       = 0;

        // 1,000 terms of each alphabet, up to five operators deep
        for (unsigned i = 0; i < 2000; ++i)
        {
            const m::expr_term                 term       =
                d_tests_random_term(rng,
                                    alphabets[i % 2],
                                    1 + ((i / 2) % 5));
            const m::expr_term                 simplified =
                m::expr_simplify(term);
            const m::expr_result<m::expr_term> back       =
                m::expr_parse(m::expr_render(simplified));

            smaller += ( (dj::size<m::expr_op, m::expr_atom>(simplified) <=
                          dj::size<m::expr_op, m::expr_atom>(term)) ? 1 : 0 );
            fixed   += ( (d_tests_same(m::expr_simplify(simplified),
                                       simplified)) ? 1 : 0 );
            read    += ( ( (back.is_ok()) &&
                           (m::expr_render(m::expr_simplify(back.value())) ==
                                m::expr_render(simplified)) ) ? 1 : 0 );

            // three bindings, each where every part is finite
            for (unsigned j = 0; j < 3; ++j)
            {
                const m::expr_bindings at = d_tests_random_bindings(rng);
                bool                   truth = false;

                if (!d_tests_parts_finite(term, at))
                {
                    continue;
                }

                const m::value was = m::expr_evaluate(term,
                                                      at,
                                                      m::expr_context())
                                         .value();

                ++compared;
                kept    += ( (d_tests_kept(was,
                                           m::expr_evaluate(
                                               simplified,
                                               at,
                                               m::expr_context()))) ? 1 : 0 );
                truths  += ( (was.to(truth)) ? 1 : 0 );
                exact   += ( (was.is_exact()) ? 1 : 0 );
                inexact += ( ( (!was.to(truth)) &&
                               (!was.is_exact()) ) ? 1 : 0 );
            }
        }

        D_TESTS_EXPECT( (smaller == 2000) &&
                        (fixed == 2000),
                        "2,000 random terms simplified: none larger, each a "
                        "fixed point");
        D_TESTS_EXPECT( (read == 2000),
                        "each simplified term's text, read back and "
                        "simplified, written the same");
        D_TESTS_EXPECT( (compared > 0) &&
                        (kept == compared),
                        "at random exact bindings where each part of the "
                        "term is finite, each simplified term's value the "
                        "term's");
        D_TESTS_EXPECT( (exact > 0)    &&
                        (inexact > 0)  &&
                        (truths > 0),
                        "among the values compared, exact ones, inexact "
                        "ones and booleans");

        return;
    }

    // d_tests_simplifies_declared
    //   whether _text, simplified with _declared, is written _want.
    bool
    d_tests_simplifies_declared(
        const char*                _text,
        const m::expr_declarations& _declared,
        const char*                _want
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);

        return ( (term.is_ok()) &&
                 (m::expr_render(m::expr_simplify(term.value(),
                                                  _declared)) == _want) );
    }

    // d_tests_known
    //   whether _text parses, and is known real, positive and an integer as
    // _real, _positive and _integer say, by _declared.
    bool
    d_tests_known(
        const char*                 _text,
        const m::expr_declarations& _declared,
        bool                        _real,
        bool                        _positive,
        bool                        _integer
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);

        return ( (term.is_ok())                                    &&
                 (m::expr_known_real(term.value(),
                                     _declared) == _real)          &&
                 (m::expr_known_positive(term.value(),
                                         _declared) == _positive)  &&
                 (m::expr_known_integer(term.value(),
                                        _declared) == _integer) );
    }

    // d_tests_known_sign
    //   whether _text parses, and is known real, not below 0 as _nonnegative
    // says and above 0 as _positive says, by _declared.
    bool
    d_tests_known_sign(
        const char*                 _text,
        const m::expr_declarations& _declared,
        bool                        _nonnegative,
        bool                        _positive
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);

        return ( (term.is_ok())                   &&
                 (m::expr_known_real(term.value(),
                                     _declared))  &&
                 (m::expr_known_nonnegative(term.value(),
                                            _declared) ==
                      _nonnegative)               &&
                 (m::expr_known_positive(term.value(),
                                         _declared) == _positive) );
    }

    // d_tests_declared
    //   the declarations of the tests below: x real, p positive, n an
    // integer, z complex, q a quaternion, A and B square matrices, V a
    // column, and M a matrix of no shape.
    m::expr_declarations
    d_tests_declared()
    {
        return m::declare("x", m::expr_domain::real)
                   .at("p", m::expr_domain::positive)
                   .at("n", m::expr_domain::integer)
                   .at("z", m::expr_domain::complex)
                   .at("q", m::expr_domain::quaternion)
                   .at("A", 2, 2)
                   .at("B", 2, 2)
                   .at("V", 2, 1)
                   .at("M", m::expr_domain::matrix);
    }

    // d_tests_declarations
    //   the declarations: a domain by name, the last of a name's kept, a
    // matrix's shape, and a complex number where none is declared (S274).
    void
    d_tests_declarations()
    {
        const m::expr_declarations none;
        const m::expr_declarations declared = d_tests_declared();
        const m::expr_declarations again    =
            m::declare("x", m::expr_domain::real)
                .at("x", m::expr_domain::integer);
        const m::expr_declaration* a        = declared.find("A");
        const m::expr_declaration* v        = declared.find("V");

        D_TESTS_EXPECT( (none.empty())                     &&
                        (none.size() == 0)                 &&
                        (none.find("x") == D_NULLPTR)      &&
                        (declared.size() == 9)             &&
                        (!declared.empty())                &&
                        (declared.find("y") == D_NULLPTR)  &&
                        (again.size() == 1)                &&
                        (again.find("x")->domain ==
                             m::expr_domain::integer),
                        "declarations by name, the last of a name's kept");
        D_TESTS_EXPECT( (a != D_NULLPTR)                       &&
                        (a->domain == m::expr_domain::matrix)  &&
                        (a->rows == 2)                         &&
                        (a->columns == 2)                      &&
                        (a->is_square())                       &&
                        (v != D_NULLPTR)                       &&
                        (!v->is_square())                      &&
                        (!declared.find("M")->is_square())     &&
                        (declared.find("M")->rows == 0)        &&
                        (m::declare("S", 3, 3).find("S")->is_square()),
                        "a matrix's shape, square where its rows are its "
                        "columns, of no shape where none is given");
        D_TESTS_EXPECT( (m::expr_domain_of(none, "x").domain ==
                             m::expr_domain::complex)                  &&
                        (!m::expr_domain_of(none, "x").is_real())      &&
                        (m::expr_domain_of(declared, "x").is_real())   &&
                        (m::expr_domain_of(declared, "p").is_real())   &&
                        (m::expr_domain_of(declared, "n").is_real())   &&
                        (!m::expr_domain_of(declared, "z").is_real())  &&
                        (!m::expr_domain_of(declared, "q").is_real())  &&
                        (m::expr_domain_of(declared, "y").domain ==
                             m::expr_domain::complex),
                        "a variable not declared a complex number; real, "
                        "positive and integer variables real");

        return;
    }

    // d_tests_known_signs
    //   what a real term is known to be beside 0: below it perhaps, not below
    // it, or above it, as domain.hpp's banner lists.
    void
    d_tests_known_signs()
    {
        const m::expr_declarations d = d_tests_declared();

        D_TESTS_EXPECT( (d_tests_known_sign("0", d, true, false))      &&
                        (d_tests_known_sign("p", d, true, true))       &&
                        (d_tests_known_sign("x", d, false, false))     &&
                        (d_tests_known_sign("-1", d, false, false))    &&
                        (d_tests_known_sign("abs(x)", d, true,
                                            false))                    &&
                        (d_tests_known_sign("x ^ 2", d, true, false))  &&
                        (d_tests_known_sign("n ^ 4", d, true, false))  &&
                        (d_tests_known_sign("x ^ 0", d, true, false))  &&
                        (d_tests_known_sign("x ^ 3", d, false,
                                            false))                    &&
                        (d_tests_known_sign("x ^ (-2)", d, true, true)),
                        "not below 0: 0, a modulus, an even power of a real "
                        "term, and what is above it");
        D_TESTS_EXPECT( (d_tests_known_sign("x ^ 2 + abs(n)", d, true,
                                            false))                       &&
                        (d_tests_known_sign("x ^ 2 * p + n ^ 2", d,
                                            true, false))                 &&
                        (d_tests_known_sign("x ^ 2 + 1", d, true, true))  &&
                        (d_tests_known_sign("abs(x) + n ^ 2 + p", d,
                                            true, true))                  &&
                        (d_tests_known_sign("x ^ 2 + x", d, false,
                                            false))                       &&
                        (d_tests_known_sign("x ^ 2 - 1", d, false,
                                            false))                       &&
                        (d_tests_known_sign("-(x ^ 2)", d, false,
                                            false))                       &&
                        (d_tests_known_sign("x ^ 2 / p", d, true,
                                            false))                       &&
                        (d_tests_known_sign("p / x ^ 2", d, true, true))  &&
                        (d_tests_known_sign("n ^ 2 / x ^ 2", d, true,
                                            false))                       &&
                        (d_tests_known_sign("p / x", d, false, false))    &&
                        (d_tests_known_sign("1 / (x ^ 2 + 1)", d, true,
                                            true)),
                        "sums and products of them, a sum above 0 with one "
                        "that is, and what is over one, where it is a number");
        D_TESTS_EXPECT( (d_tests_known_sign("sqrt(x ^ 2)", d, true,
                                            false))                         &&
                        (d_tests_known_sign("sqrt(0)", d, true, false))     &&
                        (d_tests_known_sign("sqrt(x ^ 2 + 1)", d, true,
                                            true))                          &&
                        (d_tests_known_sign("log(x ^ 2 + 1)", d, false,
                                            false))                         &&
                        (d_tests_known_sign("abs(x) ^ (1/2)", d, true,
                                            false))                         &&
                        (d_tests_known_sign("abs(x) ^ p", d, true,
                                            false))                         &&
                        (d_tests_known_sign("abs(x) ^ 3", d, true,
                                            false))                         &&
                        (d_tests_known_sign("(x ^ 2 + 1) ^ x", d, true,
                                            true))                          &&
                        (d_tests_known_sign("abs(x) ^ x", d, true, false))  &&
                        (d_tests_known("x ^ x", d, false, false,
                                       false))                              &&
                        (d_tests_known("log(x ^ 2)", d, false, false,
                                       false))                              &&
                        (d_tests_known("z ^ 2 + 1", d, false, false,
                                       false))                              &&
                        (d_tests_known("n ^ 2 + 1", d, true, true,
                                       true)),
                        "a root real of what is not below 0, a logarithm of "
                        "what is above it, and their powers");
        D_TESTS_EXPECT( (d_tests_known_sign("cbrt(p)", d, true, true))  &&
                        (d_tests_known_sign("tanh(x ^ 2)", d, true,
                                            false))                     &&
                        (d_tests_known_sign("sign(expm1(p))", d, true,
                                            true))                      &&
                        (d_tests_known_sign("log1p(abs(x))", d, true,
                                            false))                     &&
                        (d_tests_known_sign("log(atan(p))", d, false,
                                            false))                     &&
                        (d_tests_known_sign("cbrt(x)", d, false,
                                            false))                     &&
                        (d_tests_known("log1p(x)", d, false, false,
                                       false))                          &&
                        (d_tests_known_sign("sin(p)", d, false, false)),
                        "a function that keeps its argument's sign, and one "
                        "that does not");
        D_TESTS_EXPECT( (d_tests_known_sign("sum(x ^ 2, k, 1, n)", d,
                                            true, false))   &&
                        (d_tests_known_sign("sum(k ^ 2, k, 1, n) + 1", d,
                                            true, true))    &&
                        (d_tests_known_sign("product(abs(x), k, 1, n)", d,
                                            true, false))   &&
                        (d_tests_known_sign("integral(y ^ 2, y, 1, 0)", d,
                                            false, false))  &&
                        (d_tests_known_sign("limit(y ^ 2, y, x)", d,
                                            false, false))  &&
                        (d_tests_known_sign("sum(-2, k, 1, 3) + 3", d,
                                            false, false))  &&
                        (d_tests_known_sign("product(-2, k, 1, 3) + 3", d,
                                            false, false)),
                        "a sum's and a product's by the body's, a sum's of "
                        "no term 0, and not by the body's number; an "
                        "integral's and a limit's not");
        D_TESTS_EXPECT( (d_tests_known_sign("sqrt(2) - 1", d, true, true))  &&
                        (d_tests_known_sign("1 - sqrt(2)", d, false,
                                            false))                         &&
                        (d_tests_known_sign("(1 - sqrt(2)) * (2 - sqrt(5))",
                                            d, true, true))                 &&
                        (d_tests_known_sign("(1 - sqrt(2)) ^ 3 + 1", d,
                                            true, true))                    &&
                        (d_tests_known_sign("(1 - sqrt(2)) ^ 3", d, false,
                                            false))                         &&
                        (d_tests_known_sign("sqrt(9 - 4 * sqrt(2))", d,
                                            true, true))                    &&
                        (d_tests_known_sign("pi / log(2) - cbrt(91)", d,
                                            true, true))                    &&
                        (d_tests_known_sign("exp(abs(1 - e)) - 3 ^ (3/2)",
                                            d, true, true))                 &&
                        (d_tests_known_sign("sqrt(8) - 2 * sqrt(2)", d,
                                            false, false))                  &&
                        (d_tests_known_sign("x + sqrt(2) - 1", d, false,
                                            false))                         &&
                        (d_tests_known_sign("sin(1) - 1/2", d, false,
                                            false))                         &&
                        (d_tests_known("sqrt(1 - sqrt(2))", d, false, false,
                                       false)),
                        "a term of numbers alone by its value, where that "
                        "tells it from 0; a function past the banner's not");
        D_TESTS_EXPECT( (d_tests_simplifies_declared("abs(x ^ 2)", d,
                                                     "x ^ 2"))          &&
                        (d_tests_simplifies_declared("abs(x ^ 2 + 1)", d,
                                                     "x ^ 2 + 1"))      &&
                        (d_tests_simplifies_declared("abs(abs(x))", d,
                                                     "abs(x)"))         &&
                        (d_tests_simplifies_declared("abs(abs(z))", d,
                                                     "abs(abs(z))"))    &&
                        (d_tests_simplifies_declared(
                             "sqrt((x ^ 2 + 1) ^ 2)", d, "x ^ 2 + 1"))  &&
                        (d_tests_simplifies_declared("sign(x ^ 2 + 1)",
                                                     d, "1"))           &&
                        (d_tests_simplifies_declared("sign(x ^ 2)", d,
                                                     "sign(x ^ 2)"))    &&
                        (d_tests_simplifies_declared("arg(x ^ 2)", d,
                                                     "0")),
                        "the modulus and the argument of what is not below "
                        "0, and the sign of what is above it");

        return;
    }

    // d_tests_known_terms
    //   what a term is known to be, by its form and the declarations: real,
    // positive, an integer, or not known, as domain.hpp's banner lists.
    void
    d_tests_known_terms()
    {
        const m::expr_declarations d = d_tests_declared();

        D_TESTS_EXPECT( (d_tests_known("x", d, true, false, false))    &&
                        (d_tests_known("p", d, true, true, false))     &&
                        (d_tests_known("n", d, true, false, true))     &&
                        (d_tests_known("z", d, false, false, false))   &&
                        (d_tests_known("y", d, false, false, false))   &&
                        (d_tests_known("q", d, false, false, false))   &&
                        (d_tests_known("A", d, false, false, false))   &&
                        (d_tests_known("2", d, true, true, true))      &&
                        (d_tests_known("0.5", d, true, true, false))   &&
                        (d_tests_known("-2", d, true, false, true))    &&
                        (d_tests_known("pi", d, true, true, false))    &&
                        (d_tests_known("im", d, false, false, false))  &&
                        (d_tests_known("jm", d, false, false, false)),
                        "leaves: by the declarations, numbers by their "
                        "values, pi and e positive, im and jm not real");
        D_TESTS_EXPECT( (d_tests_known("x + p", d, true, false, false))  &&
                        (d_tests_known("p + 1", d, true, true, false))   &&
                        (d_tests_known("p * pi / 2", d, true, true,
                                       false))                           &&
                        (d_tests_known("n * 2 - 1", d, true, false,
                                       true))                            &&
                        (d_tests_known("n / 2", d, true, false, false))  &&
                        (d_tests_known("x ^ 2", d, true, false, false))  &&
                        (d_tests_known("n ^ 3", d, true, false, true))   &&
                        (d_tests_known("n ^ (-1)", d, true, false,
                                       false))                           &&
                        (d_tests_known("x ^ (1/2)", d, false, false,
                                       false))                           &&
                        (d_tests_known("p ^ x", d, true, true, false))   &&
                        (d_tests_known("x * z", d, false, false, false)),
                        "the arithmetic of known terms; a power real of an "
                        "integer exponent, or of a positive base");
        D_TESTS_EXPECT( (d_tests_known("exp(x)", d, true, true, false))   &&
                        (d_tests_known("cosh(x)", d, true, true, false))  &&
                        (d_tests_known("sin(x)", d, true, false, false))  &&
                        (d_tests_known("sqrt(p)", d, true, true, false))  &&
                        (d_tests_known("sqrt(x)", d, false, false,
                                       false))                            &&
                        (d_tests_known("sqrt(2)", d, true, true, false))  &&
                        (d_tests_known("sqrt(-2)", d, false, false,
                                       false))                            &&
                        (d_tests_known("log(-1)", d, false, false,
                                       false))                            &&
                        (d_tests_known("floor(x)", d, true, false,
                                       true))                             &&
                        (d_tests_known("abs(n)", d, true, false, true))   &&
                        (d_tests_known("abs(z)", d, false, false,
                                       false))                            &&
                        (d_tests_known("atan2(x, p)", d, true, false,
                                       false))                            &&
                        (d_tests_known("sin(x, p)", d, false, false,
                                       false))                            &&
                        (d_tests_known("f(x)", d, false, false, false)),
                        "functions: real of real arguments, sqrt and log "
                        "of positive ones, sqrt(-2) and log(-1) complex; a "
                        "wrong arity or an unknown function not known");

        return;
    }

    // d_tests_simplify_declared
    //   simplification with declared domains: the identities of real,
    // positive and integer variables, none of a complex one (S274); a
    // quaternion declared, and beside one, every factor not known real, in
    // its place (S376); a matrix declared, in its place, never well formed,
    // and square where its shape says so (S251); and the handle.
    void
    d_tests_simplify_declared()
    {
        const m::expr_declarations d = d_tests_declared();
        const m::expr_declarations none;

        D_TESTS_EXPECT( (d_tests_simplifies_declared("sqrt(x ^ 2)", d,
                                                     "abs(x)"))           &&
                        (d_tests_simplifies_declared("sqrt(p ^ 2)", d,
                                                     "p"))                &&
                        (d_tests_simplifies_declared("sqrt((x - p) ^ 2)",
                                                     d, "abs(x - p)"))    &&
                        (d_tests_simplifies_declared("abs(p)", d, "p"))   &&
                        (d_tests_simplifies_declared("conj(x)", d, "x"))  &&
                        (d_tests_simplifies_declared("real(x + 1)", d,
                                                     "x + 1"))            &&
                        (d_tests_simplifies_declared("imag(x)", d, "0"))  &&
                        (d_tests_simplifies_declared("sign(p)", d, "1"))  &&
                        (d_tests_simplifies_declared("arg(p + pi)", d,
                                                     "0"))                &&
                        (d_tests_simplifies_declared("floor(n + 1)", d,
                                                     "n + 1"))            &&
                        (d_tests_simplifies_declared("round(2 * n)", d,
                                                     "2 * n"))            &&
                        (d_tests_simplifies_declared("ceil(floor(x))", d,
                                                     "floor(x)")),
                        "the identities of real, positive and integer "
                        "variables (S274)");
        D_TESTS_EXPECT( (d_tests_simplifies_declared("sqrt(z ^ 2)", d,
                                                     "sqrt(z ^ 2)"))  &&
                        (d_tests_simplifies_declared("sqrt(y ^ 2)", d,
                                                     "sqrt(y ^ 2)"))  &&
                        (d_tests_simplifies_declared("sqrt(x ^ 2)", none,
                                                     "sqrt(x ^ 2)"))  &&
                        (d_tests_simplifies_declared("abs(x)", d,
                                                     "abs(x)"))       &&
                        (d_tests_simplifies_declared("conj(z)", d,
                                                     "conj(z)"))      &&
                        (d_tests_simplifies_declared("imag(y)", d,
                                                     "imag(y)"))      &&
                        (d_tests_simplifies_declared("sign(x)", d,
                                                     "sign(x)"))      &&
                        (d_tests_simplifies_declared("trunc(x)", d,
                                                     "trunc(x)"))     &&
                        (d_tests_simplifies_declared("imag(f(x))", d,
                                                     "imag(f(x))"))   &&
                        (d_tests_simplifies_declared("sqrt(x ^ 2, 1)", d,
                                                     "sqrt(x ^ 2, 1)")),
                        "none of them of a complex variable, declared or "
                        "not, nor where the term is not known so; imag of "
                        "an unknown function's call kept");
        D_TESTS_EXPECT( (d_tests_simplifies_declared("x * jm + jm * x", d,
                                                     "2 * x * jm"))       &&
                        (d_tests_simplifies_declared("x * jm + jm * x",
                                                     none,
                                                     "x * jm + jm * x"))  &&
                        (d_tests_simplifies_declared("z * km - km * z", d,
                                                     "z * km - km * z"))  &&
                        (d_tests_simplifies_declared(
                             "sqrt(-2) * jm + jm * sqrt(-2)", none,
                             "sqrt((-2)) * jm + jm * sqrt((-2))"))        &&
                        (d_tests_simplifies_declared(
                             "sqrt(2) * jm + jm * sqrt(2)", none,
                             "2 * sqrt(2) * jm"))                         &&
                        (d_tests_simplifies_declared("q * x + x * q", d,
                                                     "2 * q * x"))        &&
                        (d_tests_simplifies_declared("q * y + y * q", d,
                                                     "q * y + y * q"))    &&
                        (d_tests_simplifies_declared("q * jm + jm * q", d,
                                                     "q * jm + jm * q"))  &&
                        (d_tests_simplifies_declared("q - q", d, "0"))    &&
                        (d_tests_simplifies_declared("q ^ 0", d, "1"))    &&
                        (d_tests_simplifies_declared("y * z + z * y", d,
                                                     "2 * y * z")),
                        "beside a quaternion, jm or one declared, a factor "
                        "not known real in its place: a variable real "
                        "commutes, a complex one does not, nor sqrt(-2); "
                        "complex numbers commute among themselves "
                        "(S274, S376)");
        D_TESTS_EXPECT( (d_tests_simplifies_declared("A * B + B * A", d,
                                                     "A * B + B * A"))  &&
                        (d_tests_simplifies_declared("A * B + B * A",
                                                     none,
                                                     "2 * A * B"))      &&
                        (d_tests_simplifies_declared("A * B + A * B", d,
                                                     "2 * A * B"))      &&
                        (d_tests_simplifies_declared("A * x + x * A", d,
                                                     "2 * A * x"))      &&
                        (d_tests_simplifies_declared("A - A", d,
                                                     "0 * A"))          &&
                        (d_tests_simplifies_declared("0 * A", d,
                                                     "0 * A"))          &&
                        (d_tests_simplifies_declared("A ^ 0", d,
                                                     "A ^ 0"))          &&
                        (d_tests_simplifies_declared("x - x + A", d,
                                                     "0 + A"))          &&
                        (d_tests_simplifies_declared("A ^ 1", d, "A"))  &&
                        (d_tests_simplifies_declared("V ^ 1", d,
                                                     "V ^ 1"))          &&
                        (d_tests_simplifies_declared("M ^ 1", d,
                                                     "M ^ 1")),
                        "a matrix declared: in its place, never well "
                        "formed, A ^ 1 = A of a square one alone (S251)");
        D_TESTS_EXPECT( (m::expr_render(m::parse("sqrt(x ^ 2)").simplify(d)
                                            .term()) == "abs(x)")  &&
                        (m::parse("sqrt(x ^ 2)").simplify(d)
                             .declarations().size() == d.size())   &&
                        (m::parse("sqrt(x ^ 2)").simplify().str() ==
                             "sqrt(x ^ 2)")                        &&
                        (m::parse("sqrt(x ^ 2)").simplify(none).str() ==
                             "sqrt(x ^ 2)")                        &&
                        (m::parse("(").simplify(d).str() ==
                             m::parse("(").str())                  &&
                        (d_tests_same(m::expr_simplify(m::expr_term(), d),
                                      m::expr_term())),
                        "the handle's simplify with declarations, which its "
                        "handle holds, an error passed on, and a term made "
                        "by default");

        return;
    }

    // d_tests_magnitude
    //   |_value|, as a long double: where it is a number, abs of it.
    bool
    d_tests_magnitude(
        const m::value& _value,
        long double&    _out
    )
    {
        const m::expr_result<m::value> magnitude =
            m::expr_evaluate(m::expr_call("abs",
                                          std::vector<m::expr_term>(
                                              1,
                                              m::expr_variable("w"))),
                             m::at("w", _value),
                             m::expr_context());

        return ( (magnitude.is_ok())           &&
                 (magnitude.value().to(_out))  &&
                 (std::isfinite(_out)) );
    }

    // d_tests_complex_finite
    //   whether each part of _term has a value at _bindings that is a
    // boolean, or a number of finite magnitude, a complex one among them.
    bool
    d_tests_complex_finite(
        const m::expr_term&     _term,
        const m::expr_bindings& _bindings
    )
    {
        const m::expr_result<m::value> answer =
            m::expr_evaluate(_term, _bindings, m::expr_context());
        bool                           truth     = false;
        long double                    magnitude = 0.0L;

        // each operand's parts
        if (m::expr_is_application(_term))
        {
            const std::vector<m::expr_term> operands =
                m::expr_operands_of(_term);

            for (std::size_t i = 0; i < operands.size(); ++i)
            {
                if (!d_tests_complex_finite(operands[i], _bindings))
                {
                    return false;
                }
            }
        }

        return ( (answer.is_ok()) &&
                 ( (answer.value().to(truth)) ||
                   ( (answer.value().is_number()) &&
                     (d_tests_magnitude(answer.value(), magnitude)) ) ) );
    }

    // d_tests_complex_kept
    //   whether a simplified term's value is _was: the same boolean; the
    // same number, exactly, where _was is exact; and where it is not, a
    // number within a billionth of it, relatively, by magnitude.
    bool
    d_tests_complex_kept(
        const m::value&                 _was,
        const m::expr_result<m::value>& _now
    )
    {
        bool        truth_was = false;
        bool        truth_now = false;
        long double size      = 0.0L;
        long double apart     = 0.0L;

        // no value now
        if (_now.is_err())
        {
            return false;
        }

        if (_was.to(truth_was))
        {
            return ( (_now.value().to(truth_now)) &&
                     (truth_now == truth_was) );
        }

        if (_was.is_exact())
        {
            return m::internal::expr_same_number(_was, _now.value());
        }

        const m::expr_result<m::value> difference =
            m::expr_evaluate(m::expr_application(m::expr_op_kind::sub,
                                                 m::expr_variable("w"),
                                                 m::expr_variable("v")),
                             m::at("w", _was).at("v", _now.value()),
                             m::expr_context());

        return ( (difference.is_ok())                            &&
                 (d_tests_magnitude(_was, size))                 &&
                 (d_tests_magnitude(difference.value(), apart))  &&
                 (apart <= 1e-9L * std::fmax(1.0L, size)) );
    }

    // d_tests_domains
    //   the alphabet of the declared domains: x real, p positive, n an
    // integer and z complex (d_tests_declared), the arithmetic, pi and e,
    // and the functions the domains' identities rewrite, with exp and sin.
    d_tests_alphabet
    d_tests_domains()
    {
        static const char* const     literals[]  = { "0", "1", "2", "3",
                                                     "0.5", "1.25" };
        static const char* const     names[]     = { "x", "p", "n", "z" };
        static const m::expr_op_kind kinds[]     = {
            m::expr_op_kind::add, m::expr_op_kind::sub, m::expr_op_kind::mul,
            m::expr_op_kind::div, m::expr_op_kind::pow, m::expr_op_kind::neg,
            m::expr_op_kind::pos };
        static const char* const     constants[] = { "pi", "e" };
        static const char* const     functions[] = { "abs", "sqrt", "conj",
                                                     "real", "imag", "sign",
                                                     "arg", "floor", "ceil",
                                                     "round", "trunc", "exp",
                                                     "sin" };
        const d_tests_alphabet       alphabet    = { literals, 6,
                                                     names, 4,
                                                     kinds, 7,
                                                     constants, 2,
                                                     functions, 13 };

        return alphabet;
    }

    // d_tests_domain_bindings
    //   x bound to n / d, n from -4 to 4 and d from 1 to 3; p to n / d, n
    // from 1 to 9; n to an integer from -4 to 4; and z to a complex number
    // of two such parts; each in its domain, drawn in turn.
    m::expr_bindings
    d_tests_domain_bindings(
        d_tests_rng& _rng
    )
    {
        const dj_math_imax x_top  = static_cast<dj_math_imax>(_rng.below(9));
        const dj_math_imax x_down = static_cast<dj_math_imax>(_rng.below(3));
        const dj_math_imax p_top  = static_cast<dj_math_imax>(_rng.below(9));
        const dj_math_imax p_down = static_cast<dj_math_imax>(_rng.below(3));
        const dj_math_imax n      = static_cast<dj_math_imax>(_rng.below(9));
        const dj_math_imax re     = static_cast<dj_math_imax>(_rng.below(9));
        const dj_math_imax im     = static_cast<dj_math_imax>(_rng.below(9));
        const dj_math_imax z_down = static_cast<dj_math_imax>(_rng.below(3));
        const m::expr_result<m::value> z =
            m::expr_evaluate(m::expr_parse("u + v * im").value(),
                             m::at("u", m::value::ratio(re - 4, z_down + 1))
                                 .at("v", m::value::ratio(im - 4,
                                                          z_down + 1)),
                             m::expr_context());

        return m::at("x", m::value::ratio(x_top - 4, x_down + 1))
                   .at("p", m::value::ratio(p_top + 1, p_down + 1))
                   .at("n", m::value(n - 4))
                   .at("z", z.value());
    }

    // d_tests_simplify_declared_random
    //   random terms of the declared domains' alphabet, each simplified
    // with their declarations: no larger; a fixed point; its text, read
    // back and simplified, written the same; at three random bindings in
    // the domains, z complex, where each part of the term has a finite
    // value, the value it had; and some of them rewritten where no
    // declaration would leave them.
    void
    d_tests_simplify_declared_random()
    {
        const d_tests_alphabet     alphabet = d_tests_domains();
        const m::expr_declarations declared = d_tests_declared();
        d_tests_rng                rng(20261219u);
        std::size_t                smaller  = 0;
        std::size_t                fixed    = 0;
        std::size_t                read     = 0;
        std::size_t                compared = 0;
        std::size_t                kept     = 0;
        std::size_t                complex  = 0;
        std::size_t                rewrote  = 0;

        // 2,000 terms, up to four operators deep
        for (unsigned i = 0; i < 2000; ++i)
        {
            const m::expr_term                 term       =
                d_tests_random_term(rng,
                                    alphabet,
                                    1 + (i % 4));
            const m::expr_term                 simplified =
                m::expr_simplify(term, declared);
            const m::expr_result<m::expr_term> back       =
                m::expr_parse(m::expr_render(simplified));

            smaller += ( (dj::size<m::expr_op, m::expr_atom>(simplified) <=
                          dj::size<m::expr_op, m::expr_atom>(term)) ? 1 : 0 );
            fixed   += ( (d_tests_same(m::expr_simplify(simplified,
                                                        declared),
                                       simplified)) ? 1 : 0 );
            read    += ( ( (back.is_ok()) &&
                           (m::expr_render(m::expr_simplify(
                                back.value(),
                                declared)) ==
                                m::expr_render(simplified)) ) ? 1 : 0 );
            rewrote += ( (!d_tests_same(simplified,
                                        m::expr_simplify(term))) ? 1 : 0 );

            // three bindings in the domains, each where every part is
            // finite
            for (unsigned j = 0; j < 3; ++j)
            {
                const m::expr_bindings at = d_tests_domain_bindings(rng);
                bool                   truth = false;

                if (!d_tests_complex_finite(term, at))
                {
                    continue;
                }

                const m::value was = m::expr_evaluate(term,
                                                      at,
                                                      m::expr_context())
                                         .value();

                ++compared;
                kept    += ( (d_tests_complex_kept(
                                  was,
                                  m::expr_evaluate(simplified,
                                                   at,
                                                   m::expr_context()))) ? 1
                                                                        : 0 );
                complex += ( ( (!was.to(truth)) &&
                               (m::expr_is_complex(was)) ) ? 1 : 0 );
            }
        }

        D_TESTS_EXPECT( (smaller == 2000)  &&
                        (fixed == 2000)    &&
                        (read == 2000),
                        "2,000 random terms of declared variables "
                        "simplified: none larger, each a fixed point, its "
                        "text read back the same");
        D_TESTS_EXPECT( (compared > 0)      &&
                        (kept == compared)  &&
                        (complex > 0),
                        "at random bindings in the domains, z complex, "
                        "where each part is finite, each simplified term's "
                        "value the term's; complex values among them");
        D_TESTS_EXPECT( (rewrote > 0),
                        "some terms rewritten by their declarations alone");

        return;
    }

    // d_tests_rewrites
    //   the derivative's entries, stubs until step 25 (4a), of x + 1: by x
    // 1, twice 0, and its gradient by x and y [1, 0] (section 15 has the
    // rest).
    void
    d_tests_rewrites()
    {
        const m::expr_term sum = d_tests_x_plus_1();
        const m::expr_result<std::vector<m::expr_term> > gradient =
            m::expr_gradient(sum,
                             std::vector<std::string>{ "x",
                                                       "y" });

        D_TESTS_EXPECT( (m::expr_derivative(sum, "x").is_ok()) &&
                        (m::expr_render(m::expr_derivative(sum, "x")
                                            .value()) == "1"),
                        "expr_derivative of x + 1: 1");
        D_TESTS_EXPECT( (m::expr_derivative(sum, "x", 2).is_ok()) &&
                        (m::expr_render(m::expr_derivative(sum, "x", 2)
                                            .value()) == "0"),
                        "expr_derivative of order 2: 0");
        D_TESTS_EXPECT( (gradient.is_ok())                            &&
                        (gradient.value().size() == 2)                &&
                        (m::expr_render(gradient.value()[0]) == "1")  &&
                        (m::expr_render(gradient.value()[1]) == "0"),
                        "expr_gradient by x and y: 1 and 0");

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_REWRITES_HPP
