/*******************************************************************************
* djinterp [math]                                                    numeric.hpp
*
* Numeric calculus: a term's definite integral, and its derivative at a
* point, computed in a floating-point type; roadmap Phase 4's second item,
* 4b.
*   THE INTEGRAL is a quadrature rule of calculus/integration.hpp's in the
* integral's type, over the term compiled once for it (program.hpp): its
* variable of integration in the first slot, its other variables bound as the
* typed fold binds them (S700). The trapezoidal, Simpson's and Gauss and
* Legendre's rules do integration.hpp's operations in its order, so that in
* double, evaluated as double, each gives its bits (on the x87, which keeps a
* sum wider, Gauss and Legendre's can differ in the last place); Romberg's
* extrapolation goes level by level until two diagonals agree within a
* tolerance, a level from the sixth on, or its levels are spent, no_convergence
* (S701, S702). A bound that is not finite gives a NaN, as an integrand's NaN
* does: the arithmetic's errors are values (S703).
*   THE DERIVATIVE AT A POINT is a difference over the same program: central,
* forward or backward, of a step chosen for the type and the point and made
* exact in it, or Ridders' extrapolation of central differences, the best of
* its table (S704). Where the symbolic derivative (derivative.hpp) exists,
* evaluating it is the exact way; this is the way for any term.
*   ERRORS. The compiled term's, as the typed fold would give them, and
* unbound_variable for a variable other than the one integrated or
* differentiated that the bindings do not give, the first the fold reads;
* no_convergence where Romberg's levels are spent.
*   STEPS. Step 26 (4b) filled both entries, chunk 99; until then each
* answered expr_status::not_yet.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose handle's integrate and derivative_at call
* it. expr_integrate<T>(term, name, a, b) and expr_derivative_at<T>(term,
* name, x) compute a definite integral and a derivative at a point in float,
* double or long double; bindings give the term's other variables, and an
* expr_quadrature, or expr_quadrature_options and expr_difference_options
* (numeric_options.hpp), choose how.
*
* OPTIONS
* -------
*   numeric_options.hpp's: a definite integral's rule, subintervals, levels
* and tolerance; a derivative at a point's difference and step.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) section 2 is the language's own source's alone. cfg_expr.h's
* D_CFG_MATH_EXPR_QUADRATURE* and D_CFG_MATH_EXPR_DIFFERENCE give the options
* made by default (numeric_options.hpp). It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/numeric.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRIES
    -----------
    1.  An integral, and a derivative at a point
         1.  expr_integrate_as
             expr_derivative_as
         2.  expr_integrate<Type>
         3.  expr_derivative_at<Type>
2.  NUMERIC CALCULUS
    ----------------
    1.  The integrand
         1.  expr_numeric_function
         2.  expr_numeric_function_of
    2.  The rules
         1.  expr_trapezoid_in
         2.  expr_simpson_in
         3.  expr_gauss5_points
         4.  expr_gauss_legendre5_in
         5.  expr_romberg_in
    3.  The differences
         1.  expr_scale_of
         2.  expr_difference_in
         3.  expr_ridders_in
    4.  The entries' work
         1.  expr_integrate_as
         2.  expr_derivative_as
*/

#ifndef DJINTERP_MATH_EXPR_NUMERIC_HPP
#define DJINTERP_MATH_EXPR_NUMERIC_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./evaluate.hpp"                    // expr_bindings
#include "./expr_common.hpp"                 // expr_result, expr_floating
#include "./numeric_options.hpp"             // expr_quadrature_options, ...
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRIES
//==============================================================================

// 1.1    An integral, and a derivative at a point
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_integrate_as, expr_derivative_as
    //   functions: the work of 1.1.2's entries and of 1.1.3's, for a Type of
    // the three, which section 2 defines.
    template<typename Type>
    expr_result<Type>
    expr_integrate_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings,
        const expr_quadrature_options& _options
    );

    template<typename Type>
    expr_result<Type>
    expr_derivative_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _point,
        const expr_bindings&           _bindings,
        const expr_difference_options& _options
    );

NS_END  // internal

// 1.1.2
// expr_integrate<Type>
/**
 * @brief The definite integral of a term in a variable, in float, double or
 *        long double.
 *
 * @param[in] _term      the integrand.
 * @param[in] _variable  the variable of integration; a binding of it is
 *                       passed over.
 * @param[in] _from      the lower bound.
 * @param[in] _to        the upper bound; below _from, the integral is the
 *                       negative of the one from _to to _from.
 * @param[in] _bindings  the values of the integrand's other variables.
 * @param[in] _options   the rule, its subintervals, Romberg's levels and
 *                       tolerance.
 * @return the integral from _from to _to; a NaN where a bound is not finite
 *         or the integrand is a NaN at a point the rule takes; or the
 *         compiled term's error, unbound_variable for another variable no
 *         binding gives, or no_convergence where Romberg's levels are spent.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_integrate(
    const expr_term&               _term,
    const std::string&             _variable,
    Type                           _from,
    Type                           _to,
    const expr_bindings&           _bindings = expr_bindings(),
    const expr_quadrature_options& _options  = expr_quadrature_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_integrate<Type>: Type is float, double or long "
                    "double.");

    return internal::expr_integrate_as<Type>(_term,
                                             _variable,
                                             _from,
                                             _to,
                                             _bindings,
                                             _options);
}

/**
 * @brief The definite integral of a term in a variable by a rule, the rest
 *        of the options as made by default.
 *
 * @param[in] _term      the integrand.
 * @param[in] _variable  the variable of integration; a binding of it is
 *                       passed over.
 * @param[in] _from      the lower bound.
 * @param[in] _to        the upper bound.
 * @param[in] _bindings  the values of the integrand's other variables.
 * @param[in] _rule      the rule; its subintervals, levels and tolerance
 *                       as expr_quadrature_options makes them by default.
 * @return as the entry taking options gives it.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_integrate(
    const expr_term&     _term,
    const std::string&   _variable,
    Type                 _from,
    Type                 _to,
    const expr_bindings& _bindings,
    expr_quadrature      _rule
)
{
    return expr_integrate<Type>(_term,
                                _variable,
                                _from,
                                _to,
                                _bindings,
                                expr_quadrature_options(_rule));
}

// 1.1.3
// expr_derivative_at<Type>
/**
 * @brief The derivative of a term by a variable at a point, numerically,
 *        in float, double or long double.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable; a binding of it is passed over.
 * @param[in] _point     the point.
 * @param[in] _bindings  the values of the term's other variables.
 * @param[in] _options   the difference and its step.
 * @return the derivative at _point, a NaN where the term is one at a point
 *         the difference takes; or the compiled term's error, or
 *         unbound_variable for another variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_derivative_at(
    const expr_term&               _term,
    const std::string&             _variable,
    Type                           _point,
    const expr_bindings&           _bindings = expr_bindings(),
    const expr_difference_options& _options  = expr_difference_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_derivative_at<Type>: Type is float, double or long "
                    "double.");

    return internal::expr_derivative_as<Type>(_term,
                                              _variable,
                                              _point,
                                              _bindings,
                                              _options);
}

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cmath>    // std::fabs, std::sqrt, std::cbrt, std::pow
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "./program.hpp"  // expr_compile, expr_variables

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  NUMERIC CALCULUS
//==============================================================================

// 2.1    The integrand
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_numeric_function
    //   struct: a term compiled for Type, as a function of one variable: the
    // program, and the values of its slots, the variable's first, the
    // others bound. Called at a point, it runs the program there.
    template<typename Type>
    struct expr_numeric_function
    {
        expr_program<Type> program;
        std::vector<Type>  slots;

        Type
        operator()(
            Type _point
        )
        {
            slots[0] = _point;

            return program.run(slots.data());
        }
    };

    // 2.1.2
    // expr_numeric_function_of
    //   function: _term as a function of _variable in Type, its other
    // variables bound by _bindings, as the typed fold binds them; or the
    // compiler's error, or unbound_variable for the first other variable,
    // in the fold's order, no binding gives.
    template<typename Type>
    expr_result<expr_numeric_function<Type> >
    expr_numeric_function_of(
        const expr_term&     _term,
        const std::string&   _variable,
        const expr_bindings& _bindings
    )
    {
        typedef expr_numeric_function<Type> function;

        const std::vector<std::string> read  = expr_variables(_term);
        std::vector<std::string>       names(1, _variable);

        // the variable's slot first, then the others, in the fold's order
        for (std::size_t i = 0; i < read.size(); ++i)
        {
            if (read[i] != _variable)
            {
                names.push_back(read[i]);
            }
        }

        expr_result<expr_program<Type> > compiled =
            expr_compile<Type>(_term, names);

        if (compiled.is_err())
        {
            return err<function, expr_error>(compiled.error());
        }

        function made;

        made.program = compiled.value();
        made.slots.assign(names.size(), expr_typed<Type>::nan());

        // the others' values, as the fold takes them
        for (std::size_t i = 1; i < names.size(); ++i)
        {
            const value* bound = _bindings.find(names[i]);

            if (bound == D_NULLPTR)
            {
                return err<function, expr_error>(expr_unbound(names[i]));
            }

            made.slots[i] = expr_typed<Type>::bound(*bound);
        }

        return ok<function, expr_error>(made);
    }

NS_END  // internal

// 2.2    The rules
//------------------------------------------------------------------------------
// calculus/integration.hpp's rules, in Type: the same operations in the
// same order, so that in double, evaluated as double, each gives that
// header's bits. The x87 keeps a sum wider than double where the compiler
// chooses, so there Gauss and Legendre's can differ in the last place.
NS_INTERNAL

    // 2.2.1
    // expr_trapezoid_in
    //   function: the composite trapezoidal rule over _n subintervals, at
    // least one, of [_a, _b].
    template<typename Type, typename Function>
    Type
    expr_trapezoid_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _n
    )
    {
        const std::size_t n   = ( (_n < 1) ? 1 : _n );
        const Type        h   = (_b - _a) / static_cast<Type>(n);
        Type              sum = Type(0.5) * (_f(_a) + _f(_b));

        for (std::size_t i = 1; i < n; ++i)
        {
            sum += _f(_a + static_cast<Type>(i) * h);
        }

        return sum * h;
    }

    // 2.2.2
    // expr_simpson_in
    //   function: the composite Simpson's rule over _n subintervals, at
    // least two, made even.
    template<typename Type, typename Function>
    Type
    expr_simpson_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _n
    )
    {
        std::size_t n = ( (_n < 2) ? 2 : _n );

        n += ( (n % 2 != 0) ? 1 : 0 );

        const Type h   = (_b - _a) / static_cast<Type>(n);
        Type       sum = _f(_a) + _f(_b);

        for (std::size_t i = 1; i < n; ++i)
        {
            const Type w = ( (i % 2 != 0) ? Type(4.0) : Type(2.0) );

            sum += w * _f(_a + static_cast<Type>(i) * h);
        }

        return sum * h / Type(3.0);
    }

    // 2.2.3
    // expr_gauss5_points
    //   struct: Gauss and Legendre's five points and weights in Type:
    // integration.hpp's double literals in float and double, each rounded
    // to float once from double in float; long double's to its own
    // precision.
    template<typename Type>
    struct expr_gauss5_points
    {
        static Type x1() { return Type(0.906179845938663992797627); }
        static Type x2() { return Type(0.538469310105683091036314); }
        static Type w1() { return Type(0.236926885056189087514264); }
        static Type w2() { return Type(0.478628670499366468041292); }
        static Type w3() { return Type(0.568888888888888888888889); }
    };

    template<>
    struct expr_gauss5_points<long double>
    {
        static long double x1() { return 0.906179845938663992797627L; }
        static long double x2() { return 0.538469310105683091036314L; }
        static long double w1() { return 0.236926885056189087514264L; }
        static long double w2() { return 0.478628670499366468041292L; }
        static long double w3() { return 0.568888888888888888888889L; }
    };

    // 2.2.4
    // expr_gauss_legendre5_in
    //   function: Gauss and Legendre's rule at five points on [_a, _b],
    // exact for a polynomial of degree 9: integration.hpp's sum, from 0,
    // each weighted point added in order, then times the half-width.
    template<typename Type, typename Function>
    Type
    expr_gauss_legendre5_in(
        Function& _f,
        Type      _a,
        Type      _b
    )
    {
        typedef expr_gauss5_points<Type> at;

        const Type mid  = Type(0.5) * (_a + _b);
        const Type half = Type(0.5) * (_b - _a);
        Type       sum  = Type(0.0);

        sum = sum + at::w1() * _f(mid + half * -at::x1());
        sum = sum + at::w2() * _f(mid + half * -at::x2());
        sum = sum + at::w3() * _f(mid + half * Type(0.0));
        sum = sum + at::w2() * _f(mid + half * at::x2());
        sum = sum + at::w1() * _f(mid + half * at::x1());

        return half * sum;
    }

    // 2.2.5
    // expr_romberg_in
    //   function: Romberg's extrapolation of the trapezoidal rule on
    // [_a, _b], level by level to _levels, each row as integration.hpp's
    // romberg makes it, into _answer. From the sixth level on, or at the
    // last where there are fewer, a level whose diagonal agrees with the
    // last's within _tolerance of the greater of its magnitude and the
    // integral of the integrand's magnitude ends it;
    // _tolerance below 0 takes every level, as romberg<Levels> does. A
    // diagonal that is not finite ends it too, a NaN or an infinity the
    // answer. False where the levels are spent unconverged.
    template<typename Type, typename Function>
    bool
    expr_romberg_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _levels,
        Type        _tolerance,
        Type&       _answer
    )
    {
        const std::size_t levels = ( (_levels < 2) ? 2 : _levels );
        const std::size_t first  = ( (levels > 6) ? 5 : levels - 1 );
        std::vector<Type> row(levels, Type(0.0));
        std::vector<Type> prev(levels, Type(0.0));
        const Type        fa = _f(_a);
        const Type        fb = _f(_b);
        Type              h  = _b - _a;
        Type              sizes = Type(0.5) * h * (std::fabs(fa) +
                                                   std::fabs(fb));

        prev[0] = Type(0.5) * h * (fa + fb);

        for (std::size_t k = 1; k < levels; ++k)
        {
            const std::size_t points =
                static_cast<std::size_t>(1) << (k - 1);
            Type              acc    = Type(0.0);
            Type              size   = Type(0.0);

            h *= Type(0.5);

            // the new midpoints
            for (std::size_t i = 1; i <= points; ++i)
            {
                const Type y = _f(_a + static_cast<Type>(2 * i - 1) * h);

                acc  += y;
                size += std::fabs(y);
            }

            row[0] = Type(0.5) * prev[0] + h * acc;
            sizes  = Type(0.5) * sizes + std::fabs(h) * size;

            Type factor = Type(1.0);

            // Richardson's extrapolation across the row
            for (std::size_t j = 1; j <= k; ++j)
            {
                factor *= Type(4.0);
                row[j]  = row[j - 1] +
                          (row[j - 1] - prev[j - 1]) / (factor - Type(1.0));
            }

            const Type change = std::fabs(row[k] - prev[k - 1]);
            const Type scale  = ( (std::fabs(row[k]) > sizes)
                                      ? std::fabs(row[k])
                                      : sizes );

            for (std::size_t j = 0; j <= k; ++j)
            {
                prev[j] = row[j];
            }

            // a NaN or an infinity: the arithmetic's own answer
            if (!(std::fabs(row[k]) <= (std::numeric_limits<Type>::max)()))
            {
                _answer = row[k];

                return true;
            }

            // two diagonals agree, from the sixth level on, or at the last
            // where there are fewer
            if ( (_tolerance >= Type(0.0))  &&
                 (k >= first)               &&
                 (change <= _tolerance * scale) )
            {
                _answer = row[k];

                return true;
            }
        }

        _answer = prev[levels - 1];

        return (_tolerance < Type(0.0));
    }

NS_END  // internal

// 2.3    The differences
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // expr_scale_of
    //   function: the greater of 1 and _x's magnitude, by which a step is
    // made to the point.
    template<typename Type>
    Type
    expr_scale_of(
        Type _x
    )
    {
        return ( (std::fabs(_x) > Type(1.0)) ? std::fabs(_x) : Type(1.0) );
    }

    // 2.3.2
    // expr_difference_in
    //   function: the central, forward or backward difference of _f at _x,
    // its step _step where it is above 0, else the type's epsilon's cube
    // root (central) or square root times the point's scale; each step made
    // exact in Type, the distance between the points the difference takes.
    template<typename Type, typename Function>
    Type
    expr_difference_in(
        Function&       _f,
        Type            _x,
        expr_difference _method,
        Type            _step
    )
    {
        const Type epsilon = std::numeric_limits<Type>::epsilon();
        const Type scale   = expr_scale_of(_x);

        // central: the points x - h and x + h
        if (_method == expr_difference::central)
        {
            const Type h     = ( (_step > Type(0.0))
                                     ? _step
                                     : std::cbrt(epsilon) * scale );
            const Type above = _x + h;
            const Type below = _x - h;

            return (_f(above) - _f(below)) / (above - below);
        }

        const Type h = ( (_step > Type(0.0)) ? _step
                                             : std::sqrt(epsilon) * scale );

        // forward: x and x + h
        if (_method == expr_difference::forward)
        {
            const Type above = _x + h;

            return (_f(above) - _f(_x)) / (above - _x);
        }

        const Type below = _x - h;

        // backward: x - h and x
        return (_f(_x) - _f(below)) / (_x - below);
    }

    // 2.3.3
    // expr_ridders_in
    //   function: Ridders' extrapolation of central differences of _f at
    // _x: ten steps, the first _step where it is above 0, else an eighth of
    // the point's scale, each the last over 1.4; Neville's table of their
    // differences, extrapolated; the entry of least error estimate, until
    // the error grows past twice the least.
    template<typename Type, typename Function>
    Type
    expr_ridders_in(
        Function& _f,
        Type      _x,
        Type      _step
    )
    {
        const std::size_t ntab   = 10;
        const Type        con    = Type(1.4);
        const Type        con2   = con * con;
        const Type        safe   = Type(2.0);
        Type              h      = ( (_step > Type(0.0))
                                         ? _step
                                         : expr_scale_of(_x) / Type(8.0) );
        std::vector<Type> table(ntab * ntab, Type(0.0));
        Type              error  = (std::numeric_limits<Type>::max)();
        Type              answer = Type(0.0);

        table[0] = (_f(_x + h) - _f(_x - h)) / (Type(2.0) * h);
        answer   = table[0];

        for (std::size_t i = 1; i < ntab; ++i)
        {
            Type factor = con2;

            h               /= con;
            table[i * ntab]  = (_f(_x + h) - _f(_x - h)) / (Type(2.0) * h);

            // each order of the extrapolation
            for (std::size_t j = 1; j <= i; ++j)
            {
                const Type next  = (table[i * ntab + j - 1] * factor -
                                    table[(i - 1) * ntab + j - 1]) /
                                   (factor - Type(1.0));
                const Type left  = std::fabs(next -
                                             table[i * ntab + j - 1]);
                const Type right = std::fabs(next -
                                             table[(i - 1) * ntab + j - 1]);
                const Type guess = ( (left > right) ? left : right );

                table[i * ntab + j]  = next;
                factor              *= con2;

                if (guess <= error)
                {
                    error  = guess;
                    answer = next;
                }
            }

            // the error grown past twice the least: no better entry follows
            if (std::fabs(table[i * ntab + i] -
                          table[(i - 1) * ntab + i - 1]) >= safe * error)
            {
                break;
            }
        }

        return answer;
    }

NS_END  // internal

// 2.4    The entries' work
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.4.1
    // expr_integrate_as
    //   function: 1.1.1's, defined.
    template<typename Type>
    expr_result<Type>
    expr_integrate_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings,
        const expr_quadrature_options& _options
    )
    {
        expr_result<expr_numeric_function<Type> > made =
            expr_numeric_function_of<Type>(_term, _variable, _bindings);

        // the term's error, or an unbound variable's
        if (made.is_err())
        {
            return err<Type, expr_error>(made.error());
        }

        expr_numeric_function<Type> f     = made.value();
        const Type                  limit =
            (std::numeric_limits<Type>::max)();

        // a bound not finite: a NaN
        if ( (!(std::fabs(_from) <= limit)) ||
             (!(std::fabs(_to) <= limit)) )
        {
            return ok<Type, expr_error>(std::numeric_limits<Type>::quiet_NaN());
        }

        // the rule
        switch (_options.rule)
        {
            case expr_quadrature::trapezoid:
                return ok<Type, expr_error>(
                    expr_trapezoid_in(f, _from, _to, _options.subintervals));

            case expr_quadrature::simpson:
                return ok<Type, expr_error>(
                    expr_simpson_in(f, _from, _to, _options.subintervals));

            case expr_quadrature::gauss_legendre5:
                return ok<Type, expr_error>(
                    expr_gauss_legendre5_in(f, _from, _to));

            case expr_quadrature::romberg:
            default:
                break;
        }

        const Type tolerance =
            ( (_options.tolerance == 0.0L)
                  ? std::pow(Type(2.0),
                             -Type(3 * std::numeric_limits<Type>::digits) /
                                 Type(4.0))
                  : static_cast<Type>(_options.tolerance) );
        Type       answer    = Type(0.0);

        // Romberg's: converged, or its levels spent
        if (!expr_romberg_in(f, _from, _to, _options.levels, tolerance,
                             answer))
        {
            return err<Type, expr_error>(
                expr_error(expr_status::no_convergence,
                           expr_no_offset,
                           "expr_integrate<Type>: Romberg's extrapolation did "
                           "not converge in " +
                               std::to_string(_options.levels) + " levels"));
        }

        return ok<Type, expr_error>(answer);
    }

    // 2.4.2
    // expr_derivative_as
    //   function: 1.1.1's, defined.
    template<typename Type>
    expr_result<Type>
    expr_derivative_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _point,
        const expr_bindings&           _bindings,
        const expr_difference_options& _options
    )
    {
        expr_result<expr_numeric_function<Type> > made =
            expr_numeric_function_of<Type>(_term, _variable, _bindings);

        // the term's error, or an unbound variable's
        if (made.is_err())
        {
            return err<Type, expr_error>(made.error());
        }

        expr_numeric_function<Type> f    = made.value();
        const Type                  step = static_cast<Type>(_options.step);

        return ok<Type, expr_error>(
            ( (_options.method == expr_difference::ridders)
                  ? expr_ridders_in(f, _point, step)
                  : expr_difference_in(f, _point, _options.method, step) ));
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_NUMERIC_HPP
