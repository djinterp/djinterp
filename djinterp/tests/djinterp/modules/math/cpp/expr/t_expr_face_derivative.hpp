/*******************************************************************************
* djinterp [math]                                     t_expr_face_derivative.hpp
*
* One part of t_expr_face.cpp, the expression language's face test (S438), its
* section 15: the symbolic derivative. The test includes the parts in order,
* one program; each part includes the one before it.
*   The derivative of each operator and function, as SymPy writes it or as the
* rules build it, simplified; its errors; the n-th derivative, the gradient
* and the handle's diff; a quotient's, as it is written, and taken again and
* again; its values at SymPy's references, 216 of them, made by the record's
* sympy_refs_c95.py; and on random terms, at random complex bindings and at
* random real ones of declared variables, its value the difference quotient's.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face_derivative.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DERIVATIVE_HPP
#define DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DERIVATIVE_HPP 1

#include "./t_expr_face_handle.hpp"    // the part before

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


namespace
{

    //==========================================================================
    // 15. THE DERIVATIVE
    //==========================================================================

    // d_tests_derived
    //   the derivative of _text by x, with _declared, written: its term's
    // text, without the declarations its handle holds; or its error's
    // message.
    std::string
    d_tests_derived(
        const char*                 _text,
        const m::expr_declarations& _declared
    )
    {
        const m::expr derived = m::parse(_text).diff("x", _declared);

        return ( (derived.ok()) ? m::expr_render(derived.term())
                                : derived.str() );
    }

    // d_tests_derived_status
    //   whether the derivative of _text by x, with _declared, is the error
    // _status.
    bool
    d_tests_derived_status(
        const char*                 _text,
        const m::expr_declarations& _declared,
        m::expr_status              _status
    )
    {
        const m::expr_result<m::expr_term> derivative =
            m::expr_derivative(d_tests_parsed(_text), "x", _declared);

        return ( (derivative.is_err()) &&
                 (derivative.error().status == _status) );
    }

    // d_tests_real_x
    //   x and y declared real, A a square matrix of two rows, q a
    // quaternion.
    m::expr_declarations
    d_tests_real_x()
    {
        return m::declare("x", m::expr_domain::real)
                   .at("y", m::expr_domain::real)
                   .at("A", 2, 2)
                   .at("q", m::expr_domain::quaternion);
    }

    // d_tests_derivative_rules
    //   each operator's rule and each function's, as the banner of
    // derivative.hpp gives them, simplified.
    void
    d_tests_derivative_rules()
    {
        const m::expr_declarations none;
        const m::expr_declarations real = d_tests_real_x();

        D_TESTS_EXPECT( (d_tests_derived("x ^ 2 + 3 * x", none) ==
                             "2 * x + 3")                        &&
                        (d_tests_derived("x * y", none) == "y")  &&
                        (d_tests_derived("x ^ 2 * sin(x)", none) ==
                             "2 * x * sin(x) + x ^ 2 * cos(x)")  &&
                        (d_tests_derived("1 / x", none) ==
                             "(-1) / x ^ 2")                     &&
                        (d_tests_derived("x / (1 + x)", none) ==
                             "1 / (1 + x) ^ 2")                  &&
                        (d_tests_derived("-x + 1 - (2 * x)", none) ==
                             "(-3)")                             &&
                        (d_tests_derived("x ^ x", none) ==
                             "x ^ x * (log(x) + 1)")             &&
                        (d_tests_derived("2 ^ x", none) ==
                             "2 ^ x * log(2)")                   &&
                        (d_tests_derived("e ^ x", none) == "e ^ x"),
                        "sums, products, quotients and powers: a power's "
                        "three rules, e ^ x's own");
        D_TESTS_EXPECT( (d_tests_derived("sin(x) ^ 2", none) ==
                             "2 * sin(x) * cos(x)")                     &&
                        (d_tests_derived("exp(2 * x)", none) ==
                             "2 * exp(2 * x)")                          &&
                        (d_tests_derived("log(x)", none) == "1 / x")    &&
                        (d_tests_derived("tan(x)", none) ==
                             "1 + tan(x) ^ 2")                          &&
                        (d_tests_derived("atan(x)", none) ==
                             "1 / (1 + x ^ 2)")                         &&
                        (d_tests_derived("asinh(x)", none) ==
                             "1 / sqrt(x ^ 2 + 1)")                     &&
                        (d_tests_derived("cos(x)", none) == "-sin(x)")  &&
                        (d_tests_derived("complex(x, 2 * x)", none) ==
                             "1 + 2 * im"),
                        "the chain rule of the table's partials, the "
                        "argument's derivative first");
        D_TESTS_EXPECT( (d_tests_derived("abs(x)", real) == "sign(x)")    &&
                        (d_tests_derived("abs(x - 1)", real) ==
                             "sign(x - 1)")                               &&
                        (d_tests_derived("sign(x)", real) == "0")         &&
                        (d_tests_derived("floor(x)", real) == "0")        &&
                        (d_tests_derived("real(x)", real) == "1")         &&
                        (d_tests_derived("conj(x)", real) == "1")         &&
                        (d_tests_derived("fmod(x, 2)", real) == "1")      &&
                        (d_tests_derived("x mod 3", real) == "1")         &&
                        (d_tests_derived("atan2(x, 1)", real) ==
                             "1 / (1 + x ^ 2)")                           &&
                        (d_tests_derived("max(x, 1)", real) ==
                             "piecewise(when(x >= 1, 1), otherwise(0))")  &&
                        (d_tests_derived("min(x, y, 2)", real) ==
                             "piecewise(when(x <= y and x <= 2, 1), "
                             "when(y <= 2, 0), otherwise(0))"),
                        "the functions of the reals, of x declared real "
                        "(S274)");
        D_TESTS_EXPECT( (m::parse("asin(sign(x)); x: positive")
                             .diff("x").str() == "0; x: positive")  &&
                        (m::parse("acosh(abs(x) / x); x: positive")
                             .diff("x").str() == "0; x: positive")  &&
                        (d_tests_derived("log(x - x + 1) + asin(x - x + 1)",
                                         none) == "0"),
                        "nothing of an argument that is constant, where the "
                        "function has no slope there either (S832)");
        D_TESTS_EXPECT( (d_tests_derived("piecewise(when(x > 0, x ^ 2), "
                                         "otherwise(-x))", none) ==
                             "piecewise(when(x > 0, 2 * x), "
                             "otherwise((-1)))")                         &&
                        (d_tests_derived("piecewise(when(x > 0, 1), "
                                         "otherwise(2))", none) == "0")  &&
                        (d_tests_derived("[x, x ^ 2]", none) ==
                             "[1, 2 * x]")                               &&
                        (d_tests_derived("[[x, 1]; [0, 1]]", none) ==
                             "[[1, 0]; [0, 0]]")                         &&
                        (d_tests_derived("A * x + x * A", real) ==
                             "2 * A")                                    &&
                        (d_tests_derived("A", real) == "0 * A")          &&
                        (d_tests_derived("x * jm * x", none) ==
                             "jm * x + x * jm")                          &&
                        (d_tests_derived("x * jm * x", real) ==
                             "2 * jm * x")                               &&
                        (d_tests_derived("[x, 2]'", real) == "[1, 0]'"),
                        "piecewise of its branches, literals in their "
                        "shapes, matrices and quaternions in their order");
        D_TESTS_EXPECT( (d_tests_derived("trace(A * x)", real) ==
                             "trace(A)")                                   &&
                        (d_tests_derived("transpose([x, 2])", none) ==
                             "transpose([1, 0])")                          &&
                        (d_tests_derived("inv([[x, 1]; [0, 1]])", none) ==
                             "-(inv([[x, 1]; [0, 1]]) * [[1, 0]; [0, 0]] "
                             "* inv([[x, 1]; [0, 1]]))")                   &&
                        (d_tests_derived("det([[x, 1]; [2, x]])", none) ==
                             "det([[x, 1]; [2, x]]) * trace(inv([[x, 1]; "
                             "[2, x]]) * [[1, 0]; [0, 1]])")               &&
                        (d_tests_derived("cross([x, 1, 0], [0, 1, x])",
                                         none) ==
                             "cross([1, 0, 0], [0, 1, x]) + cross([x, 1, "
                             "0], [0, 0, 1])")                             &&
                        (d_tests_derived("dot([x, 1], [1, x])", real) ==
                             "dot([1, 0], [1, x]) + dot([x, 1], [0, 1])")  &&
                        (d_tests_derived("solve([[2, 0]; [0, 2]], [x, 1])",
                                         none) ==
                             "solve([[2, 0]; [0, 2]], [1, 0])"),
                        "linear algebra's rules: transpose, trace, inv, "
                        "det, cross, dot and solve");

        return;
    }

    // d_tests_derivative_errors
    //   what has no derivative, and the fold's errors of a call.
    void
    d_tests_derivative_errors()
    {
        const m::expr_declarations none;
        const m::expr_declarations real = d_tests_real_x();
        const m::expr_status       no   = m::expr_status::not_differentiable;

        D_TESTS_EXPECT( (d_tests_derived_status("abs(x)", none, no))        &&
                        (d_tests_derived_status("sign(x)", none, no))       &&
                        (d_tests_derived_status("real(x)", none, no))       &&
                        (d_tests_derived_status("conj(x)", none, no))       &&
                        (d_tests_derived_status("floor(x)", none, no))      &&
                        (d_tests_derived_status("max(x, 1)", none, no))     &&
                        (d_tests_derived_status("x mod 3", none, no))       &&
                        (d_tests_derived_status("[x, 2]'", none, no))       &&
                        (d_tests_derived_status("dot([x, 1], [1, x])",
                                                none, no))                  &&
                        (d_tests_derived_status("abs(sqrt(x))", real, no))  &&
                        (d_tests_derived("abs(x)", none) ==
                             "expr_derivative: abs has no complex "
                             "derivative, and its argument is not known "
                             "real: declare its variables real"),
                        "a function of the reals of a variable not "
                        "declared, or not known real: not_differentiable "
                        "(S274)");
        D_TESTS_EXPECT( (d_tests_derived_status("x!", none, no))           &&
                        (d_tests_derived_status("factorial(x)", none,
                                                no))                       &&
                        (d_tests_derived_status("x < 1", none, no))        &&
                        (d_tests_derived_status("all_of(x > 1)", none,
                                                no))                       &&
                        (d_tests_derived_status("norm([x, 1])", none,
                                                no))                       &&
                        (d_tests_derived_status("(x * jm) ^ 2", none,
                                                no))                       &&
                        (d_tests_derived_status("sin(x * jm)", none, no))  &&
                        (d_tests_derived_status("[1, 2][x]", none, no))    &&
                        (d_tests_derived_status("(A * x) ^ 2", real,
                                                no))                       &&
                        (d_tests_derived_status("x ^ 2", m::declare(
                                                    "x", 2, 2), no))       &&
                        (d_tests_derived_status("x", m::declare(
                                                    "x", m::expr_domain::
                                                    quaternion), no)),
                        "factorial, relations, truth values, norm, a power "
                        "or a function of a quaternion, an index of x, "
                        "and by a matrix or a quaternion: "
                        "not_differentiable");
        D_TESTS_EXPECT( (d_tests_derived_status("f(x)", none,
                             m::expr_status::unknown_name))                 &&
                        (d_tests_derived_status("sin(x, 1)", none,
                             m::expr_status::wrong_arity))                  &&
                        (d_tests_derived_status("f(y) + x", none,
                             m::expr_status::unknown_name))                 &&
                        (d_tests_derived("factorial(y) + x", none) ==
                             "1")                                           &&
                        (d_tests_derived("y", none) == "0")                 &&
                        (d_tests_derived("3", none) == "0")                 &&
                        (m::expr_derivative(m::expr_term(), "x").is_err())  &&
                        (m::expr_derivative(m::expr_term(), "x").error()
                             .status == m::expr_status::missing_operand),
                        "the fold's errors of a call anywhere in the term, "
                        "unknown_name and wrong_arity; a part without x, "
                        "0, factorial's among them; a term made by "
                        "default, missing_operand");

        return;
    }

    // d_tests_derivative_entries
    //   the n-th derivative, the gradient, and the handle's diff.
    void
    d_tests_derivative_entries()
    {
        const m::expr_term                 cube  = d_tests_parsed("x ^ 3");
        const m::expr_term                 xy    =
            d_tests_parsed("x ^ 2 * y + y");
        const m::expr_result<std::vector<m::expr_term> > gradient =
            m::expr_gradient(xy, std::vector<std::string>{ "x", "y" });
        const m::expr_result<std::vector<m::expr_term> > failing =
            m::expr_gradient(d_tests_parsed("abs(x) + y"),
                             std::vector<std::string>{ "y", "x" });

        D_TESTS_EXPECT( (m::expr_render(m::expr_derivative(cube, "x", 2)
                                            .value()) == "6 * x")  &&
                        (m::expr_render(m::expr_derivative(cube, "x", 3)
                                            .value()) == "6")      &&
                        (m::expr_render(m::expr_derivative(cube, "x", 4)
                                            .value()) == "0")      &&
                        (d_tests_same(m::expr_derivative(cube, "x", 0)
                                          .value(),
                                      cube))                       &&
                        (m::expr_derivative(d_tests_parsed("abs(x) ^ 3"),
                                            "x", 2, d_tests_real_x())
                             .is_ok()),
                        "the n-th derivative: x ^ 3's second 6 * x, its "
                        "fourth 0, its zeroth the term itself");
        D_TESTS_EXPECT( (gradient.is_ok())                        &&
                        (gradient.value().size() == 2)            &&
                        (m::expr_render(gradient.value()[0]) ==
                             "2 * x * y")                         &&
                        (m::expr_render(gradient.value()[1]) ==
                             "x ^ 2 + 1")                         &&
                        (failing.is_err())                        &&
                        (failing.error().status ==
                             m::expr_status::not_differentiable)  &&
                        (m::expr_gradient(d_tests_parsed("abs(x) + y"),
                                          std::vector<std::string>{ "y",
                                                                    "x" },
                                          d_tests_real_x()).is_ok()),
                        "the gradient: by each name in order; the first "
                        "error a derivative gives; with declarations");
        D_TESTS_EXPECT( (m::parse("x ^ 3").diff("x").str() ==
                             "3 * x ^ 2")                                  &&
                        (m::parse("x ^ 3").diff("x", 2).str() == "6 * x")  &&
                        (m::expr_render(m::parse("abs(x)")
                                            .diff("x", d_tests_real_x())
                                            .term()) == "sign(x)")         &&
                        (m::expr_render(m::parse("abs(x)")
                                            .diff("x", 2, d_tests_real_x())
                                            .term()) == "0")               &&
                        (m::parse("abs(x)").diff("x").ok() == false)       &&
                        (m::parse("abs(x)").diff("x").error().status ==
                             m::expr_status::not_differentiable)           &&
                        (m::parse("1 + (2").diff("x", d_tests_real_x())
                             .str() == "'(' is never closed"),
                        "the handle's diff: a handle of the derivative, "
                        "or of its error, or the error held");

        return;
    }

    // d_tests_derivative_quotients
    //   a quotient's derivative as it is written; and taken again and again,
    // its length, and its value beside two poles.
    void
    d_tests_derivative_quotients()
    {
        static const char* const texts[][2] =
        {
            { "x / (x + 1)",             "1 / (x + 1) ^ 2" },
            { "x / (x ^ 2 + 1)",         "(1 - x ^ 2) / (x ^ 2 + 1) ^ 2" },
            { "(x ^ 2 + 1) / (x ^ 2 - 1)",
              "(-4) * x / (x ^ 2 - 1) ^ 2" },
            { "(a * x + b) / (c * x + 5)",
              "(5 * a - b * c) / (c * x + 5) ^ 2" },
            { "exp(x) / (1 + exp(x))",   "exp(x) / (1 + exp(x)) ^ 2" },
            { "log(x) / x",              "(1 - log(x)) / x ^ 2" },
            { "sin(x) / x",              "cos(x) / x - sin(x) / x ^ 2" },
            { "x / exp(x)",              "(1 - x) / exp(x)" },
            { "x / sqrt(1 + x ^ 2)",
              "1 / (sqrt(1 + x ^ 2) * (1 + x ^ 2))" },
            { "3 / (2 * x + 1) ^ (5/2)", "(-15) / (2 * x + 1) ^ (7/2)" },
            { "1 / cbrt(x)",             "(-1/3) / (cbrt(x) * x)" },
            { "1 / x ^ n",               "-(n / (x ^ n * x))" },
            { "x / (y + 1)",             "1 / (y + 1)" },
            { "[1, x] / x",              "([0, 1] * x - [1, x]) / x ^ 2" }
        };

        // the longest text the sixth derivative may have; that of the rule of
        // the square beneath had 13,020, 19,257, 51,675 and 25,009 characters
        static const struct
        {
            const char* text;
            std::size_t most;
        } sixths[] =
        {
            { "1 / (1 + x ^ 2)",       140 },
            { "sqrt(1 + x ^ 2)",       160 },
            { "exp(x) / (1 + exp(x))", 240 },
            { "log(1 + sqrt(x))",      300 }
        };

        const m::expr_declarations complex_x;
        std::string                wrong;

        for (std::size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); ++i)
        {
            const std::string text = d_tests_derived(texts[i][0], complex_x);

            if (text != texts[i][1])
            {
                wrong += std::string(texts[i][0]) + ": " + text + "; ";
            }
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a quotient's derivative, over one more power: " +
                         wrong).c_str());
        wrong.clear();

        for (std::size_t i = 0; i < sizeof(sixths) / sizeof(sixths[0]); ++i)
        {
            const std::string text =
                m::parse(sixths[i].text).diff("x", 6).str();

            if (text.size() > sixths[i].most)
            {
                wrong += std::string(sixths[i].text) + ": " +
                         std::to_string(text.size()) + "; ";
            }
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a sixth derivative's text, no longer than its "
                         "terms: " + wrong).c_str());

        // 1 / (x - 1001) - 1 / (x - 1000)'s sixth derivative at 1000 + 1/4
        const m::expr_result<double> beside =
            m::parse("1 / ((x - 1000) * (x - 1001))").diff("x", 6)
                .eval<double>(m::at("x", 1000.25));
        const double                 is     =
            720 / std::pow(-0.75, 7) - 720 / std::pow(0.25, 7);

        D_TESTS_EXPECT( (beside.is_ok()) &&
                        (std::fabs(beside.value() / is - 1) < 1e-13),
                        "beside two poles a sixth derivative keeps the "
                        "digits of its value");
        D_TESTS_EXPECT( (d_tests_derived_status(
                             "abs(x) / x",
                             complex_x,
                             m::expr_status::not_differentiable))  &&
                        (d_tests_derived_status(
                             "x / abs(x)",
                             complex_x,
                             m::expr_status::not_differentiable))  &&
                        (d_tests_derived_status(
                             "1 / f(x)",
                             complex_x,
                             m::expr_status::unknown_name)),
                        "a quotient's error: the one above, or beneath");

        return;
    }

    // d_tests_sympy_row
    //   struct: a reference of SymPy's: the term's text; whether x and y
    // are declared real; x, (xp / xq) + (yp / yq) im; and the derivative's
    // value there, its real and imaginary parts.
    struct d_tests_sympy_row
    {
        const char* text;
        bool        real;
        long        xp;
        long        xq;
        long        yp;
        long        yq;
        long double re;
        long double im;
    };

    // d_tests_sympy_table
    //   the references, as sympy_refs_c95.py made them (y is 17/10).
    const d_tests_sympy_row d_tests_sympy_table[] =
    {
        { "x ^ 3 - 2 * x", false, 7, 10, 0, 1,
          -0.530000000000000000000L, 0L },
        { "x ^ 3 - 2 * x", false, 23, 10, 0, 1,
          13.8700000000000000000L, 0L },
        { "x ^ 3 - 2 * x", false, 3, 5, 4, 5,
          -2.84000000000000000000L, 2.88000000000000000000L },
        { "x ^ 3 - 2 * x", false, -13, 10, 2, 5,
          2.59000000000000000000L, -3.12000000000000000000L },
        { "x ^ 2 * sin(x)", false, 7, 10, 0, 1,
          1.27667743390216680401L, 0L },
        { "x ^ 2 * sin(x)", false, 23, 10, 0, 1,
          -0.0943561765573571666787L, 0L },
        { "x ^ 2 * sin(x)", false, 3, 5, 4, 5,
          -0.0942389939425121232206L, 3.28794756445019127343L },
        { "x ^ 2 * sin(x)", false, -13, 10, 2, 5,
          3.47452640658522883271L, -0.814221753268387113758L },
        { "sqrt(x)", false, 7, 10, 0, 1,
          0.597614304667196819984L, 0L },
        { "sqrt(x)", false, 23, 10, 0, 1,
          0.329690236697893502359L, 0L },
        { "sqrt(x)", false, 3, 5, 4, 5,
          0.447213595499957939282L, -0.223606797749978969641L },
        { "sqrt(x)", false, -13, 10, 2, 5,
          0.0637494307730518540484L, -0.423957150664502657808L },
        { "cbrt(x)", false, 7, 10, 0, 1,
          0.422811429401238432585L, 0L },
        { "cbrt(x)", false, 23, 10, 0, 1,
          0.191305235042885854738L, 0L },
        { "sin(x)", false, 7, 10, 0, 1,
          0.764842187284488426256L, 0L },
        { "sin(x)", false, 23, 10, 0, 1,
          -0.666276021279824193318L, 0L },
        { "sin(x)", false, 3, 5, 4, 5,
          1.10383269381020149209L, -0.501462358419346668330L },
        { "sin(x)", false, -13, 10, 2, 5,
          0.289185593125191056318L, 0.395783765706452559858L },
        { "cos(x)", false, 7, 10, 0, 1,
          -0.644217687237691053673L, 0L },
        { "cos(x)", false, 23, 10, 0, 1,
          -0.745705212176720177385L, 0L },
        { "cos(x)", false, 3, 5, 4, 5,
          -0.755172576086523757445L, -0.732985496913785634978L },
        { "cos(x)", false, -13, 10, 2, 5,
          1.04167613291332241710L, -0.109875766007078037726L },
        { "tan(x)", false, 7, 10, 0, 1,
          1.70944971586311727656L, 0L },
        { "tan(x)", false, 23, 10, 0, 1,
          2.25263917584377836222L, 0L },
        { "tan(x)", false, 3, 5, 4, 5,
          0.447544574724891305343L, 0.512376781138763895237L },
        { "tan(x)", false, -13, 10, 2, 5,
          -1.26476725575327441104L, -3.96510173286020542647L },
        { "asin(x)", false, 3, 10, 0, 1,
          1.04828483672191829577L, 0L },
        { "asin(x)", false, 7, 10, 0, 1,
          1.40028008402800980353L, 0L },
        { "asin(x)", false, 3, 5, 4, 5,
          0.750000000000000000000L, 0.250000000000000000000L },
        { "acos(x)", false, 3, 10, 0, 1,
          -1.04828483672191829577L, 0L },
        { "acos(x)", false, 7, 10, 0, 1,
          -1.40028008402800980353L, 0L },
        { "acos(x)", false, 3, 5, 4, 5,
          -0.750000000000000000000L, -0.250000000000000000000L },
        { "atan(x)", false, 7, 10, 0, 1,
          0.671140939597315436242L, 0L },
        { "atan(x)", false, 23, 10, 0, 1,
          0.158982511923688394277L, 0L },
        { "atan(x)", false, 3, 5, 4, 5,
          0.500000000000000000000L, -0.666666666666666666667L },
        { "atan(x)", false, -13, 10, 2, 5,
          0.338122285332442365520L, 0.138990978950885399265L },
        { "sinh(x)", false, 7, 10, 0, 1,
          1.25516900563094301816L, 0L },
        { "sinh(x)", false, 23, 10, 0, 1,
          5.03722064926876223684L, 0L },
        { "sinh(x)", false, 3, 5, 4, 5,
          0.825921571247089628056L, 0.456707324947040547044L },
        { "sinh(x)", false, -13, 10, 2, 5,
          1.81533222007907556038L, -0.661381273336615991362L },
        { "cosh(x)", false, 7, 10, 0, 1,
          0.758583701839533503460L, 0L },
        { "cosh(x)", false, 23, 10, 0, 1,
          4.93696180554595850311L, 0L },
        { "cosh(x)", false, 3, 5, 4, 5,
          0.443560822212586434970L, 0.850400694855622779623L },
        { "cosh(x)", false, -13, 10, 2, 5,
          -1.56431381588977935955L, 0.767510152406325400792L },
        { "tanh(x)", false, 7, 10, 0, 1,
          0.634739589982458587367L, 0L },
        { "tanh(x)", false, 23, 10, 0, 1,
          0.0394110540260248049310L, 0L },
        { "tanh(x)", false, 3, 5, 4, 5,
          0.596883040016348827668L, -0.950859939935444018847L },
        { "tanh(x)", false, -13, 10, 2, 5,
          0.205107048203902993033L, 0.172327850924161987610L },
        { "asinh(x)", false, 7, 10, 0, 1,
          0.819231920519040466570L, 0L },
        { "asinh(x)", false, 23, 10, 0, 1,
          0.398726111414449999620L, 0L },
        { "asinh(x)", false, 3, 5, 4, 5,
          0.816496580927726032732L, -0.408248290463863016366L },
        { "asinh(x)", false, -13, 10, 2, 5,
          0.593168361597277930951L, 0.117159804828945915093L },
        { "acosh(x)", false, 23, 10, 0, 1,
          0.482804549585267578838L, 0L },
        { "acosh(x)", false, 8, 5, 0, 1,
          0.800640769025435667416L, 0L },
        { "acosh(x)", false, 3, 5, 4, 5,
          0.250000000000000000000L, -0.750000000000000000000L },
        { "atanh(x)", false, 3, 10, 0, 1,
          1.09890109890109890110L, 0L },
        { "atanh(x)", false, 7, 10, 0, 1,
          1.96078431372549019608L, 0L },
        { "atanh(x)", false, 3, 5, 4, 5,
          0.500000000000000000000L, 0.375000000000000000000L },
        { "exp(x)", false, 7, 10, 0, 1,
          2.01375270747047652162L, 0L },
        { "exp(x)", false, 23, 10, 0, 1,
          9.97418245481472073996L, 0L },
        { "exp(x)", false, 3, 5, 4, 5,
          1.26948239345967606303L, 1.30710801980266332667L },
        { "exp(x)", false, -13, 10, 2, 5,
          0.251018404189296200828L, 0.106128879069709409430L },
        { "exp2(x)", false, 7, 10, 0, 1,
          1.12602091687476769463L, 0L },
        { "exp2(x)", false, 23, 10, 0, 1,
          3.41345711588862651762L, 0L },
        { "exp2(x)", false, 3, 5, 4, 5,
          0.893184745756104709564L, 0.553183679649909476906L },
        { "exp2(x)", false, -13, 10, 2, 5,
          0.270754362360803688737L, 0.0770536783032639650404L },
        { "log(x)", false, 7, 10, 0, 1,
          1.42857142857142857143L, 0L },
        { "log(x)", false, 23, 10, 0, 1,
          0.434782608695652173913L, 0L },
        { "log(x)", false, 3, 5, 4, 5,
          0.600000000000000000000L, -0.800000000000000000000L },
        { "log(x)", false, -13, 10, 2, 5,
          -0.702702702702702702703L, -0.216216216216216216216L },
        { "log2(x)", false, 7, 10, 0, 1,
          2.06099291555566201051L, 0L },
        { "log2(x)", false, 23, 10, 0, 1,
          0.627258713429984090157L, 0L },
        { "log2(x)", false, 3, 5, 4, 5,
          0.865617024533378044416L, -1.15415603271117072589L },
        { "log2(x)", false, -13, 10, 2, 5,
          -1.01378570440846077274L, -0.311934062894911006997L },
        { "log10(x)", false, 7, 10, 0, 1,
          0.620420688433216896645L, 0L },
        { "log10(x)", false, 23, 10, 0, 1,
          0.188823687784022533761L, 0L },
        { "log10(x)", false, 3, 5, 4, 5,
          0.260576689141951096591L, -0.347435585522601462121L },
        { "log10(x)", false, -13, 10, 2, 5,
          -0.305179906202285068079L, -0.0939015096007030978705L },
        { "log1p(x)", false, 7, 10, 0, 1,
          0.588235294117647058824L, 0L },
        { "log1p(x)", false, 23, 10, 0, 1,
          0.303030303030303030303L, 0L },
        { "log1p(x)", false, 3, 5, 4, 5,
          0.500000000000000000000L, -0.250000000000000000000L },
        { "log1p(x)", false, -13, 10, 2, 5,
          -1.20000000000000000000L, -1.60000000000000000000L },
        { "expm1(x)", false, 7, 10, 0, 1,
          2.01375270747047652162L, 0L },
        { "expm1(x)", false, 23, 10, 0, 1,
          9.97418245481472073996L, 0L },
        { "expm1(x)", false, 3, 5, 4, 5,
          1.26948239345967606303L, 1.30710801980266332667L },
        { "expm1(x)", false, -13, 10, 2, 5,
          0.251018404189296200828L, 0.106128879069709409430L },
        { "pow(x, 3)", false, 7, 10, 0, 1,
          1.47000000000000000000L, 0L },
        { "pow(x, 3)", false, 23, 10, 0, 1,
          15.8700000000000000000L, 0L },
        { "pow(x, 3)", false, 3, 5, 4, 5,
          -0.840000000000000000000L, 2.88000000000000000000L },
        { "pow(x, 3)", false, -13, 10, 2, 5,
          4.59000000000000000000L, -3.12000000000000000000L },
        { "pow(2, x)", false, 7, 10, 0, 1,
          1.12602091687476769463L, 0L },
        { "pow(2, x)", false, 23, 10, 0, 1,
          3.41345711588862651762L, 0L },
        { "pow(2, x)", false, 3, 5, 4, 5,
          0.893184745756104709564L, 0.553183679649909476906L },
        { "pow(2, x)", false, -13, 10, 2, 5,
          0.270754362360803688737L, 0.0770536783032639650404L },
        { "x ^ x", false, 7, 10, 0, 1,
          0.501186188693578675401L, 0L },
        { "x ^ x", false, 23, 10, 0, 1,
          12.4484407245222643576L, 0L },
        { "x ^ x", false, 3, 5, 4, 5,
          0.171187364557668778676L, 0.626514896267663230551L },
        { "x ^ x", false, -13, 10, 2, 5,
          -0.510972831044432957282L, -0.437716282052772572956L },
        { "2 ^ x", false, 7, 10, 0, 1,
          1.12602091687476769463L, 0L },
        { "2 ^ x", false, 23, 10, 0, 1,
          3.41345711588862651762L, 0L },
        { "2 ^ x", false, 3, 5, 4, 5,
          0.893184745756104709564L, 0.553183679649909476906L },
        { "2 ^ x", false, -13, 10, 2, 5,
          0.270754362360803688737L, 0.0770536783032639650404L },
        { "e ^ (2 * x)", false, 7, 10, 0, 1,
          8.11039993368934917445L, 0L },
        { "e ^ (2 * x)", false, 23, 10, 0, 1,
          198.968631283867617471L, 0L },
        { "e ^ (2 * x)", false, 3, 5, 4, 5,
          -0.193891656256663834260L, 6.63740246995769078481L },
        { "e ^ (2 * x)", false, -13, 10, 2, 5,
          0.103493800538295745009L, 0.106561207449909017220L },
        { "x ^ (1/2)", false, 7, 10, 0, 1,
          0.597614304667196819984L, 0L },
        { "x ^ (1/2)", false, 23, 10, 0, 1,
          0.329690236697893502359L, 0L },
        { "x ^ (1/2)", false, 3, 5, 4, 5,
          0.447213595499957939282L, -0.223606797749978969641L },
        { "x ^ (1/2)", false, -13, 10, 2, 5,
          0.0637494307730518540484L, -0.423957150664502657808L },
        { "1 / x", false, 7, 10, 0, 1,
          -2.04081632653061224490L, 0L },
        { "1 / x", false, 23, 10, 0, 1,
          -0.189035916824196597353L, 0L },
        { "1 / x", false, 3, 5, 4, 5,
          0.280000000000000000000L, 0.960000000000000000000L },
        { "1 / x", false, -13, 10, 2, 5,
          -0.447041636230825420015L, -0.303871439006574141709L },
        { "x / (1 + x ^ 2)", false, 7, 10, 0, 1,
          0.229719382009819377506L, 0L },
        { "x / (1 + x ^ 2)", false, 23, 10, 0, 1,
          -0.108431633728556949356L, 0L },
        { "x / (1 + x ^ 2)", false, 3, 5, 4, 5,
          -0.888888888888888888889L, -0.666666666666666666667L },
        { "x / (1 + x ^ 2)", false, -13, 10, 2, 5,
          -0.148105910115026162505L, 0.0489928108229816559387L },
        { "(x + 1) / (x - 2)", false, 7, 10, 0, 1,
          -1.77514792899408284024L, 0L },
        { "(x + 1) / (x - 2)", false, 23, 10, 0, 1,
          -33.3333333333333333333L, 0L },
        { "(x + 1) / (x - 2)", false, 3, 5, 4, 5,
          -0.585798816568047337278L, -0.994082840236686390533L },
        { "(x + 1) / (x - 2)", false, -13, 10, 2, 5,
          -0.263630965786941299318L, -0.0648635367826211584529L },
        { "sin(x) * cos(x)", false, 7, 10, 0, 1,
          0.169967142900240938617L, 0L },
        { "sin(x) * cos(x)", false, 23, 10, 0, 1,
          -0.112152526935054517430L, 0L },
        { "sin(x) * cos(x)", false, 3, 5, 4, 5,
          0.933964238025585474044L, -2.21412218375377682889L },
        { "sin(x) * cos(x)", false, -13, 10, 2, 5,
          -1.14603296385122316927L, 0.457819852140568540606L },
        { "exp(sin(x))", false, 7, 10, 0, 1,
          1.45663929503607469644L, 0L },
        { "exp(sin(x))", false, 23, 10, 0, 1,
          -1.40446151256403903644L, 0L },
        { "exp(sin(x))", false, 3, 5, 4, 5,
          2.45966822795270434232L, 0.778602022480997585334L },
        { "exp(sin(x))", false, -13, 10, 2, 5,
          0.0861133746451084885187L, 0.150004659624618421977L },
        { "log(cos(x))", false, 3, 10, 0, 1,
          -0.309336249609623233035L, 0L },
        { "log(cos(x))", false, 7, 10, 0, 1,
          -0.842288380463079448128L, 0L },
        { "log(cos(x))", false, 3, 5, 4, 5,
          -0.317039267826582907164L, -0.808065172259715981347L },
        { "sqrt(1 + x ^ 2)", false, 7, 10, 0, 1,
          0.573462344363328326599L, 0L },
        { "sqrt(1 + x ^ 2)", false, 23, 10, 0, 1,
          0.917070056253234999126L, 0L },
        { "sqrt(1 + x ^ 2)", false, 3, 5, 4, 5,
          0.816496580927726032732L, 0.408248290463863016366L },
        { "sqrt(1 + x ^ 2)", false, -13, 10, 2, 5,
          -0.817982792008039676274L, 0.0849595983612814827592L },
        { "atan(1 / x)", false, 7, 10, 0, 1,
          -0.671140939597315436242L, 0L },
        { "atan(1 / x)", false, 23, 10, 0, 1,
          -0.158982511923688394277L, 0L },
        { "atan(1 / x)", false, 3, 5, 4, 5,
          -0.500000000000000000000L, 0.666666666666666666667L },
        { "atan(1 / x)", false, -13, 10, 2, 5,
          -0.338122285332442365520L, -0.138990978950885399265L },
        { "tanh(x ^ 2)", false, 7, 10, 0, 1,
          1.11116240519396394658L, 0L },
        { "tanh(x ^ 2)", false, 23, 10, 0, 1,
          0.000467692198735744884960L, 0L },
        { "tanh(x ^ 2)", false, 3, 5, 4, 5,
          -0.487100109929157488977L, 4.86090614343007587372L },
        { "tanh(x ^ 2)", false, -13, 10, 2, 5,
          0.0675392976160123868306L, -0.529111414638126847766L },
        { "x * exp(-x)", false, 7, 10, 0, 1,
          0.148975591137422854411L, 0L },
        { "x * exp(-x)", false, 23, 10, 0, 1,
          -0.130336496839644853849L, 0L },
        { "x * exp(-x)", false, 3, 5, 4, 5,
          -0.162010396313064508829L, -0.463365947191035447501L },
        { "x * exp(-x)", false, -13, 10, 2, 5,
          7.20162931243118975896L, -4.63830869359630716992L },
        { "complex(x, 2 * x)", false, 7, 10, 0, 1,
          1.00000000000000000000L, 2.00000000000000000000L },
        { "complex(x, 2 * x)", false, 23, 10, 0, 1,
          1.00000000000000000000L, 2.00000000000000000000L },
        { "complex(x, 2 * x)", false, 3, 5, 4, 5,
          1.00000000000000000000L, 2.00000000000000000000L },
        { "complex(x, 2 * x)", false, -13, 10, 2, 5,
          1.00000000000000000000L, 2.00000000000000000000L },
        { "x * y ^ 2 + y", false, 7, 10, 0, 1,
          2.89000000000000000000L, 0L },
        { "x * y ^ 2 + y", false, 23, 10, 0, 1,
          2.89000000000000000000L, 0L },
        { "x * y ^ 2 + y", false, 3, 5, 4, 5,
          2.89000000000000000000L, 0L },
        { "x * y ^ 2 + y", false, -13, 10, 2, 5,
          2.89000000000000000000L, 0L },
        { "sin(x * y)", false, 7, 10, 0, 1,
          0.631821782842905994712L, 0L },
        { "sin(x * y)", false, 23, 10, 0, 1,
          -1.22233138356855809031L, 0L },
        { "sin(x * y)", false, 3, 5, 4, 5,
          1.84744306153359661807L, -2.63608363147871690860L },
        { "sin(x * y)", false, -13, 10, 2, 5,
          -1.25779200932220318710L, 1.00094386398703077581L },
        { "x ^ y", false, 7, 10, 0, 1,
          1.32439505153976345979L, 0L },
        { "x ^ y", false, 23, 10, 0, 1,
          3.04549861680225344080L, 0L },
        { "x ^ y", false, 3, 5, 4, 5,
          1.35426100827283537559L, 1.02760747441415747732L },
        { "x ^ y", false, -13, 10, 2, 5,
          -0.858519628702460313627L, 1.92572527189068259008L },
        { "abs(x)", true, 7, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "abs(x)", true, 23, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "abs(x)", true, -7, 5, 0, 1,
          -1.00000000000000000000L, 0L },
        { "abs(x - 1)", true, 7, 10, 0, 1,
          -1.00000000000000000000L, 0L },
        { "abs(x - 1)", true, 23, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "abs(x - 1)", true, -7, 5, 0, 1,
          -1.00000000000000000000L, 0L },
        { "abs(sin(x))", true, 7, 10, 0, 1,
          0.764842187284488426256L, 0L },
        { "abs(sin(x))", true, 23, 10, 0, 1,
          -0.666276021279824193318L, 0L },
        { "abs(sin(x))", true, -7, 5, 0, 1,
          -0.169967142900240938617L, 0L },
        { "x * abs(x)", true, 7, 10, 0, 1,
          1.40000000000000000000L, 0L },
        { "x * abs(x)", true, 23, 10, 0, 1,
          4.60000000000000000000L, 0L },
        { "x * abs(x)", true, -7, 5, 0, 1,
          2.80000000000000000000L, 0L },
        { "floor(x) * x", true, 7, 10, 0, 1,
          0L, 0L },
        { "floor(x) * x", true, 23, 10, 0, 1,
          2.00000000000000000000L, 0L },
        { "floor(x) * x", true, -7, 5, 0, 1,
          -2.00000000000000000000L, 0L },
        { "real(x) ^ 2", true, 7, 10, 0, 1,
          1.40000000000000000000L, 0L },
        { "real(x) ^ 2", true, 23, 10, 0, 1,
          4.60000000000000000000L, 0L },
        { "real(x) ^ 2", true, -7, 5, 0, 1,
          -2.80000000000000000000L, 0L },
        { "conj(x) * x", true, 7, 10, 0, 1,
          1.40000000000000000000L, 0L },
        { "conj(x) * x", true, 23, 10, 0, 1,
          4.60000000000000000000L, 0L },
        { "conj(x) * x", true, -7, 5, 0, 1,
          -2.80000000000000000000L, 0L },
        { "atan2(x, 2)", true, 7, 10, 0, 1,
          0.445434298440979955457L, 0L },
        { "atan2(x, 2)", true, 23, 10, 0, 1,
          0.215285252960172228202L, 0L },
        { "atan2(x, 2)", true, -7, 5, 0, 1,
          0.335570469798657718121L, 0L },
        { "atan2(1, x)", true, 7, 10, 0, 1,
          -0.671140939597315436242L, 0L },
        { "atan2(1, x)", true, 23, 10, 0, 1,
          -0.158982511923688394277L, 0L },
        { "atan2(1, x)", true, -7, 5, 0, 1,
          -0.337837837837837837838L, 0L },
        { "hypot(x, 2)", true, 7, 10, 0, 1,
          0.330350424728106092209L, 0L },
        { "hypot(x, 2)", true, 23, 10, 0, 1,
          0.754605522163504673882L, 0L },
        { "hypot(x, 2)", true, -7, 5, 0, 1,
          -0.573462344363328326599L, 0L },
        { "hypot(y, x)", true, 7, 10, 0, 1,
          0.380749805254294820831L, 0L },
        { "hypot(y, x)", true, 23, 10, 0, 1,
          0.804176141466325449243L, 0L },
        { "hypot(y, x)", true, -7, 5, 0, 1,
          -0.635707252861099725842L, 0L },
        { "max(x, 1)", true, 7, 10, 0, 1,
          0L, 0L },
        { "max(x, 1)", true, 23, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "max(x, 1)", true, -7, 5, 0, 1,
          0L, 0L },
        { "min(x ^ 2, 1)", true, 7, 10, 0, 1,
          1.40000000000000000000L, 0L },
        { "min(x ^ 2, 1)", true, 23, 10, 0, 1,
          0L, 0L },
        { "min(x ^ 2, 1)", true, -7, 5, 0, 1,
          0L, 0L },
        { "max(x, y, 2 * x)", true, 7, 10, 0, 1,
          0L, 0L },
        { "max(x, y, 2 * x)", true, 23, 10, 0, 1,
          2.00000000000000000000L, 0L },
        { "max(x, y, 2 * x)", true, -7, 5, 0, 1,
          0L, 0L },
        { "x mod 2", true, 7, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "x mod 2", true, 23, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "x mod 2", true, -7, 5, 0, 1,
          1.00000000000000000000L, 0L },
        { "piecewise(when(x > 1, x ^ 2), otherwise(x))", true, 7, 10, 0, 1,
          1.00000000000000000000L, 0L },
        { "piecewise(when(x > 1, x ^ 2), otherwise(x))", true, 23, 10, 0, 1,
          4.60000000000000000000L, 0L },
        { "piecewise(when(x > 1, x ^ 2), otherwise(x))", true, -7, 5, 0, 1,
          1.00000000000000000000L, 0L },
        { "abs(x) * y", true, 7, 10, 0, 1,
          1.70000000000000000000L, 0L },
        { "abs(x) * y", true, 23, 10, 0, 1,
          1.70000000000000000000L, 0L },
        { "abs(x) * y", true, -7, 5, 0, 1,
          -1.70000000000000000000L, 0L },
    };

    // d_tests_at_reference
    //   the bindings of _row: x its point, exact, and y 17/10.
    m::expr_bindings
    d_tests_at_reference(
        const d_tests_sympy_row& _row
    )
    {
        const m::expr_result<m::value> x =
            m::expr_evaluate(d_tests_parsed("u + v * im"),
                             m::at("u", m::value::ratio(_row.xp, _row.xq))
                                 .at("v", m::value::ratio(_row.yp,
                                                          _row.yq)),
                             m::expr_context());

        return m::at("x", x.value()).at("y", m::value::ratio(17, 10));
    }

    // d_tests_near_complex
    //   whether _value is the complex number _re + _im im, within _within
    // of it relatively, by magnitude, where it is above 1.
    bool
    d_tests_near_complex(
        const m::value& _value,
        long double     _re,
        long double     _im,
        long double     _within
    )
    {
        const m::expr_result<m::value> apart =
            m::expr_evaluate(d_tests_parsed("abs(w - (a + b * im))"),
                             m::at("w", _value).at("a", _re).at("b", _im),
                             m::expr_context());
        long double                    distance = 0.0L;

        return ( (apart.is_ok())               &&
                 (apart.value().to(distance))  &&
                 (distance <= _within *
                                  std::fmax(1.0L,
                                            std::hypot(_re, _im))) );
    }

    // d_tests_derivative_sympy
    //   at each of SymPy's references, the derivative's value SymPy's,
    // within 1e-12 relatively.
    void
    d_tests_derivative_sympy()
    {
        const std::size_t rows   = sizeof(d_tests_sympy_table) /
                                   sizeof(d_tests_sympy_table[0]);
        std::size_t       agreed = 0;

        // each row
        for (std::size_t i = 0; i < rows; ++i)
        {
            const d_tests_sympy_row&           row = d_tests_sympy_table[i];
            const m::expr_result<m::expr_term> derivative =
                m::expr_derivative(d_tests_parsed(row.text),
                                   "x",
                                   ( (row.real)
                                         ? d_tests_real_x()
                                         : m::expr_declarations() ));

            if (derivative.is_err())
            {
                continue;
            }

            const m::expr_result<m::value> at =
                m::expr_evaluate(derivative.value(),
                                 d_tests_at_reference(row),
                                 m::expr_context());

            agreed += ( ( (at.is_ok()) &&
                          (d_tests_near_complex(at.value(),
                                        row.re,
                                        row.im,
                                        1e-12L)) ) ? 1 : 0 );
        }

        D_TESTS_EXPECT( (rows == 216) &&
                        (agreed == rows),
                        "216 references of SymPy's, 60 terms at real and "
                        "complex points: each derivative's value SymPy's");

        return;
    }

    // d_tests_quotient
    //   the difference quotient of _term by x at _x, steps of _step: the
    // value of (f(x + h) - f(x - h)) / (2 h), as a value, where both folds
    // answer; _bindings give the other names.
    bool
    d_tests_quotient(
        const m::expr_term&     _term,
        const m::value&         _x,
        long double             _step,
        const m::expr_bindings& _bindings,
        m::value&               _out
    )
    {
        m::expr_bindings above = _bindings;
        m::expr_bindings below = _bindings;
        const m::expr_result<m::value> x_above =
            m::expr_evaluate(d_tests_parsed("w + h"),
                             m::at("w", _x).at("h", _step),
                             m::expr_context());
        const m::expr_result<m::value> x_below =
            m::expr_evaluate(d_tests_parsed("w - h"),
                             m::at("w", _x).at("h", _step),
                             m::expr_context());

        above.at("x", x_above.value());
        below.at("x", x_below.value());

        const m::expr_result<m::value> f_above =
            m::expr_evaluate(_term, above, m::expr_context());
        const m::expr_result<m::value> f_below =
            m::expr_evaluate(_term, below, m::expr_context());

        if ( (f_above.is_err()) ||
             (f_below.is_err()) )
        {
            return false;
        }

        const m::expr_result<m::value> quotient =
            m::expr_evaluate(d_tests_parsed("(p - q) / (2 * h)"),
                             m::at("p", f_above.value())
                                 .at("q", f_below.value())
                                 .at("h", _step),
                             m::expr_context());

        _out = ( (quotient.is_ok()) ? quotient.value()
                                    : m::value() );

        return quotient.is_ok();
    }

    // d_tests_close
    //   whether _a and _b are within _within of each other relatively, by
    // the magnitude of their difference, where the larger is above 1.
    bool
    d_tests_close(
        const m::value& _a,
        const m::value& _b,
        long double     _within
    )
    {
        long double size_a = 0.0L;
        long double size_b = 0.0L;
        long double apart  = 0.0L;
        const m::expr_result<m::value> difference =
            m::expr_evaluate(d_tests_parsed("p - q"),
                             m::at("p", _a).at("q", _b),
                             m::expr_context());

        return ( (difference.is_ok())                            &&
                 (d_tests_magnitude(_a, size_a))                 &&
                 (d_tests_magnitude(_b, size_b))                 &&
                 (d_tests_magnitude(difference.value(), apart))  &&
                 (apart <= _within * std::fmax(1.0L,
                                               std::fmax(size_a, size_b))) );
    }

    // d_tests_holomorphic
    //   the alphabet of the random derivatives at complex bindings: x and
    // y, the arithmetic, pi and e, and functions with complex derivatives.
    d_tests_alphabet
    d_tests_holomorphic()
    {
        static const char* const     literals[]  = { "1", "2", "3", "0.5" };
        static const char* const     names[]     = { "x", "y" };
        static const m::expr_op_kind kinds[]     = {
            m::expr_op_kind::add, m::expr_op_kind::sub, m::expr_op_kind::mul,
            m::expr_op_kind::div, m::expr_op_kind::pow, m::expr_op_kind::neg };
        static const char* const     constants[] = { "pi", "e" };
        static const char* const     functions[] = { "sqrt", "sin", "cos",
                                                     "tan", "exp", "log",
                                                     "atan", "sinh", "cosh",
                                                     "tanh", "asinh",
                                                     "log1p", "expm1",
                                                     "exp2" };
        const d_tests_alphabet       alphabet    = { literals, 4,
                                                     names, 2,
                                                     kinds, 6,
                                                     constants, 2,
                                                     functions, 14 };

        return alphabet;
    }

    // d_tests_of_reals
    //   the alphabet of the random derivatives of declared variables at
    // real bindings: x and y real, and the functions of the reals among
    // others.
    d_tests_alphabet
    d_tests_of_reals()
    {
        static const char* const     literals[]  = { "1", "2", "3", "0.5" };
        static const char* const     names[]     = { "x", "y" };
        static const m::expr_op_kind kinds[]     = {
            m::expr_op_kind::add, m::expr_op_kind::sub, m::expr_op_kind::mul,
            m::expr_op_kind::div, m::expr_op_kind::pow, m::expr_op_kind::neg,
            m::expr_op_kind::mod };
        static const char* const     constants[] = { "pi" };
        static const char* const     functions[] = { "abs", "sign", "floor",
                                                     "round", "max", "min",
                                                     "atan2", "hypot",
                                                     "sin", "exp", "real",
                                                     "conj", "fmod" };
        const d_tests_alphabet       alphabet    = { literals, 4,
                                                     names, 2,
                                                     kinds, 7,
                                                     constants, 1,
                                                     functions, 13 };

        return alphabet;
    }

    // d_tests_random_derivatives
    //   the derivatives of 2,000 random terms of _alphabet by x, with
    // _declared: each a fixed point of simplification; where the fold of
    // a call refuses the term, the same error; and at three random
    // bindings, complex where _complex is, where every part of the term
    // and of its derivative is finite and the difference quotients of
    // steps 1e-5 and 1e-6 agree within 1e-6, the derivative's value the
    // quotient's within 1e-6. _counts takes those derived, those
    // compared, those agreeing, those unsettled, those refused, and those
    // that held: a fixed point, or refused as the fold or as
    // not_differentiable.
    void
    d_tests_random_derivatives(
        const d_tests_alphabet&     _alphabet,
        const m::expr_declarations& _declared,
        bool                        _complex,
        unsigned                    _seed,
        std::size_t                 (&_counts)[6]
    )
    {
        d_tests_rng rng(_seed);

        // 2,000 terms, up to four operators deep
        for (unsigned i = 0; i < 2000; ++i)
        {
            const m::expr_term                 term       =
                d_tests_random_term(rng,
                                    _alphabet,
                                    1 + (i % 4));
            const m::expr_result<m::expr_term> derivative =
                m::expr_derivative(term, "x", _declared);

            if (derivative.is_err())
            {
                const m::expr_status status = derivative.error().status;

                ++_counts[4];

                if ( (status == m::expr_status::unknown_name) ||
                     (status == m::expr_status::wrong_arity) )
                {
                    const m::expr_result<m::value> folded =
                        m::expr_evaluate(term,
                                         m::at("x", 1).at("y", 2),
                                         m::expr_context());

                    _counts[5] += ( ( (folded.is_err()) &&
                                      (folded.error().status == status) )
                                        ? 1 : 0 );
                }
                else
                {
                    _counts[5] += ( (status ==
                                     m::expr_status::not_differentiable)
                                        ? 1 : 0 );
                }

                continue;
            }

            ++_counts[0];
            _counts[5] += ( (d_tests_same(m::expr_simplify(
                                              derivative.value(),
                                              _declared),
                                          derivative.value())) ? 1 : 0 );

            // three bindings
            for (unsigned j = 0; j < 3; ++j)
            {
                const long double re = -2.0L + 0.25L * rng.below(17) +
                                       0.0137L;
                const long double im = ( (_complex)
                                             ? -1.0L + 0.25L * rng.below(9) +
                                                   0.0113L
                                             : 0.0L );
                const m::value    x  =
                    m::expr_evaluate(d_tests_parsed("u + v * im"),
                                     m::at("u", re).at("v", im),
                                     m::expr_context()).value();
                const m::expr_bindings at =
                    m::at("x", x).at("y", 0.5L + 0.25L * rng.below(7));
                m::value               coarse;
                m::value               fine;

                if ( (!d_tests_complex_finite(term, at))                ||
                     (!d_tests_complex_finite(derivative.value(), at))  ||
                     (!d_tests_quotient(term, x, 1e-5L, at, coarse))    ||
                     (!d_tests_quotient(term, x, 1e-6L, at, fine)) )
                {
                    continue;
                }

                if (!d_tests_close(coarse, fine, 1e-6L))
                {
                    ++_counts[3];

                    continue;
                }

                ++_counts[1];
                _counts[2] += ( (d_tests_close(
                                     m::expr_evaluate(derivative.value(),
                                                      at,
                                                      m::expr_context())
                                         .value(),
                                     fine,
                                     1e-6L)) ? 1 : 0 );
            }
        }

        return;
    }

    // d_tests_derivative_forms
    //   the three ways a quotient's derivative is written
    // (derivative_options.hpp): the option's values and its default, the
    // knob's; each of four quotients' first two derivatives each way; and the
    // fourth of four more, each way with the same value, and as one fraction
    // the shortest.
    void
    d_tests_derivative_forms()
    {
        typedef m::expr_derivative_form form;

        static const struct
        {
            const char* term;
            unsigned    order;
            const char* want[3];
        } cases[] =
            { { "1 / (1 + x ^ 2)", 2,
                { "(-2) / (1 + x ^ 2) ^ 2 + 8 * x ^ 2 / (1 + x ^ 2) ^ 3",
                  "((-2) * (1 + x ^ 2) ^ 2 - (-8) * x ^ 2 * (1 + x ^ 2)) / "
                  "(1 + x ^ 2) ^ 4",
                  "(6 * x ^ 2 - 2) / (x ^ 2 + 1) ^ 3" } },
              { "exp(x) / x", 1,
                { "exp(x) / x - exp(x) / x ^ 2",
                  "(exp(x) * x - exp(x)) / x ^ 2",
                  "(x - 1) * exp(x) / x ^ 2" } },
              { "sin(x) / x", 1,
                { "cos(x) / x - sin(x) / x ^ 2",
                  "(cos(x) * x - sin(x)) / x ^ 2",
                  "(x * cos(x) - sin(x)) / x ^ 2" } },
              { "x / (x + a)", 2,
                { "(-2) * a / (x + a) ^ 3", "(-2) * a / (x + a) ^ 3",
                  "(-2) * a / (x + a) ^ 3" } } };
        static const char* const more[]  =
            { "1 / (1 + x ^ 2)", "exp(x) / (1 + exp(x))",
              "x / sqrt(1 - x ^ 2)", "1 / (x * (x + a))" };
        const m::expr_declarations       none;
        const m::expr_derivative_options options;
        m::expr_derivative_options       by[3];
        std::string                      wrong;
        std::string                      other;

        for (int k = 0; k < 3; ++k)
        {
            by[k].form = static_cast<form>(k + 1);
        }

        D_TESTS_EXPECT( (static_cast<int>(options.form) ==
                             D_CFG_MATH_EXPR_DERIVATIVE_FORM)    &&
                        (static_cast<int>(form::powers) ==
                             D_CFG_MATH_EXPR_DERIVATIVE_POWERS)  &&
                        (static_cast<int>(form::square) ==
                             D_CFG_MATH_EXPR_DERIVATIVE_SQUARE)  &&
                        (static_cast<int>(form::fraction) ==
                             D_CFG_MATH_EXPR_DERIVATIVE_FRACTION),
                        "each form cfg_expr.h's, and the default the knob's");

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            for (int k = 0; k < 3; ++k)
            {
                const std::string found =
                    m::parse(cases[i].term)
                        .diff("x", cases[i].order, none, by[k]).str();

                wrong += ( (found == cases[i].want[k])
                               ? ""
                               : std::string(cases[i].term) + ": " + found );
            }
        }

        for (std::size_t i = 0; i < sizeof(more) / sizeof(more[0]); ++i)
        {
            const m::expr          read = m::parse(more[i]);
            const m::expr_bindings at   = m::at("x", 0.7).at("a", 1.3);
            m::expr                made[3] = {
                read.diff("x", 4u, none, by[0]),
                read.diff("x", 4u, none, by[1]),
                read.diff("x", 4u, none, by[2]) };
            const long double      a = made[0].eval<long double>(at).value();
            const long double      b = made[1].eval<long double>(at).value();
            const long double      c = made[2].eval<long double>(at).value();

            other += ( ( (std::fabs(a - b) <= 1e-13L * std::fabs(a))    &&
                         (std::fabs(a - c) <= 1e-13L * std::fabs(a))    &&
                         (made[2].str().size() < made[0].str().size())  &&
                         (made[0].str().size() < made[1].str().size()) )
                           ? ""
                           : std::string(more[i]) + "; " );
        }

        D_TESTS_EXPECT( (wrong.empty()),
                        ("a quotient's derivative each way " + wrong).c_str());
        D_TESTS_EXPECT( (other.empty()),
                        ("the fourth each way the same, as one fraction the "
                         "shortest " + other).c_str());

        return;
    }

    // d_tests_derivative_deep
    //   the slope of x + 1 / (4 cos(t)), 60 of them in one another, at 1/4:
    // the chain rule's, 1 + t' sin(t) / (4 cos(t)^2), taken 60 times.
    void
    d_tests_derivative_deep()
    {
        const m::expr slope =
            m::parse(d_tests_nested("(x + 1 / (4 * cos(", ")))", 60))
                .diff("x");
        long double t    = 0.25L;
        long double want = 1.0L;

        for (int i = 0; i < 60; ++i)
        {
            const long double c = std::cos(t);

            want = 1.0L + ((want * std::sin(t)) / (4.0L * c * c));
            t    = 0.25L + (1.0L / (4.0L * c));
        }

        const m::expr_result<double> found =
            slope.eval<double>(m::at("x", 0.25));

        D_TESTS_EXPECT( (found.is_ok()) &&
                        (std::fabs(found.value() - want) <
                             1e-14L * want),
                        "the slope of 60 quotients in one another, as the "
                        "chain rule has it");

        return;
    }

    // d_tests_derivative_random
    //   the random derivatives: of terms of complex variables at complex
    // bindings, and of x and y declared real, with the functions of the
    // reals, at real ones.
    void
    d_tests_derivative_random()
    {
        std::size_t complex[6] = { 0, 0, 0, 0, 0, 0 };
        std::size_t reals[6]   = { 0, 0, 0, 0, 0, 0 };

        d_tests_random_derivatives(d_tests_holomorphic(),
                                   m::expr_declarations(),
                                   true,
                                   20261220u,
                                   complex);
        d_tests_random_derivatives(d_tests_of_reals(),
                                   d_tests_real_x(),
                                   false,
                                   20261221u,
                                   reals);

        D_TESTS_EXPECT( (complex[0] > 500)          &&
                        (complex[1] > 1000)         &&
                        (complex[2] == complex[1])  &&
                        (complex[5] == 2000),
                        "2,000 random terms of complex variables: each "
                        "derivative a fixed point, each error the fold's or "
                        "not_differentiable, and at complex bindings its "
                        "value the difference quotient's");
        D_TESTS_EXPECT( (reals[0] > 500)        &&
                        (reals[1] > 1000)       &&
                        (reals[2] == reals[1])  &&
                        (reals[5] == 2000),
                        "2,000 random terms of x and y declared real, the "
                        "functions of the reals among them: the same, at "
                        "real bindings");

        return;
    }

}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_CPP_MATH_EXPR_T_EXPR_FACE_DERIVATIVE_HPP
