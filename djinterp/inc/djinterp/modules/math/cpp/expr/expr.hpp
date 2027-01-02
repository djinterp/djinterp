/*******************************************************************************
* djinterp [math]                                                       expr.hpp
*
* The handle of the run-time expression language, math::expr, and the
* header that includes every other of math/expr/; the sixth layer.
*   THE HANDLE holds a term, or the error that kept it from being one, and
* each member makes a new handle, so that steps chain, as roadmap Phase 2's
* examples do:
*     math::expr  f = math::parse("x^2 * sin(x)");
*     std::string s = f.diff("x").simplify().str();
*     auto        d = f.eval<double>(math::at("x", 2.0));   // a result
*     auto        q = math::parse("1/3 + 1/6").eval();      // exactly 1/2
* An error passes through every later step unchanged, as an error value
* passes through arithmetic, and comes out where the chain ends: str() is
* its message, eval its error. try_parse gives the parse as an expr_result,
* for a caller who branches on it (principle 5: steps that can fail chain
* through DResult<T, E>).
*   DECLARATIONS. A handle holds the declarations of its variables'
* domains its text gives after the term, as the owner ruled for S661:
* math::parse("sqrt(x ^ 2); x: real").simplify().str() is "abs(x); x: real".
* simplify and diff read them, and those given to the member after them,
* where both declare a name the member's; each handle they make holds the
* declarations it was made by, so that a chain keeps them; subs keeps the
* handle's and adds the replacement's after them; eval and compile read
* none, as no fold does. str() writes the term and its declarations after
* it, so that parse reads str() back as the handle. A text may declare at
* the other places its expr_syntax lets it (parse.hpp, S691), and
* str(syntax) writes the declarations at the first of the syntax's places,
* so that parse with that syntax reads it back (S696).
*   ENTRIES. Each member is a term-level entry's: str() expr_render's, eval
* expr_evaluate's, compile expr_compile's, subs expr_substitute's, simplify
* expr_simplify's, diff expr_derivative's, antiderivative expr_antiderivative's,
* integral, a term, expr_integral's, and integrate, a number, expr_integrate's,
* derivative_at expr_derivative_at's, sum expr_sum's, product expr_product's,
* series expr_series's, limit expr_limit's, of a number a number and of a term a
* handle, taylor expr_taylor's, taylor_coefficients expr_taylor_coefficients's
* and expand expr_expand's; parse and try_parse are expr_parse_declared's. A
* text's own calls of sum, product, series, limit, taylor and integral
* (binder.hpp) are parts of its term: a member that computes, simplifies or
* differentiates writes taylor's out first, and str() writes each as the text
* did. Each answers as its entry does, so that a step that fills an entry fills
* its member too.
*   STEPS. Step 17 (2e) filled the handle and the entries, and step 18 (2f) the
* entries subs and simplify are: subs("x", t) puts t in place of x, and
* simplify() folds constants, applies identities and collects like terms
* (simplify.hpp). Until step 25 (4a), diff gave a handle of expr_derivative's
* error not_yet; its second part added simplify with declarations,
* simplify(declare("x", expr_domain::real)), and domain.hpp among the headers
* this one includes; its third part filled diff, the derivative simplified, of
* any order, with declarations as simplify takes them; its fourth part gave the
* handle the declarations its text gives (parse.hpp). Step 26 (4b) added
* integrate and derivative_at, the numeric calculus (numeric.hpp); step 27
* (4c), its first part, sum, product, series, limit and taylor (summation.hpp),
* and its second the same as calls in a text (binder.hpp), and expand, and its
* third a series computed in pairs of doubles (series_method.hpp, pair.hpp),
* its report, and the sums known exactly (series_exact.hpp), and its fourth
* limits by rules (limit_exact.hpp, limit_form.hpp), limit with a term for its
* point, and taylor_coefficients (taylor_method.hpp). S708's chunk, 108, gave
* integrate rules that adapt, infinite ranges and a report
* (quadrature_method.hpp), and a text its own integral. Step 28 (4d) added
* antiderivative and integral (antiderivative.hpp). Step 24 (3f), its
* second part, named complex.hpp and quaternion.hpp among the headers this one
* includes, which it had read only through the others. Chunk 47 added compile,
* a term compiled once for a type, and program.hpp among the headers (S395).
* Chunk 48 renamed four headers whose names math had twice, complex.hpp,
* quaternion.hpp, matrix.hpp and series.hpp, complex_kind.hpp,
* quaternion_kind.hpp, matrix_kind.hpp and summation.hpp, and split
* function.hpp and matrix.hpp: the tables function_table.hpp, the arithmetic
* arithmetic.hpp, the relations and logic logic.hpp, and the matrices'
* functions matrix_function.hpp (S400, S401).
*
* HOW TO USE
* ----------
*   Include it, or math.hpp, from C++11, for the whole run-time language:
* math::parse(text) gives a handle, math::expr, whose members chain, diff,
* antiderivative, integral, simplify, subs, taylor, str and eval<T>,
* integrate<T>, derivative_at<T>, sum<T>, product<T>, series<T>, limit<T>, limit
* and taylor_coefficients<T>; math::try_parse gives a result to branch on:
*     m::parse("x * exp(x)").antiderivative("x").str();  // (x - 1) * exp(x)
* A text may sum, take a series or a limit, or integrate, itself:
*     m::parse("sum(x ^ k / k!, k, 0, n)").eval<double>(
*         m::at("x", 1).at("n", 20));                            // e
*     m::parse("limit(sin(x) / x, x, 0)").eval<double>();         // 1
*     m::parse("integral(exp(-x ^ 2), x, -inf, inf)").eval<double>();
*                                                                 // sqrt(pi)
* A text declares its variables' domains after the term, "...; x: real";
* math::declare gives them to simplify and diff in code.
*   A file that computes a term compiles the language whole, a minute or more
* at -O2. To build in seconds, give every file -DD_CFG_MATH_EXPR_COMPILED=1,
* compile src/djinterp/modules/math/cpp/expr/expr.cpp with them once, and link
* it (S768): the headers then declare the language, and that source defines it,
* with the same names, options and answers. With CMake that is a library,
* djinterp_cpp_math, made where DJINTERP_MATH_LIBRARY is on: a program that
* links it is given the definition too (S807).
*
* OPTIONS
* -------
*   parse takes an expr_syntax, implied multiplication and absolute bars each
* off by default; eval takes an expr_context, its real_results off by default,
* and the options of a text's sums, series, limits and integrals, and of one
* that has no value (expr_common_options.hpp); integrate and derivative_at take
* their options (numeric_options.hpp), antiderivative and integral theirs
* (antiderivative_options.hpp), and sum, product, series, limit and taylor
* theirs, and compile when its bodies are compiled (summation_options.hpp).
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_COMPILED (cfg_expr.h): 0, the default, for headers that
* define the language; 1 for headers that declare it and leave it to its own
* source. D_CFG_MATH_EXPR_PROGRAM_STACK there sizes compiled terms' frames. It
* compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/expr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE HANDLE
    ----------
    1.  The class
         1.  expr
    2.  The entries
         1.  parse
         2.  try_parse
*/

#ifndef DJINTERP_MATH_EXPR_EXPR_HPP
#define DJINTERP_MATH_EXPR_EXPR_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp: math/expr/, every header
#include "../math_common.hpp"     // NS_MATH
#include "../value.hpp"           // value
#include "./antiderivative.hpp"   // expr_antiderivative, expr_integral
#include "./antiderivative_case.hpp"      // its cases, where a part is 0
#include "./antiderivative_form.hpp"      // the forms it is found in
#include "./antiderivative_options.hpp"   // expr_antiderivative_options
#include "./antiderivative_rational.hpp"  // rational functions
#include "./antiderivative_rule.hpp"      // its rules
#include "./antiderivative_wave.hpp"      // exponentials, waves and angles
#include "./antiderivative_writer.hpp"    // a form written as a term
#include "./arithmetic.hpp"       // the arithmetic: ^, mod, the functions
#include "./binder.hpp"           // the calls that bind: expr_fold, ...
#include "./complex_kind.hpp"     // complex numbers
#include "./derivative.hpp"       // expr_derivative, expr_gradient
#include "./domain.hpp"           // expr_declarations, declare
#include "./evaluate.hpp"         // expr_evaluate, expr_bindings, at
#include "./expr_common.hpp"      // expr_error, expr_result, expr_syntax
#include "./function_table.hpp"   // the function and constant tables
#include "./limit_exact.hpp"      // a limit by rules
#include "./limit_form.hpp"       // the forms it computes in
#include "./integral_exact.hpp"   // an integral by an antiderivative
#include "./logic.hpp"            // the relations and logic
#include "./matrix_function.hpp"  // det, inv, eig, solve, ...
#include "./matrix_kind.hpp"      // matrix values, which includes its parts:
#include "./matrix_kind_storage.hpp"     // storage, entries, table (S437)
#include "./matrix_kind_arithmetic.hpp"  // arithmetic
#include "./matrix_kind_transpose.hpp"   // transposes, blocks
#include "./memory_reserve.hpp"   // expr_memory_reserve
#include "./numeric.hpp"          // expr_integrate, expr_derivative_at
#include "./operator.hpp"         // expr_op, expr_signature
#include "./parse.hpp"            // expr_parse, expr_parse_declared
#include "./pair.hpp"             // expr_pair, a pair of doubles
#include "./pair_function.hpp"    // the functions of pairs
#include "./program.hpp"          // expr_compile
#include "./program_precision.hpp"  // a term in a finer precision
#include "./program_task.hpp"     // what a call asks of its body's values
#include "./quadrature_method.hpp"  // an integral's rules that adapt
#include "./quadrature_rule.hpp"  // the four rules, and their points
#include "./quaternion_kind.hpp"  // quaternions
#include "./render.hpp"           // expr_render
#include "./rotation.hpp"         // rotations, slerp
#include "./simplify.hpp"         // expr_simplify
#include "./substitute.hpp"       // expr_substitute
#include "./series_exact.hpp"     // the series known exactly
#include "./series_method.hpp"    // the series' methods
#include "./summation.hpp"        // expr_sum, expr_limit, expr_taylor
#include "./summation_method.hpp" // the sums' and limits' methods
#include "./taylor_method.hpp"    // a Taylor polynomial's numbers
#include "./term.hpp"             // expr_term
#include "./token.hpp"            // expr_tokenize


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE HANDLE
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
// 1.1.1
// expr
//   class: an expression of the language: a term and the declarations of
// its variables' domains, or the error that kept it from being one. A copy
// shares its term's nodes; every member that computes makes a handle, or an
// answer, of its own.
class expr
{
public:
    // a handle holding _term, its variables declared nothing.
    explicit expr(
        const expr_term& _term
    )
        : m_term(_term),
          m_declared(),
          m_error(),
          m_ok(true)
    {}

    // a handle holding _term, its variables of the domains _declared.
    expr(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
        : m_term(_term),
          m_declared(_declared),
          m_error(),
          m_ok(true)
    {}

    // a handle holding _error.
    explicit expr(
        const expr_error& _error
    )
        : m_term(),
          m_declared(),
          m_error(_error),
          m_ok(false)
    {}

    // ---- what it holds -------------------------------------------------

    // ok
    //   whether it holds a term.
    D_NODISCARD bool
    ok() const D_NOEXCEPT
    {
        return m_ok;
    }

    // term
    //   the term; asked only where ok().
    D_NODISCARD const expr_term&
    term() const D_NOEXCEPT
    {
        return m_term;
    }

    // declarations
    //   the declarations of its variables' domains: its text's, and those
    // the members that made it were given; none for a handle of an error.
    D_NODISCARD const expr_declarations&
    declarations() const D_NOEXCEPT
    {
        return m_declared;
    }

    // error
    //   the error; asked only where !ok().
    D_NODISCARD const expr_error&
    error() const D_NOEXCEPT
    {
        return m_error;
    }

    // ---- what it computes ----------------------------------------------
    // Each is its entry's (the banner's ENTRIES), and passes on the error a
    // handle holds: str() as its message, eval as its error, and every
    // member that makes a handle as a handle holding it.

    /**
     * @brief The expression as text.
     *
     * @return the term rendered (expr_render), and where it holds
     *         declarations, a semicolon and the declarations rendered after
     *         it, which parse reads back as the handle where parse made it;
     *         or the error's message.
     */
    D_NODISCARD std::string
    str() const
    {
        // an error: its message
        if (!m_ok)
        {
            return m_error.message;
        }

        // no declaration: the term alone
        if (m_declared.empty())
        {
            return expr_render(m_term);
        }

        return expr_render(m_term) + "; " + expr_render(m_declared);
    }

    /**
     * @brief The expression as text of a syntax's places.
     *
     * @param[in] _syntax  the syntax whose places the text is to use.
     * @return the term and its declarations as expr_render writes them for
     *         _syntax, which parse reads back with _syntax as the handle
     *         where parse made it (a declaration of a name the term does
     *         not hold is left out where its places are the variables'
     *         alone); or the error's message.
     */
    D_NODISCARD std::string
    str(
        const expr_syntax& _syntax
    ) const
    {
        return ( (m_ok) ? expr_render(m_term, m_declared, _syntax)
                        : m_error.message );
    }

    /**
     * @brief The expression's value in float, double or long double, or in
     *        the math::complex of one.
     *
     * @param[in] _bindings  the values of its variables; none by default.
     * @param[in] _context   what the fold computes under; by default
     *                       expr_context().
     * @return expr_evaluate<Type>'s answer, or the error the handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    eval(
        const expr_bindings& _bindings = expr_bindings(),
        const expr_context&  _context  = expr_context()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_evaluate<Type>(source.value(),
                                   _bindings,
                                   _context);
    }

    /**
     * @brief The expression compiled for float, double or long double, or
     *        the math::complex of one, to be run many times (S395).
     *
     * @param[in] _variables  the variables' names, in the order a run takes
     *                        their values; by default the term's own, in
     *                        the order first read (expr_variables).
     * @param[in] _when       when what a call of series, limit or integral
     *                        computes in another precision is compiled: with
     *                        the term by default.
     * @return expr_compile<Type>'s program, or its error, or the error the
     *         handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<expr_program<Type> >
    compile(
        const std::vector<std::string>& _variables,
        expr_compiling                  _when =
            static_cast<expr_compiling>(D_CFG_MATH_EXPR_BODIES)
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<expr_program<Type>, expr_error>(source.error());
        }

        return expr_compile<Type>(source.value(),
                                  _variables,
                                  _when);
    }

    template<typename Type>
    D_NODISCARD expr_result<expr_program<Type> >
    compile(
        expr_compiling _when =
            static_cast<expr_compiling>(D_CFG_MATH_EXPR_BODIES)
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<expr_program<Type>, expr_error>(source.error());
        }

        return expr_compile<Type>(source.value(),
                                  _when);
    }

    /**
     * @brief The expression's definite integral in a variable, in float,
     *        double or long double (step 26, 4b).
     *
     * @param[in]  _variable  the variable of integration.
     * @param[in]  _from      the lower bound, an infinity too.
     * @param[in]  _to        the upper bound, an infinity too.
     * @param[in]  _bindings  the values of its other variables.
     * @param[in]  _options   the rule, and what each rule asks
     *                        (numeric_options.hpp).
     * @param[out] _report    what the integral says of itself, where it is not
     *                        null.
     * @return expr_integrate<Type>'s integral, or its error, or the error
     *         the handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    integrate(
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings = expr_bindings(),
        const expr_quadrature_options& _options  = expr_quadrature_options(),
        expr_quadrature_report*        _report   = D_NULLPTR
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_integrate<Type>(source.value(),
                                    _variable,
                                    _from,
                                    _to,
                                    _bindings,
                                    _options,
                                    _report);
    }

    /**
     * @brief The expression's derivative by a variable at a point,
     *        numerically, in float, double or long double (step 26, 4b).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   the difference and its step
     *                       (numeric_options.hpp).
     * @return expr_derivative_at<Type>'s derivative, or its error, or the
     *         error the handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    derivative_at(
        const std::string&             _variable,
        Type                           _point,
        const expr_bindings&           _bindings = expr_bindings(),
        const expr_difference_options& _options  = expr_difference_options()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_derivative_at<Type>(source.value(),
                                        _variable,
                                        _point,
                                        _bindings,
                                        _options);
    }

    /**
     * @brief The expression's sum over an index from one integer to
     *        another, in float, double or long double (step 27, 4c).
     *
     * @param[in] _index     the index variable.
     * @param[in] _from      its first value.
     * @param[in] _to        its last value.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   the summation (summation_options.hpp).
     * @return expr_sum<Type>'s sum, or its error, or the error the handle
     *         holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    sum(
        const std::string&      _index,
        dj_math_imax            _from,
        dj_math_imax            _to,
        const expr_bindings&    _bindings = expr_bindings(),
        const expr_sum_options& _options  = expr_sum_options()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_sum<Type>(source.value(),
                              _index,
                              _from,
                              _to,
                              _bindings,
                              _options);
    }

    /**
     * @brief The expression's product over an index from one integer to
     *        another, in float, double or long double (step 27, 4c).
     *
     * @param[in] _index     the index variable.
     * @param[in] _from      its first value.
     * @param[in] _to        its last value.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   whether it is computed in pairs of doubles
     *                       (summation_options.hpp).
     * @return expr_product<Type>'s product, or its error, or the error the
     *         handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    product(
        const std::string&      _index,
        dj_math_imax            _from,
        dj_math_imax            _to,
        const expr_bindings&    _bindings = expr_bindings(),
        const expr_sum_options& _options  = expr_sum_options()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_product<Type>(source.value(),
                                  _index,
                                  _from,
                                  _to,
                                  _bindings,
                                  _options);
    }

    /**
     * @brief The expression's infinite series over an index from an integer
     *        on, in float, double or long double (step 27, 4c).
     *
     * @param[in] _index     the index variable.
     * @param[in] _from      its first value.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   the method, most terms, tolerance and working
     *                       precision (summation_options.hpp).
     * @param[out] _report   where not null, the sum's error's estimate, the
     *                       terms read, and the method and precision that
     *                       gave it.
     * @return expr_series<Type>'s sum, or its error, or the error the handle
     *         holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    series(
        const std::string&         _index,
        dj_math_imax               _from,
        const expr_bindings&       _bindings = expr_bindings(),
        const expr_series_options& _options  = expr_series_options(),
        expr_series_report*        _report   = D_NULLPTR
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_series<Type>(source.value(),
                                 _index,
                                 _from,
                                 _bindings,
                                 _options,
                                 _report);
    }

    /**
     * @brief The expression's limit as a variable nears a point, in float,
     *        double or long double (step 27, 4c).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point, an infinity too.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   the side, and the method, by rules or
     *                       numerically (summation_options.hpp).
     * @param[out] _report   where not null, the method that gave it, and a
     *                       numeric one's error's estimate and precision.
     * @return expr_limit<Type>'s limit, or its error, or the error the
     *         handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<Type>
    limit(
        const std::string&        _variable,
        Type                      _point,
        const expr_bindings&      _bindings = expr_bindings(),
        const expr_limit_options& _options  = expr_limit_options(),
        expr_limit_report*        _report   = D_NULLPTR
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<Type, expr_error>(source.error());
        }

        return expr_limit<Type>(source.value(),
                                _variable,
                                _point,
                                _bindings,
                                _options,
                                _report);
    }

    /**
     * @brief A handle of the expression's limit as a variable nears a point,
     *        a term, by rules, its declarations and _declared read
     *        (step 27, 4c).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point, a term: a number, inf, or one of
     *                       other variables.
     * @param[in] _options   the side, the most steps, and what is taken for
     *                       granted (summation_options.hpp).
     * @param[in] _declared  declarations read after the handle's.
     * @return a handle of the limit, holding the declarations read; or of
     *         expr_limit's error; this handle where it holds an error.
     */
    D_NODISCARD expr
    limit(
        const std::string&        _variable,
        const expr_term&          _point,
        const expr_limit_options& _options  = expr_limit_options(),
        const expr_declarations&  _declared = expr_declarations()
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared = joined(_declared);
        const expr_result<expr_term> source   = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> limit = expr_limit(source.value(),
                                                        _variable,
                                                        _point,
                                                        _options,
                                                        declared);

        return ( (limit.is_ok()) ? expr(limit.value(), declared)
                                 : expr(limit.error()) );
    }

    /**
     * @brief The coefficients of the expression's Taylor polynomial in a
     *        variable about a point, in float, double or long double, with
     *        no derivative taken (step 27, 4c).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point.
     * @param[in] _order     the polynomial's degree.
     * @param[in] _bindings  the values of its other variables.
     * @param[in] _options   the precision they are computed in
     *                       (summation_options.hpp).
     * @return expr_taylor_coefficients<Type>'s, that of the kth power the
     *         kth; or its error, or the error the handle holds.
     */
    template<typename Type>
    D_NODISCARD expr_result<std::vector<Type> >
    taylor_coefficients(
        const std::string&         _variable,
        Type                       _point,
        unsigned                   _order,
        const expr_bindings&       _bindings = expr_bindings(),
        const expr_taylor_options& _options  = expr_taylor_options()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<std::vector<Type>, expr_error>(source.error());
        }

        return expr_taylor_coefficients<Type>(source.value(),
                                              _variable,
                                              _point,
                                              _order,
                                              _bindings,
                                              _options);
    }

    /**
     * @brief A handle of the expression's Taylor polynomial in a variable
     *        about a point, its declarations and _declared read
     *        (step 27, 4c).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point, a term.
     * @param[in] _order     the polynomial's degree.
     * @param[in] _declared  declarations read after the handle's.
     * @param[in] _options   its coefficients, terms by default or numbers
     *                       (summation_options.hpp).
     * @return a handle of the polynomial, holding the declarations read; or
     *         of expr_taylor's error; this handle where it holds an error.
     */
    D_NODISCARD expr
    taylor(
        const std::string&         _variable,
        const expr_term&           _point,
        unsigned                   _order,
        const expr_declarations&   _declared,
        const expr_taylor_options& _options = expr_taylor_options()
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared   = joined(_declared);
        const expr_result<expr_term> source     = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> polynomial = expr_taylor(source.value(),
                                                              _variable,
                                                              _point,
                                                              _order,
                                                              declared,
                                                              _options);

        return ( (polynomial.is_ok()) ? expr(polynomial.value(),
                                             declared)
                                      : expr(polynomial.error()) );
    }

    /**
     * @brief A handle of the expression's Taylor polynomial in a variable
     *        about a point, its declarations read (step 27, 4c).
     *
     * @param[in] _variable  the variable.
     * @param[in] _point     the point, a term.
     * @param[in] _order     the polynomial's degree.
     * @return as the member taking declarations gives it.
     */
    D_NODISCARD expr
    taylor(
        const std::string& _variable,
        const expr_term&   _point,
        unsigned           _order
    ) const
    {
        return taylor(_variable,
                      _point,
                      _order,
                      expr_declarations());
    }

    /**
     * @brief The expression's value as a math::value.
     *
     * @param[in] _bindings  the values of its variables; none by default.
     * @param[in] _context   what the fold computes under; by default
     *                       expr_context().
     * @return expr_evaluate's answer, exact where the value layer is; or
     *         the error the handle holds.
     */
    D_NODISCARD expr_result<value>
    eval(
        const expr_bindings& _bindings = expr_bindings(),
        const expr_context&  _context  = expr_context()
    ) const
    {
        const expr_result<expr_term> source = written(m_declared);

        // an error: passed on
        if (source.is_err())
        {
            return err<value, expr_error>(source.error());
        }

        return expr_evaluate(source.value(),
                             _bindings,
                             _context);
    }

    /**
     * @brief The expression with a variable replaced.
     *
     * @param[in] _variable     the variable's name.
     * @param[in] _replacement  what replaces it.
     * @return a handle of expr_substitute's term, of this handle's
     *         declarations and _replacement's after them; or of the error
     *         this handle or _replacement holds, this one's first.
     */
    D_NODISCARD expr
    subs(
        const std::string& _variable,
        const expr&        _replacement
    ) const
    {
        // an error: this handle's, then the replacement's
        if (!m_ok)
        {
            return *this;
        }

        if (!_replacement.m_ok)
        {
            return _replacement;
        }

        return expr(expr_substitute(m_term,
                                    _variable,
                                    _replacement.m_term),
                    joined(_replacement.m_declared));
    }

    /**
     * @brief The expression simplified, its variables of the domains it
     *        declares, each other variable a complex number.
     *
     * @return simplify(expr_declarations()).
     */
    D_NODISCARD expr
    simplify() const
    {
        return simplify(expr_declarations());
    }

    /**
     * @brief The expression simplified, its variables of the domains it
     *        declares and _declared declares, _declared's where both
     *        declare a name.
     *
     * @param[in] _declared  the variables' domains: declare("x",
     *                       expr_domain::real), and its at(...) the next.
     * @return a handle of expr_simplify's term and of the declarations it
     *         read, or of the error held.
     */
    D_NODISCARD expr
    simplify(
        const expr_declarations& _declared
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared = joined(_declared);
        const expr_result<expr_term> source   = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        return expr(expr_simplify(source.value(),
                                  declared),
                    declared);
    }

    /**
     * @brief The expression's derivative by a variable, its variables of
     *        the domains it declares and _declared declares, _declared's
     *        where both declare a name.
     *
     * @param[in] _variable  the variable's name.
     * @param[in] _declared  the variables' domains (domain.hpp); a variable
     *                       declared by neither is a complex number.
     * @param[in] _options   how a quotient's is written
     *                       (derivative_options.hpp).
     * @return a handle of expr_derivative's term and of the declarations
     *         it read, or of its error, or of the error held.
     */
    D_NODISCARD expr
    diff(
        const std::string&             _variable,
        const expr_declarations&       _declared,
        const expr_derivative_options& _options = expr_derivative_options()
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared   = joined(_declared);
        const expr_result<expr_term> source     = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> derivative =
            expr_derivative(source.value(),
                            _variable,
                            declared,
                            _options);

        return ( (derivative.is_ok()) ? expr(derivative.value(),
                                             declared)
                                      : expr(derivative.error()) );
    }

    /**
     * @brief The expression's derivative by a variable, its variables of
     *        the domains it declares, each other a complex number.
     *
     * @param[in] _variable  the variable's name.
     * @return diff(_variable, expr_declarations()).
     */
    D_NODISCARD expr
    diff(
        const std::string& _variable
    ) const
    {
        return diff(_variable,
                    expr_declarations());
    }

    /**
     * @brief The expression's derivative by a variable, _order times, its
     *        variables of the domains it declares and _declared declares,
     *        _declared's where both declare a name.
     *
     * @param[in] _variable  the variable's name.
     * @param[in] _order     how many times; 0 gives the term itself.
     * @param[in] _declared  the variables' domains (domain.hpp).
     * @param[in] _options   how a quotient's is written
     *                       (derivative_options.hpp).
     * @return a handle of expr_derivative's term and of the declarations
     *         it read, or of its error, or of the error held.
     */
    D_NODISCARD expr
    diff(
        const std::string&             _variable,
        unsigned                       _order,
        const expr_declarations&       _declared,
        const expr_derivative_options& _options = expr_derivative_options()
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared   = joined(_declared);
        const expr_result<expr_term> source     = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> derivative =
            expr_derivative(source.value(),
                            _variable,
                            _order,
                            declared,
                            _options);

        return ( (derivative.is_ok()) ? expr(derivative.value(),
                                             declared)
                                      : expr(derivative.error()) );
    }

    /**
     * @brief The expression's derivative by a variable, _order times, its
     *        variables of the domains it declares, each other a complex
     *        number.
     *
     * @param[in] _variable  the variable's name.
     * @param[in] _order     how many times; 0 gives the term itself.
     * @return diff(_variable, _order, expr_declarations()).
     */
    D_NODISCARD expr
    diff(
        const std::string& _variable,
        unsigned           _order
    ) const
    {
        return diff(_variable,
                    _order,
                    expr_declarations());
    }

    /**
     * @brief An antiderivative of the expression in a variable, its variables
     *        of the domains it declares and _declared declares, _declared's
     *        where both declare a name (step 28, 4d).
     *
     * @param[in]  _variable  the variable of integration.
     * @param[in]  _declared  the variables' domains (domain.hpp); a variable
     *                        declared by neither is a complex number.
     * @param[in]  _options   how a logarithm it makes is written, what becomes
     *                        of what may be 0, and the rest
     *                        (antiderivative_options.hpp).
     * @param[out] _report    what the antiderivative says of itself, as what it
     *                        took not to be 0, where it is not null.
     * @return a handle of expr_antiderivative's term and of the declarations
     *         it read, or of its error, or of the error held.
     */
    D_NODISCARD expr
    antiderivative(
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options =
            expr_antiderivative_options(),
        expr_antiderivative_report*        _report  = D_NULLPTR
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared = joined(_declared);
        const expr_result<expr_term> source   = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> found =
            expr_antiderivative(source.value(),
                                _variable,
                                declared,
                                _options,
                                _report);

        return ( (found.is_ok()) ? expr(found.value(), declared)
                                 : expr(found.error()) );
    }

    /**
     * @brief An antiderivative of the expression in a variable, its variables
     *        of the domains it declares, each other a complex number.
     *
     * @param[in] _variable  the variable of integration.
     * @return antiderivative(_variable, expr_declarations()).
     */
    D_NODISCARD expr
    antiderivative(
        const std::string& _variable
    ) const
    {
        return antiderivative(_variable,
                              expr_declarations());
    }

    /**
     * @brief The expression's integral from one bound to another, a term, its
     *        variables of the domains it declares and _declared declares
     *        (step 28, 4d); integrate gives a number, by rules of points.
     *
     * @param[in]  _variable  the variable of integration.
     * @param[in]  _from      the lower bound, a term, an infinity too.
     * @param[in]  _to        the upper bound, likewise.
     * @param[in]  _declared  the variables' domains (domain.hpp).
     * @param[in]  _options   as antiderivative takes them.
     * @param[out] _report    as antiderivative gives it.
     * @return a handle of expr_integral's term and of the declarations it
     *         read, or of its error, or of the error held.
     */
    D_NODISCARD expr
    integral(
        const std::string&                 _variable,
        const expr_term&                   _from,
        const expr_term&                   _to,
        const expr_declarations&           _declared = expr_declarations(),
        const expr_antiderivative_options& _options  =
            expr_antiderivative_options(),
        expr_antiderivative_report*        _report   = D_NULLPTR
    ) const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_declarations      declared = joined(_declared);
        const expr_result<expr_term> source   = written(declared);

        // a call of taylor that cannot be written out
        if (source.is_err())
        {
            return expr(source.error());
        }

        const expr_result<expr_term> found = expr_integral(source.value(),
                                                           _variable,
                                                           _from,
                                                           _to,
                                                           declared,
                                                           _options,
                                                           _report);

        return ( (found.is_ok()) ? expr(found.value(), declared)
                                 : expr(found.error()) );
    }

    /**
     * @brief The expression with each call of taylor in it written out as
     *        its polynomial, as every member that computes, simplifies or
     *        differentiates takes it.
     *
     * @return a handle of expr_expand's term and this one's declarations, or
     *         of its error; this handle where it holds an error.
     */
    D_NODISCARD expr
    expand() const
    {
        // an error: passed on
        if (!m_ok)
        {
            return *this;
        }

        const expr_result<expr_term> source = written(m_declared);

        return ( (source.is_ok()) ? expr(source.value(),
                                         m_declared)
                                  : expr(source.error()) );
    }

private:
    // written
    //   the term, its calls of taylor written out, its variables of the
    // domains _declared; or expr_expand's error, or the one held.
    D_NODISCARD expr_result<expr_term>
    written(
        const expr_declarations& _declared
    ) const
    {
        return ( (m_ok) ? expr_expand(m_term,
                                      _declared)
                        : err<expr_term, expr_error>(m_error) );
    }

    // joined
    //   its declarations, then _more's, _more's where both declare a name.
    D_NODISCARD expr_declarations
    joined(
        const expr_declarations& _more
    ) const
    {
        expr_declarations declared = m_declared;

        return declared.at(_more);
    }

    expr_term         m_term;
    expr_declarations m_declared;
    expr_error        m_error;
    bool              m_ok;
};

// 1.2    The entries
//------------------------------------------------------------------------------
// 1.2.1
// parse
/**
 * @brief Math text as an expression, and the declarations of its
 *        variables' domains written after it.
 *
 * @param[in] _text    the text: "sqrt(x ^ 2); x: real".
 * @param[in] _syntax  the surface syntax's options: implied
 *                     multiplication and absolute bars, the places the
 *                     text may declare in, and what a name declared twice
 *                     does.
 * @return a handle of the term and the declarations expr_parse_declared
 *         reads, or of its error, which has its place in _text.
 */
D_NODISCARD inline expr
parse(
    const std::string& _text,
    const expr_syntax& _syntax = expr_syntax()
)
{
    const expr_result<expr_declared_term> read =
        expr_parse_declared(_text,
                            _syntax);

    return ( (read.is_ok()) ? expr(read.value().term,
                                   read.value().declarations)
                            : expr(read.error()) );
}

// 1.2.2
// try_parse
/**
 * @brief Math text as an expression, or the error that kept it from being
 *        one, for a caller who branches on it.
 *
 * @param[in] _text    the text.
 * @param[in] _syntax  the surface syntax's options, as parse takes them.
 * @return parse's handle, which holds a term; or the error it would hold,
 *         expr_parse_declared's.
 */
D_NODISCARD inline expr_result<expr>
try_parse(
    const std::string& _text,
    const expr_syntax& _syntax = expr_syntax()
)
{
    const expr handle = parse(_text,
                              _syntax);

    // the parse's error
    if (!handle.ok())
    {
        return err<expr, expr_error>(handle.error());
    }

    return ok<expr, expr_error>(handle);
}

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_EXPR_HPP
