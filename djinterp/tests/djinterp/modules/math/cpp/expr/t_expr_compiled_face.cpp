/*******************************************************************************
* djinterp [math]                                       t_expr_compiled_face.cpp
*
* Tests for the compiled form of the run-time expression language (math/expr/,
* S768): D_CFG_MATH_EXPR_COMPILED (cfg_expr.h), with which the headers declare
* the language and src/djinterp/modules/math/cpp/expr/expr.cpp defines it.
*   - with the knob 0, the default: what the knob makes of the headers, that
*     each unit defines the language, its functions inline; no more, as every
*     other test of the language builds it so;
*   - with the knob 1, linked with that source: that the headers define
*     nothing here;
*   - each function of a program's the headers declare, at its address, so
*     that the source defines every one, each overload;
*   - each entry in a type, in float, double and long double, and the fold and
*     the compiled terms in the math::complex of each, by what they answer, so
*     that the source holds each instance;
*   - the values: complex numbers, quaternions and matrices, made and read;
*   - the text, the terms and the handle, their options and their errors, as
*     the other form gives them.
*   Build (from the repo root), at any level from C++98, with expression core
* v2's C units, which the language's parser calls, compiled first as C99, as
* scripts/ci/check_math_tests.sh builds them, its compiled tier with the knob
* and the language's source:
*     cc -std=c99 -D_XOPEN_SOURCE=700 -Iinc -c                                \
*         src/djinterp/modules/parse/c/expr/[a-z]*.c                           \
*         src/djinterp/modules/parse/c/diagnostic.c                            \
*         src/djinterp/modules/parse/c/storage.c
*     c++ -std=c++11 -DD_CFG_MATH_EXPR_COMPILED=1 -Iinc                       \
*         tests/djinterp/modules/math/cpp/expr/t_expr_compiled_face.cpp       \
*         src/djinterp/modules/math/cpp/expr/expr.cpp                         \
*         *.o -o t_compiled
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_compiled_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
// the knob
#include "../../../../../../inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h"
// std
#include <cstdio>   // std::printf
#include <cstring>  // std::strcmp


// D_TESTS_TEXT, D_TESTS_TEXT_OF
//   macros: the text a macro's replacement is, and the text given.
#define D_TESTS_TEXT_OF(text) #text
#define D_TESTS_TEXT(text)    D_TESTS_TEXT_OF(text)

namespace
{
    long g_checks   = 0;
    long g_failures = 0;

    //==========================================================================
    // 1.  REPORTING
    //==========================================================================

    // d_tests_expect
    //   one check, reported where it fails.
    void
    d_tests_expect(
        bool        _ok,
        const char* _what,
        int         _line
    )
    {
        ++g_checks;

        // report the first few failures with what was checked, and where
        if (!_ok)
        {
            ++g_failures;

            if (g_failures <= 40)
            {
                std::printf("  FAIL line %d: %s\n", _line, _what);
            }
        }

        return;
    }

    #define D_TESTS_EXPECT(ok, what)                                          \
        d_tests_expect((ok), (what), __LINE__)

    //==========================================================================
    // 2.  THE KNOB
    //==========================================================================

    // d_tests_knob
    //   what D_CFG_MATH_EXPR_COMPILED makes of the headers in a unit that is
    // not the language's own source.
    void
    d_tests_knob()
    {
        const int   compiled = (D_CFG_MATH_EXPR_COMPILED);
        const int   defined  = (D_INTERNAL_MATH_EXPR_DEFINED);
        const char* fn       = D_TESTS_TEXT(D_MATH_EXPR_FN void);

        D_TESTS_EXPECT( (defined == ( (compiled == 0) ? 1 : 0 )),
                        "a program's unit defines the language where the knob "
                        "is 0, and does not where it is 1");
        D_TESTS_EXPECT( (std::strcmp(fn,
                                     ( (compiled == 0) ? "inline void"
                                                       : "void" )) == 0),
                        "the language's functions inline where each unit "
                        "defines them, and not where its source does");

        return;
    }
}  // namespace

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_CFG_MATH_EXPR_COMPILED) )

// std
#include <cmath>    // std::fabs, std::isnan
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
// math::complex<T>
#include "../../../../../../inc/djinterp/modules/math/cpp/complex.hpp"
// the language, declared
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr.hpp"
// math::quaternion<T>
#include "../../../../../../inc/djinterp/modules/math/cpp/quaternion.hpp"
// value
#include "../../../../../../inc/djinterp/modules/math/cpp/value.hpp"

namespace m = djinterp::math;

namespace
{
    //==========================================================================
    // 3.  HELPERS
    //==========================================================================

    // d_tests_defined
    //   whether a function is defined: its address, which the linker finds or
    // refuses the program for.
    template<typename Function>
    bool
    d_tests_defined(
        Function* _function
    )
    {
        Function* volatile address = _function;

        return (address != D_NULLPTR);
    }

    // d_tests_near
    //   whether a number of Type is within 64 of its epsilons of _want, or of
    // 1 where _want is less.
    template<typename Type>
    bool
    d_tests_near(
        Type        _got,
        long double _want
    )
    {
        const long double off   = std::fabs(static_cast<long double>(_got) -
                                            _want);
        const long double scale = ( (std::fabs(_want) < 1.0L)
                                        ? 1.0L
                                        : std::fabs(_want) );

        return (off <= (64.0L * scale * static_cast<long double>(
                                            std::numeric_limits<Type>::
                                                epsilon())));
    }

    template<typename Type>
    bool
    d_tests_near(
        const m::complex<Type>& _got,
        long double             _re,
        long double             _im
    )
    {
        return ( (d_tests_near(_got.real(), _re)) &&
                 (d_tests_near(_got.imag(), _im)) );
    }

    // d_tests_is
    //   whether a result is a number near _want.
    template<typename Type>
    bool
    d_tests_is(
        const m::expr_result<Type>& _got,
        long double                 _want
    )
    {
        return ( (_got.is_ok()) &&
                 (d_tests_near(_got.value(), _want)) );
    }

    // d_tests_text
    //   whether a result is a value the language writes as _want, or a term it
    // does.
    bool
    d_tests_text(
        const m::expr_result<m::value>& _got,
        const char*                     _want
    )
    {
        return ( (_got.is_ok()) &&
                 (m::expr_render(m::expr_number(_got.value())) == _want) );
    }

    bool
    d_tests_text(
        const m::expr_result<m::expr_term>& _got,
        const char*                         _want
    )
    {
        return ( (_got.is_ok()) &&
                 (m::expr_render(_got.value()) == _want) );
    }

    // d_tests_term
    //   the term a text means; a term made by default where it means none.
    m::expr_term
    d_tests_term(
        const char* _text
    )
    {
        const m::expr_result<m::expr_term> term = m::expr_parse(_text);

        return ( (term.is_ok()) ? term.value()
                                : m::expr_term() );
    }

    // d_tests_folded
    //   a text's exact value, no variable bound.
    m::expr_result<m::value>
    d_tests_folded(
        const char* _text
    )
    {
        return m::expr_evaluate(d_tests_term(_text),
                                m::expr_bindings(),
                                m::expr_context());
    }

    //==========================================================================
    // 4.  THE NAMES
    //==========================================================================

    // d_tests_names_of_terms
    //   the functions of terms and of text, at their addresses.
    void
    d_tests_names_of_terms()
    {
        typedef m::expr_result<m::expr_term> made;
        typedef const m::expr_term&          term;
        typedef const m::expr_declarations&  declared;
        typedef const std::string&           text;
        typedef const m::expr_syntax&        syntax;
        typedef const m::expr_derivative_options&     slope;
        typedef const m::expr_antiderivative_options& rules;
        typedef m::expr_antiderivative_report*        report;

        D_TESTS_EXPECT( (d_tests_defined<made(const std::vector<
                                                  m::expr_token>&,
                                              syntax)>(
                             &m::expr_parse_tokens))  &&
                        (d_tests_defined<made(text, syntax)>(
                             &m::expr_parse))         &&
                        (d_tests_defined<m::expr_result<
                                             m::expr_declared_term>(
                                             text,
                                             syntax)>(
                             &m::expr_parse_declared)),
                        "the parser's three entries defined");
        D_TESTS_EXPECT( (d_tests_defined<std::string(term)>(
                             &m::expr_render))  &&
                        (d_tests_defined<std::string(declared)>(
                             &m::expr_render))  &&
                        (d_tests_defined<std::string(term,
                                                     declared,
                                                     syntax)>(
                             &m::expr_render)),
                        "the renderer's three defined");
        D_TESTS_EXPECT( (d_tests_defined<m::expr_term(term, declared)>(
                             &m::expr_simplify))           &&
                        (d_tests_defined<bool(term, declared)>(
                             &m::expr_known_real))         &&
                        (d_tests_defined<bool(term, declared)>(
                             &m::expr_known_nonnegative))  &&
                        (d_tests_defined<bool(term, declared)>(
                             &m::expr_known_positive))     &&
                        (d_tests_defined<bool(term, declared)>(
                             &m::expr_known_integer)),
                        "simplification, and what a term is known to be, "
                        "defined");
        D_TESTS_EXPECT( (d_tests_defined<made(term, text, declared, slope)>(
                             &m::expr_derivative))  &&
                        (d_tests_defined<made(term,
                                              text,
                                              unsigned,
                                              declared,
                                              slope)>(
                             &m::expr_derivative))  &&
                        (d_tests_defined<m::expr_result<
                                             std::vector<m::expr_term> >(
                                             term,
                                             const std::vector<
                                                 std::string>&,
                                             declared,
                                             slope)>(
                             &m::expr_gradient)),
                        "the derivative's and the gradient's defined");
        D_TESTS_EXPECT( (d_tests_defined<made(term,
                                              text,
                                              declared,
                                              rules,
                                              report)>(
                             &m::expr_antiderivative))  &&
                        (d_tests_defined<made(term,
                                              text,
                                              term,
                                              term,
                                              declared,
                                              rules,
                                              report)>(
                             &m::expr_integral)),
                        "the antiderivative's and the integral's defined");
        D_TESTS_EXPECT( (d_tests_defined<made(term,
                                              text,
                                              term,
                                              const m::expr_limit_options&,
                                              declared)>(
                             &m::expr_limit))   &&
                        (d_tests_defined<made(term,
                                              text,
                                              term,
                                              unsigned,
                                              declared,
                                              const m::expr_taylor_options&)>(
                             &m::expr_taylor))  &&
                        (d_tests_defined<made(term, declared)>(
                             &m::expr_expand)),
                        "the symbolic limit's, Taylor's and the expansion's "
                        "defined");
        D_TESTS_EXPECT( (d_tests_defined<m::expr_result<m::value>(
                                             term,
                                             const m::expr_bindings&,
                                             const m::expr_context&)>(
                             &m::expr_evaluate))                        &&
                        (d_tests_defined(&m::expr_standard_functions))  &&
                        (d_tests_defined(&m::expr_standard_constants)),
                        "the exact fold and the two tables defined");

        return;
    }

    // d_tests_names_of_values
    //   the functions of values, at their addresses.
    void
    d_tests_names_of_values()
    {
        typedef m::expr_result<m::value> made;
        typedef const m::value&          number;

        D_TESTS_EXPECT( (d_tests_defined(&m::expr_is_complex))  &&
                        (d_tests_defined(&m::expr_complex))     &&
                        (d_tests_defined(&m::expr_real))        &&
                        (d_tests_defined(&m::expr_imag))        &&
                        (d_tests_defined(&m::expr_conj))        &&
                        (d_tests_defined(&m::expr_arg)),
                        "the complex numbers' six defined");
        D_TESTS_EXPECT( (d_tests_defined(&m::expr_is_quaternion))       &&
                        (d_tests_defined(&m::expr_quaternion))          &&
                        (d_tests_defined(&m::expr_quaternion_real))     &&
                        (d_tests_defined(&m::expr_quaternion_conj))     &&
                        (d_tests_defined(&m::expr_quaternion_inverse))  &&
                        (d_tests_defined(&m::expr_quaternion_sign))     &&
                        (d_tests_defined(&m::expr_quaternion_apply))    &&
                        (d_tests_defined(&m::expr_quaternion_root)),
                        "the quaternions' eight defined");
        D_TESTS_EXPECT( (d_tests_defined(&m::expr_quaternion_parts))        &&
                        (d_tests_defined(&m::expr_quaternion_rotate))       &&
                        (d_tests_defined(&m::expr_quaternion_matrix))       &&
                        (d_tests_defined(&m::expr_quaternion_of_rotation))  &&
                        (d_tests_defined(&m::expr_quaternion_slerp)),
                        "the rotations' five defined");
        D_TESTS_EXPECT( (d_tests_defined(&m::expr_matrix))     &&
                        (d_tests_defined(&m::expr_vector))     &&
                        (d_tests_defined(&m::expr_is_matrix))  &&
                        (d_tests_defined(&m::expr_shape_of))   &&
                        (d_tests_defined(&m::expr_element))    &&
                        (d_tests_defined(&m::expr_transpose)),
                        "the matrices' six defined");
        D_TESTS_EXPECT( (d_tests_defined<made(number)>(&m::expr_det))    &&
                        (d_tests_defined<made(number)>(&m::expr_inv))    &&
                        (d_tests_defined<made(number)>(&m::expr_trace))  &&
                        (d_tests_defined<made(number)>(&m::expr_norm))   &&
                        (d_tests_defined<made(number)>(&m::expr_eig))    &&
                        (d_tests_defined<made(number, number)>(
                             &m::expr_dot))                              &&
                        (d_tests_defined<made(number, number)>(
                             &m::expr_cross))                            &&
                        (d_tests_defined<made(number, number)>(
                             &m::expr_solve)),
                        "linear algebra's eight defined");

        return;
    }

    //==========================================================================
    // 5.  IN A TYPE
    //==========================================================================

    // d_tests_folds_in
    //   the fold and a compiled term in Type, float, double or long double or
    // the math::complex of one: a function's value, a call's that binds a
    // variable, and an error.
    template<typename Type>
    bool
    d_tests_folds_in(
        Type& _folded,
        Type& _run,
        Type& _bound
    )
    {
        const m::expr_term     term  = d_tests_term("x ^ 2 * sin(x)");
        const m::expr_term     sum   = d_tests_term("sum(1 / k!, k, 0, n)");
        const m::expr_bindings at    = m::at("x", 2).at("n", 25);
        const m::expr_result<Type> folded =
            m::expr_evaluate<Type>(term, at);
        const m::expr_result<Type> bound  =
            m::expr_evaluate<Type>(sum, at);
        const m::expr_result<m::expr_program<Type> > program =
            m::expr_compile<Type>(term);

        // each of the three there
        if ( (folded.is_err())  ||
             (bound.is_err())   ||
             (program.is_err()) )
        {
            return false;
        }

        const std::vector<m::value> values(1, m::value(2));
        const m::expr_result<Type>  named = program.value().run(at);

        _folded = folded.value();
        _run    = program.value().run(values);
        _bound  = bound.value();

        return ( (named.is_ok())                            &&
                 (named.value() == _run)                    &&
                 (program.value().variables().size() == 1)  &&
                 (m::expr_evaluate<Type>(term).is_err())    &&
                 (m::expr_evaluate<Type>(term).error().status ==
                      m::expr_status::unbound_variable)     &&
                 (m::expr_compile<Type>(
                      term, std::vector<std::string>()).is_err()) );
    }

    // d_tests_finer_in
    //   whether x ^ 2 * sin(x) at 2 is the same number folded and run in Type,
    // in each precision a context may ask for, and near _want, its value.
    template<typename Type>
    bool
    d_tests_finer_in(
        const Type& _want
    )
    {
        const m::expr_term                           term    =
            d_tests_term("x ^ 2 * sin(x)");
        const m::expr_bindings                       at      = m::at("x", 2);
        const m::expr_result<m::expr_program<Type> > program =
            m::expr_compile<Type>(term);
        bool                                         same    =
            program.is_ok();

        for (int i = 1; ( (same) && (i <= 4) ); ++i)
        {
            m::expr_context context;

            context.precision       =
                static_cast<m::expr_working_precision>(i);
            context.precision_units = 0u;

            const m::expr_result<Type> folded =
                m::expr_evaluate<Type>(term, at, context);
            const m::expr_result<Type> run    =
                program.value().run(at, context);

            if ( (folded.is_err()) || (run.is_err()) )
            {
                return false;
            }

            const m::complex<long double> off =
                m::complex<long double>(run.value()) -
                m::complex<long double>(_want);

            same = ( (folded.value() == run.value())  &&
                     (std::fabs(off.real()) < 1e-5L)  &&
                     (std::fabs(off.imag()) < 1e-5L) );
        }

        return same;
    }

    // d_tests_real
    //   the entries in float, double or long double.
    template<typename Type>
    void
    d_tests_real()
    {
        const long double sine   = 3.637189707302726781584L;
        const long double euler  = 2.718281828459045235360L;
        Type              folded = Type(0);
        Type              run    = Type(0);
        Type              bound  = Type(0);

        D_TESTS_EXPECT( (d_tests_folds_in<Type>(folded, run, bound))  &&
                        (d_tests_near(folded, sine))                  &&
                        (folded == run)                               &&
                        (d_tests_near(bound, euler)),
                        "a term folded and run in a type, the same number, a "
                        "sum in a text, and an unbound variable's error");

        const m::expr_result<m::expr_program<Type> > program =
            m::expr_compile<Type>(d_tests_term("x ^ 2 * sin(x)"));
        const Type x = Type(2);

        D_TESTS_EXPECT( (program.is_ok()) &&
                        (program.value().run(&x) == folded),
                        "a compiled term run at the type's own number");

        D_TESTS_EXPECT( (d_tests_finer_in<Type>(folded)),
                        "a term folded and run in each finer precision");

        const m::expr_term square = d_tests_term("3 * x ^ 2");
        const m::expr_term power  = d_tests_term("1 / 2 ^ k");

        D_TESTS_EXPECT( (d_tests_is(m::expr_integrate<Type>(
                                        square, "x", Type(0), Type(2)),
                                    8.0L))  &&
                        (d_tests_is(m::expr_integrate<Type>(
                                        square,
                                        "x",
                                        Type(0),
                                        Type(2),
                                        m::expr_bindings(),
                                        m::expr_quadrature::simpson),
                                    8.0L))  &&
                        (d_tests_is(m::expr_derivative_at<Type>(
                                        d_tests_term("x ^ 2"),
                                        "x",
                                        Type(3)),
                                    6.0L)),
                        "an integral, by a rule too, and a derivative at a "
                        "point");

        m::expr_quadrature_report report;

        D_TESTS_EXPECT( (d_tests_is(m::expr_integrate<Type>(
                                        d_tests_term("exp(-x)"),
                                        "x",
                                        Type(0),
                                        std::numeric_limits<Type>::infinity(),
                                        m::expr_bindings(),
                                        m::expr_quadrature_options(),
                                        &report),
                                    1.0L))    &&
                        (report.points > 0u)  &&
                        (report.pieces > 0u)  &&
                        (d_tests_is(m::expr_evaluate<Type>(d_tests_term(
                                        "integral(1 / x ^ 2, x, 1, inf)")),
                                    1.0L)),
                        "an integral over an infinite range, what it says of "
                        "itself, and one in a text");
        D_TESTS_EXPECT( (d_tests_is(m::expr_sum<Type>(
                                        d_tests_term("k"), "k", 1, 10),
                                    55.0L))   &&
                        (d_tests_is(m::expr_product<Type>(
                                        d_tests_term("k"), "k", 1, 5),
                                    120.0L))  &&
                        (d_tests_is(m::expr_series<Type>(power, "k", 0),
                                    2.0L)),
                        "a sum, a product and an infinite series");
        D_TESTS_EXPECT( (d_tests_is(m::expr_limit<Type>(
                                        d_tests_term("sin(x) / x"),
                                        "x",
                                        Type(0)),
                                    1.0L)),
                        "a limit at a number");

        const m::expr_result<std::vector<Type> > taylor =
            m::expr_taylor_coefficients<Type>(
                d_tests_term("exp(x)"), "x", Type(0), 3);

        D_TESTS_EXPECT( (taylor.is_ok())                         &&
                        (taylor.value().size() == 4)             &&
                        (d_tests_near(taylor.value()[0], 1.0L))  &&
                        (d_tests_near(taylor.value()[2], 0.5L))  &&
                        (d_tests_near(taylor.value()[3], 1.0L / 6.0L)),
                        "a Taylor polynomial's coefficients as numbers");

        return;
    }

    // d_tests_complex
    //   the fold and a compiled term in the math::complex of Type, and the
    // values of its complex numbers and quaternions.
    template<typename Type>
    void
    d_tests_complex()
    {
        typedef m::complex<Type>    complex_type;
        typedef m::quaternion<Type> quaternion_type;

        const long double sine   = 3.637189707302726781584L;
        const long double euler  = 2.718281828459045235360L;
        complex_type      folded;
        complex_type      run;
        complex_type      bound;

        D_TESTS_EXPECT( (d_tests_folds_in<complex_type>(folded,
                                                        run,
                                                        bound))  &&
                        (d_tests_near(folded, sine, 0.0L))       &&
                        (folded == run)                          &&
                        (d_tests_near(bound, euler, 0.0L)),
                        "a real term folded and run in a complex type");
        D_TESTS_EXPECT( (d_tests_finer_in<complex_type>(folded)),
                        "and in each finer precision");

        const m::expr_result<complex_type> root =
            m::expr_evaluate<complex_type>(d_tests_term("sqrt(x)"),
                                           m::at("x", -4));

        D_TESTS_EXPECT( (root.is_ok()) &&
                        (d_tests_near(root.value(), 0.0L, 2.0L)),
                        "a negative number's root in a complex type");

        const complex_type z(Type(3), Type(-4));
        const m::value     held = m::expr_complex_of(z);
        complex_type       read;

        D_TESTS_EXPECT( (m::expr_is_complex(held))           &&
                        (m::expr_complex_to(held, read))     &&
                        (read == z)                          &&
                        (m::expr_real(held) == m::value(3))  &&
                        (m::expr_imag(held) == m::value(-4)),
                        "a complex number of a type as a value, and back");

        const quaternion_type q(Type(2), Type(3), Type(4), Type(1));
        const m::value        whole = m::expr_quaternion_of(q);
        quaternion_type       back;

        D_TESTS_EXPECT( (m::expr_is_quaternion(whole))        &&
                        (m::expr_quaternion_to(whole, back))  &&
                        (back.m_w == q.m_w)                   &&
                        (back.m_x == q.m_x)                   &&
                        (back.m_y == q.m_y)                   &&
                        (back.m_z == q.m_z),
                        "a quaternion of a type as a value, and back");

        return;
    }

    //==========================================================================
    // 6.  VALUES
    //==========================================================================

    // d_tests_squared
    //   struct: an operation of a complex number a program writes itself, for
    // expr_complex_apply: its square.
    struct d_tests_squared
    {
        template<typename Type>
        m::complex<Type>
        operator()(
            const m::complex<Type>* _z
        ) const
        {
            return (_z[0] * _z[0]);
        }
    };

    // d_tests_values
    //   complex numbers, quaternions and matrices made, computed with and
    // read.
    void
    d_tests_values()
    {
        const m::value unit   = m::expr_complex(m::value(0), m::value(1));
        const m::value halves = m::expr_complex(m::value(0.5), m::value(0.5));

        D_TESTS_EXPECT( ((unit * unit) == m::value(-1))                   &&
                        (m::expr_conj(unit) ==
                             m::expr_complex(m::value(0), m::value(-1)))  &&
                        (m::expr_complex_apply(&halves,
                                               1,
                                               d_tests_squared()) ==
                             m::expr_complex(m::value(0.0),
                                             m::value(0.5))),
                        "complex values made, multiplied and conjugated, and "
                        "a program's own operation of one");

        const m::value i = m::expr_quaternion(m::value(0),
                                              m::value(1),
                                              m::value(0),
                                              m::value(0));
        const m::value j = m::expr_quaternion(m::value(0),
                                              m::value(0),
                                              m::value(1),
                                              m::value(0));

        D_TESTS_EXPECT( ((i * j) == -(j * i))                  &&
                        (m::expr_quaternion_inverse(j) == -j)  &&
                        (m::expr_is_matrix(
                             m::expr_quaternion_parts(j))),
                        "quaternions multiplied in their order, inverted and "
                        "in parts");

        std::vector<m::value> four;

        for (int k = 1; k <= 4; ++k)
        {
            four.push_back(m::value(k));
        }

        const m::expr_result<m::value> square = m::expr_matrix(2, 2, four);

        D_TESTS_EXPECT( (square.is_ok())                                    &&
                        (d_tests_text(m::expr_det(square.value()),
                                      "(-2)"))                              &&
                        (d_tests_text(m::expr_trace(square.value()), "5"))  &&
                        (m::expr_shape_of(square.value()).is_ok())          &&
                        (d_tests_text(m::expr_element(square.value(), 1, 0),
                                      "3"))                                 &&
                        (m::expr_matrix(2, 3, four).is_err()),
                        "an exact matrix made, its determinant, its trace, "
                        "its shape and an element; and one of the wrong "
                        "shape refused");

        const m::expr_result<m::value> inverse =
            m::expr_inv(square.value());

        D_TESTS_EXPECT( (inverse.is_ok())                         &&
                        ((square.value() * inverse.value()) ==
                             (inverse.value() * square.value()))  &&
                        (m::expr_solve(square.value(),
                                       square.value()).is_ok())   &&
                        (m::expr_eig(square.value()).is_ok()),
                        "a matrix's inverse, a solution and eigenvalues");

        return;
    }

    //==========================================================================
    // 7.  TEXT, TERMS AND THE HANDLE
    //==========================================================================

    // d_tests_terms
    //   what the entries of a term answer.
    void
    d_tests_terms()
    {
        const m::expr_declarations real = m::declare("x", m::expr_domain::real);
        const m::expr_term         x    = d_tests_term("x");
        const m::expr_term         root =
            m::expr_simplify(d_tests_term("sqrt(x ^ 2)"), real);

        D_TESTS_EXPECT( (m::expr_render(d_tests_term("(x+y)*2^-1")) ==
                             "(x + y) * 2 ^ (-1)")          &&
                        (m::expr_parse("2 * (x").is_err())  &&
                        (m::expr_parse("2 * (x").error().status ==
                             m::expr_status::unbalanced),
                        "a text parsed and written, and an error at its "
                        "place");
        D_TESTS_EXPECT( (m::expr_render(root) == "abs(x)")  &&
                        (m::expr_known_real(x, real))       &&
                        (!m::expr_known_positive(x, real)),
                        "a declared variable's root simplified, and what is "
                        "known of it");
        D_TESTS_EXPECT( (d_tests_text(m::expr_derivative(
                                          d_tests_term("x ^ 3"), "x"),
                                      "3 * x ^ 2"))  &&
                        (d_tests_text(m::expr_derivative(
                                          d_tests_term("x ^ 3"), "x", 3),
                                      "6"))          &&
                        (d_tests_text(m::expr_limit(
                                          d_tests_term("sin(x) / x"),
                                          "x",
                                          d_tests_term("0")),
                                      "1"))          &&
                        (d_tests_text(m::expr_expand(
                                          d_tests_term("taylor(exp(x), x, 0, "
                                                       "2)")),
                                      "1 + x + (1/2) * x ^ 2")),
                        "derivatives, a limit and an expansion as terms");
        D_TESTS_EXPECT( (d_tests_text(d_tests_folded("1/3 + 1/6"),
                                      "(1/2)"))  &&
                        (d_tests_text(d_tests_folded("det([1, 2; 3, 4])"),
                                      "(-2)"))   &&
                        (m::expr_standard_functions().find("sin") !=
                             D_NULLPTR)          &&
                        (m::expr_standard_constants().find("pi") !=
                             D_NULLPTR),
                        "terms folded exactly, and the tables read");

        return;
    }

    // d_tests_handle
    //   the handle's members, chained; its options; and an error through a
    // chain.
    void
    d_tests_handle()
    {
        const m::expr f = m::parse("x^2 * sin(x)");
        m::expr_syntax  implied;
        m::expr_context strict;

        implied.implied_multiplication = true;
        strict.failures                = m::expr_failure::error;

        D_TESTS_EXPECT( (f.str() == "x ^ 2 * sin(x)")  &&
                        (f.diff("x").simplify().ok())  &&
                        (f.subs("x", m::parse("0")).simplify().str() ==
                             "0")                      &&
                        (d_tests_is(f.eval<double>(m::at("x", 2.0)),
                                    3.637189707302726781584L)),
                        "the handle's chains");
        D_TESTS_EXPECT( (m::parse("sqrt(x ^ 2); x: real").simplify().str() ==
                             "abs(x); x: real")                     &&
                        (m::parse("2x", implied).str() == "2 * x")  &&
                        (!m::parse("2x").ok()),
                        "a text's declarations, and an option of the syntax");
        D_TESTS_EXPECT( (d_tests_is(m::parse("exp(x)").taylor(
                                        "x",
                                        d_tests_term("0"),
                                        2).eval<double>(m::at("x", 1.0)),
                                    2.5L))                      &&
                        (d_tests_is(m::parse("1 / k ^ 2").series<double>(
                                        "k", 1),
                                    1.644934066848226436472L))  &&
                        (d_tests_is(f.compile<double>().value().run(
                                        m::at("x", 2.0)),
                                    3.637189707302726781584L)),
                        "the handle's Taylor polynomial, series and compiled "
                        "term");

        const m::expr_result<double> none =
            m::parse("sum(k, k, 0, inf)").eval<double>(m::expr_bindings(),
                                                       strict);
        const m::expr broken = m::parse("2 +").diff("x").simplify();
        const m::expr_memory_reserve   kept(1000u);
        m::expr_antiderivative_report  report;
        m::expr_antiderivative_options cases;
        m::expr_derivative_options     square;

        cases.generic = m::expr_generic::cases;
        square.form   = m::expr_derivative_form::square;
        D_TESTS_EXPECT( (m::parse("x ^ n").antiderivative(
                             "x", m::expr_declarations(),
                             m::expr_antiderivative_options(), &report)
                             .str() == "x ^ (n + 1) / (n + 1)")          &&
                        (report.assumed.size() == 1)                     &&
                        (m::parse("exp(a * x)").antiderivative(
                             "x", m::expr_declarations(), cases).str() ==
                             "piecewise(when(a = 0, x), otherwise(exp(a * x) "
                             "/ a))")                                    &&
                        (m::parse("exp(x) / x").diff(
                             "x", 1u, m::expr_declarations(), square)
                             .str() == "(exp(x) * x - exp(x)) / x ^ 2")  &&
                        (!kept.ran_out())                                &&
                        (!m::expr_memory_reserve::is_short()),
                        "what an antiderivative reports, its cases, a "
                        "quotient's form, and memory kept back");

        D_TESTS_EXPECT( (none.is_err())             &&
                        (std::isnan(m::parse("0 / 0").eval<double>()
                                        .value()))  &&
                        (!broken.ok())              &&
                        (broken.error().status ==
                             m::expr_status::missing_operand),
                        "a sum with no value an error where the context asks, "
                        "and an error through a chain");

        return;
    }

    //==========================================================================
    // 8.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   every part, from the module's floor.
    void
    d_tests_module()
    {
        d_tests_knob();
        d_tests_names_of_terms();
        d_tests_names_of_values();
        d_tests_real<float>();
        d_tests_real<double>();
        d_tests_real<long double>();
        d_tests_complex<float>();
        d_tests_complex<double>();
        d_tests_complex<long double>();
        d_tests_values();
        d_tests_terms();
        d_tests_handle();

        return;
    }
}  // namespace

#else

namespace
{
    //==========================================================================
    // 8.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   below the language's floor, or in its default form: the knob alone.
    void
    d_tests_module()
    {
        d_tests_knob();

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER, and the compiled form

int
main(void)
{
    d_tests_module();

    std::printf("t_expr_compiled_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return ( (g_failures == 0) ? 0 : 1 );
}
