/*******************************************************************************
* djinterp [math]                                        antiderivative_form.hpp
*
* The forms an antiderivative is found in (antiderivative_rule.hpp): a term
* read as a sum of products (limit_form.hpp), their calculus, and polynomials
* in the variable. antiderivative_writer.hpp writes a form back as a term.
*   A TERM READ. Numbers, named constants and the caller's other variables; + -
* * / and powers; the exponential, the logarithms, the circular and hyperbolic
* functions and their inverses; sqrt, cbrt, hypot and pow; and of a real
* argument abs, sign, min and max. Each is taken by the rules of principal
* values alone: sqrt(x ^ 2) is x only where x is known above 0, and x ^ a x ^ b
* is x ^ (a + b). A part that does not read the variable, and that no rule takes
* apart, is a number of its own.
*   CUBE ROOTS. cbrt is a real number's real root, and x ^ (1/3) the principal
* one, which below 0 is another. Either is x to a third here, and written as the
* integrand has it; both of one number, or a root of cbrt's, are refused unless
* it is known above 0. A square root goes with either.
*   TWO LOGARITHMS. The one a text has, log(u), is that function. One an
* integral makes, of u' / u, is any function of that derivative: it is taken
* apart by u's factors, and its constants dropped. So is an arctangent an
* integral makes, which of a tangent is its argument.
*   SUMS OF OTHER VARIABLES. What stands beneath is read factor by factor, and
* a sum there that is a power of another is that one's: a^2 - 2 a b + b^2 is (a
* - b)^2 (base_of_power). What such a sum divides, or what divides it, cancels
* (reduced), by division in one of its variables.
*   NOTHING. A form is 0 where what it divides by, multiplied out, leaves no
* product: so of two forms of one function by the rules of fractions, of roots,
* and of a square of a cosine. Two that are equal by another identity are not
* known to be.
*   STEPS. Step 28 (4d) made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: antiderivative_rule.hpp computes in it.
*
* OPTIONS
* -------
*   expr_antiderivative_options (antiderivative_options.hpp): how a logarithm an
* integral makes is written, and the steps an antiderivative may take.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_form.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POLYNOMIALS AND FUNCTIONS
    -------------------------
    1.  expr_form_polynomial
        expr_form_divisor
        expr_form_fraction
    2.  expr_form_function
2.  THE FORMS
    ---------
    1.  expr_calculus
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_FORM_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_FORM_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <algorithm>  // std::find, std::lower_bound
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <memory>     // std::shared_ptr
#include <string>     // std::string
#include <utility>    // std::swap
#include <vector>     // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax, dj_rational
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./antiderivative_options.hpp"   // expr_antiderivative_options
#include "./arithmetic.hpp"               // expr_whole_power, expr_gcd
#include "./binder.hpp"                   // expr_holds_variable
#include "./domain.hpp"                   // expr_known_real, ...
#include "./limit_form.hpp"               // expr_forms
#include "./operator.hpp"                 // expr_op, expr_op_kind
#include "./simplify.hpp"                 // expr_holds_matrix, ...
#include "./term.hpp"                     // expr_term


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  POLYNOMIALS AND FUNCTIONS
//==============================================================================

    // 1.1
    // expr_form_polynomial, expr_form_divisor, expr_form_fraction
    //   types: a polynomial in the variable, its coefficients forms that do not
    // vary, from that of x^0 up, the last not 0 and none for 0; one that
    // divides, and how often; and a polynomial over a product of such.
    typedef std::vector<expr_form> expr_form_polynomial;

    struct expr_form_divisor
    {
        expr_form_polynomial of;
        std::size_t          times;
    };

    struct expr_form_fraction
    {
        expr_form_polynomial           over;
        std::vector<expr_form_divisor> under;
    };

    // 1.2
    // expr_form_function
    //   enum: which function a kernel of kind call is: the inverse functions
    // but the arctangent, and the logarithm and the arctangent an integral
    // makes (the banner's).
    enum class expr_form_function
    {
        asin      = 1,
        acos      = 2,
        asinh     = 3,
        acosh     = 4,
        atanh     = 5,
        made_log  = 6,
        made_atan = 7
    };


//==============================================================================
// 2.  THE FORMS
//==============================================================================

    // 2.1
    // expr_calculus
    //   class: the forms of one integrand in one variable. What a rule does not
    // know it loses: lost() is then true until found_again, and the answer to
    // be read no more.
    class expr_calculus
        : public expr_forms
    {
    public:
        typedef expr_form_polynomial polynomial;

        // the greatest whole power of a sum that varies multiplied out as it is
        // made; and of any sum, where that is asked
        static D_CONSTEXPR_VAR dj_math_imax most_expanded = 6;
        static D_CONSTEXPR_VAR dj_math_imax most_opened   = 40;

        // the integrand's variable _variable, the domains _declared's.
        expr_calculus(
            const expr_antiderivative_options& _options,
            const std::string&                 _variable,
            const expr_declarations&           _declared
        )
            : expr_forms(_options.steps),
              m_variable(_variable),
              m_declared(_declared),
              m_given(),
              m_options(_options),
              m_lost(false),
              m_values(false),
              m_reading(true),
              m_cube(false),
              m_cubes(false),
              m_cubed(),
              m_rooted(),
              m_unwound(false),
              m_raising(false),
              m_raised(0),
              m_by(1),
              m_instead()
        {
            m_roots = true;

            const expr_term x = expr_variable(_variable);

            variable_is(x,
                        expr_known_real(x, _declared),
                        expr_known_positive(x, _declared));
        }

        // lost, lose, found_again
        //   whether no rule had an answer; that none has; and lost no more,
        // unless the steps allowed are spent.
        bool
        lost() const
        {
            return ( (m_lost) || (refused()) );
        }

        expr_form
        lose()
        {
            m_lost = true;

            return expr_form();
        }

        void
        found_again()
        {
            m_lost    = false;
            m_refused = ( (m_most != 0) && (m_steps > m_most) );

            return;
        }

        // ---- what a form is known to be --------------------------------

        // above
        //   whether _a is known to be a real number above 0: each product of
        // parts that are, or of real ones to an even power, and one of them
        // of the first alone.
        bool
        above(
            const expr_form& _a
        ) const
        {
            bool some = false;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product  = _a.products[i];
                bool                     strictly = true;

                if ( (product.coefficient < value(0)) ||
                     ( (product.exponent) && (!is_real(*product.exponent)) ) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of =
                        kernel(product.factors[j].kernel);
                    dj_math_imax            n  = 0;

                    if (of.positive)
                    {
                        continue;
                    }

                    if ( (!of.real)                         ||
                         (!product.factors[j].power.to(n))  ||
                         (n % 2 != 0) )
                    {
                        return false;
                    }

                    strictly = false;
                }

                some = ( (some) || (strictly) );
            }

            return some;
        }

        // is_real
        //   whether _a is known to be a real number: each part of it, a power
        // that is not whole of one above 0.
        bool
        is_real(
            const expr_form& _a
        ) const
        {
            std::vector<bool> seen;

            return is_real(_a, seen);
        }

        bool
        is_real(
            const expr_form&   _a,
            std::vector<bool>& _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent)                  &&
                     (new_to(_seen, *product.exponent))  &&
                     (!is_real(*product.exponent, _seen)) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of =
                        kernel(product.factors[j].kernel);
                    dj_math_imax            n  = 0;

                    if ( (!of.real) ||
                         ( (!of.positive) &&
                           (!product.factors[j].power.to(n)) ) )
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // is_one
        //   whether _a is the number 1.
        bool
        is_one(
            const expr_form& _a
        ) const
        {
            value x(0);

            return ( (rational(_a, x)) && (x == value(1)) );
        }

        // is_even
        //   whether the power _q is a whole number, and even.
        static bool
        is_even(
            const value& _q
        )
        {
            dj_math_imax n = 0;

            return ( (_q.to(n)) && (n % 2 == 0) );
        }

        // nothing
        //   whether _a is known to be 0: what it divides by, and each root and
        // cosine beneath, multiplied out (the banner's).
        bool
        nothing(
            expr_form _a
        )
        {
            _a = opened(_a, true);

            for (int round = 0; ( (!lost()) && (!_a.empty()) &&
                                  (round < 24) ); ++round)
            {
                std::size_t  at = 0;
                dj_math_imax n  = 0;

                // the first such part beneath, and its greatest power
                for (std::size_t i = 0; i < _a.products.size(); ++i)
                {
                    const std::vector<expr_form_factor>& factors =
                        _a.products[i].factors;

                    for (std::size_t j = 0; j < factors.size(); ++j)
                    {
                        const expr_form_kernel& of    =
                            kernel(factors[j].kernel);
                        const dj_math_imax      under =
                            -floor_of(factors[j].power);

                        if ( ( (is_sum(of))                         ||
                               (of.kind == expr_form_kind::cosine)  ||
                               (of.kind == expr_form_kind::cosh) )      &&
                             ( (n == 0) || (factors[j].kernel == at) )  &&
                             (under > n) )
                        {
                            at = factors[j].kernel;
                            n  = under;
                        }
                    }
                }

                if (n == 0)
                {
                    return false;
                }

                _a = times_kernel(_a, at, value(n));
            }

            return ( (!lost()) && (_a.empty()) );
        }

        // opened
        //   _a with the powers of sums e has the logarithms of multiplied out,
        // the whole ones to most_opened; and with _over each such sum's least
        // power, over all of _a, divided out of it first.
        expr_form
        opened(
            const expr_form& _a,
            bool             _over
        )
        {
            std::vector<std::size_t> logs;
            std::vector<value>       least;
            expr_form                sum;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                logarithms_in(_a.products[i], logs);
            }

            if (logs.empty())
            {
                return _a;
            }

            for (std::size_t j = 0; j < logs.size(); ++j)
            {
                value most(0);

                for (std::size_t i = 0; i < _a.products.size(); ++i)
                {
                    const value of = multiple_of_log(_a.products[i], logs[j]);

                    most = ( ( (i == 0) || (of < most) ) ? of : most );
                }

                least.push_back( (_over) ? most : value(0) );
            }

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                expr_form_product product = _a.products[i];
                expr_form         by      = number(value(1));

                for (std::size_t j = 0; j < logs.size(); ++j)
                {
                    const value  of   = multiple_of_log(product, logs[j]);
                    const value  left_ = of - least[j];
                    dj_math_imax n    = 0;

                    if (of == value(0) && (left_ == value(0)) )
                    {
                        continue;
                    }

                    // the logarithm's multiple out of e's argument
                    expr_form rest = scaled(of_kernel(logs[j], value(1)),
                                            -of);

                    rest = ( (product.exponent)
                                 ? plus(*product.exponent, rest)
                                 : rest );

                    product.exponent.reset();

                    if (!rest.empty())
                    {
                        product.exponent = argument(rest);
                    }

                    if ( (left_.to(n)) && (n > most_opened) )
                    {
                        return _a;
                    }

                    by = times(by, ( (left_.to(n)) && (n > 0) )
                                       ? whole_power(kernel(logs[j]).form, n)
                                       : power(kernel(logs[j]).form, left_));
                }

                sum = plus(sum, times(of_product(product), by));
            }

            return sum;
        }

        // logarithms_in, multiple_of_log
        //   the logarithms e's argument in the product _a has a rational
        // multiple of, added to _logs; and that multiple of the logarithm _log,
        // 0 for none.
        void
        logarithms_in(
            const expr_form_product&  _a,
            std::vector<std::size_t>& _logs
        ) const
        {
            for (std::size_t i = 0;
                 ( (_a.exponent) && (i < _a.exponent->products.size()) ); ++i)
            {
                const expr_form_product& product = _a.exponent->products[i];

                if ( (!product.exponent) && (product.factors.size() == 1)  &&
                     (product.factors[0].power == value(1))                &&
                     (kernel(product.factors[0].kernel).kind ==
                          expr_form_kind::log)                             &&
                     (std::find(_logs.begin(), _logs.end(),
                                product.factors[0].kernel) == _logs.end()) )
                {
                    _logs.push_back(product.factors[0].kernel);
                }
            }

            return;
        }

        value
        multiple_of_log(
            const expr_form_product& _a,
            std::size_t              _log
        ) const
        {
            for (std::size_t i = 0;
                 ( (_a.exponent) && (i < _a.exponent->products.size()) ); ++i)
            {
                const expr_form_product& product = _a.exponent->products[i];

                if ( (!product.exponent) && (product.factors.size() == 1)  &&
                     (product.factors[0].power == value(1))                &&
                     (product.factors[0].kernel == _log) )
                {
                    return product.coefficient;
                }
            }

            return value(0);
        }

        // ---- a form taken apart ----------------------------------------

        // parted
        //   the product _a as what does not vary, written to _constant, times
        // what does, to _varying, of the coefficient 1.
        void
        parted(
            const expr_form_product& _a,
            expr_form&               _constant,
            expr_form_product&       _varying
        ) const
        {
            expr_form_product constant(_a.coefficient);

            _varying = expr_form_product(value(1));

            if (_a.exponent)
            {
                ( (varies(*_a.exponent)) ? _varying
                                         : constant ).exponent = _a.exponent;
            }

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                ( (kernel(_a.factors[i].kernel).varies)
                      ? _varying
                      : constant ).factors.push_back(_a.factors[i]);
            }

            _constant = of_product(constant);

            return;
        }

        // leading
        //   the place among _a's products of the one whose sign is taken for
        // _a's: the first of the variable's greatest power; or of none, the
        // first that grows, an exponential or a root, before a number, as 1 is
        // before what a sine or a cosine bounds.
        std::size_t
        leading(
            const expr_form& _a
        ) const
        {
            std::size_t at    = 0;
            bool        grows = false;
            value       most(0);

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];
                const value              power   = power_of(product, 0);
                bool                     more    =
                    ( (product.exponent) && (varies(*product.exponent)) );

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of =
                        kernel(product.factors[j].kernel);

                    more = ( (more) ||
                             ( (of.varies)                          &&
                               (of.kind != expr_form_kind::sine)    &&
                               (of.kind != expr_form_kind::cosine)  &&
                               (product.factors[j].power > value(0)) ) );
                }

                if ( (i == 0) || (power > most) ||
                     ( (power == most) && (more) && (!grows) ) )
                {
                    at    = i;
                    most  = power;
                    grows = more;
                }
            }

            return at;
        }

        // is_below
        //   whether _a is written with a minus before it: a number whose value
        // is known by its sign, any other form by its leading product's.
        bool
        is_below(
            const expr_form& _a
        ) const
        {
            if (_a.empty())
            {
                return false;
            }

            const int sign = ( ( (_a.products.size() > 1) &&
                                 (!varies(_a)) && (!open(_a)) )
                                   ? sign_of_number(_a)
                                   : 0 );

            return ( (sign == 0)
                         ? (_a.products[leading(_a)].coefficient < value(0))
                         : (sign < 0) );
        }

        // content
        //   the greatest number that leaves _a's coefficients whole, above 0,
        // or with _signed of _a's sign.
        value
        content(
            const expr_form& _a,
            bool             _signed
        ) const
        {
            dj_rational by = { 0, 1 };

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                dj_rational q = { 0, 1 };

                static_cast<void>(_a.products[i].coefficient.to(q));

                const dj_math_imax num = ( (q.num < 0) ? -q.num : q.num );

                by.num = ( (i == 0) ? num : expr_gcd(by.num, num) );

                // the least common denominator, or none a word holds
                const dj_math_imax more = q.den / expr_gcd(by.den, q.den);

                if (by.den > (static_cast<dj_math_imax>(1) << 62) / more)
                {
                    return value(1);
                }

                by.den *= more;
            }

            const value size = value::ratio(by.num, by.den);

            return ( ( (_signed) && (is_below(_a)) ) ? -size : size );
        }

        // apart
        //   _a as _common, a product, times what is returned: its content, and
        // the least power of each kernel, 0 where a product does not hold it;
        // with _whole false only what may leave a power that is not whole, a
        // number above 0 and kernels that are. Of 0, as a form is once the
        // steps are spent, 1 and 0.
        expr_form
        apart(
            const expr_form&   _a,
            bool               _whole,
            expr_form_product& _common
        )
        {
            if (_a.empty())
            {
                _common = expr_form_product(value(1));

                return _a;
            }

            const std::shared_ptr<const expr_form_argument> first =
                _a.products[0].exponent;
            std::vector<std::size_t>                        held;
            bool                                            raised = true;

            _common = expr_form_product(content(_a, _whole));

            // each kernel, in the list's order
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                raised = ( (raised) && (_a.products[i].exponent) );

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const std::vector<std::size_t>::iterator at =
                        std::lower_bound(held.begin(), held.end(),
                                         factors[j].kernel);

                    if ( (at == held.end()) || (*at != factors[j].kernel) )
                    {
                        held.insert(at, factors[j].kernel);
                    }
                }
            }

            // its least power
            for (std::size_t i = 0; i < held.size(); ++i)
            {
                value least(0);

                for (std::size_t j = 0; j < _a.products.size(); ++j)
                {
                    const value power = power_of(_a.products[j], held[i]);

                    least = ( ( (j == 0) || (power < least) ) ? power
                                                              : least );
                }

                if ( (least != value(0)) &&
                     ( (_whole) || (kernel(held[i]).positive) ) )
                {
                    const expr_form_factor factor = { held[i], least };

                    _common.factors.push_back(factor);
                }
            }

            // an exponential in each of them
            if ( (raised) && ( (_whole) || (is_real(*first)) ) )
            {
                _common.exponent = first;
            }

            return over_product(_a, _common);
        }

        // power_of
        //   the power of the kernel _kernel in the product _a, 0 for none.
        static value
        power_of(
            const expr_form_product& _a,
            std::size_t              _kernel
        )
        {
            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                if (_a.factors[i].kernel == _kernel)
                {
                    return _a.factors[i].power;
                }
            }

            return value(0);
        }

        // drop_kernel
        //   the product _a without the kernel _i.
        static void
        drop_kernel(
            expr_form_product& _a,
            std::size_t        _i
        )
        {
            for (std::size_t j = 0; j < _a.factors.size(); ++j)
            {
                if (_a.factors[j].kernel == _i)
                {
                    _a.factors.erase(_a.factors.begin() +
                                     static_cast<std::ptrdiff_t>(j));

                    return;
                }
            }

            return;
        }

        // ---- functions of a form ---------------------------------------

        // power
        //   _a to the power _q, a rational number, by the rules of principal
        // values: a whole one multiplied out, to most_expanded, or beneath a
        // sum one kernel; of one that is not whole only what is above 0 taken
        // out of it.
        expr_form
        power(
            const expr_form& _a,
            const value&     _q
        )
        {
            dj_math_imax n     = 0;
            const bool   whole = _q.to(n);

            if (_q == value(0))
            {
                return number(value(1));
            }

            // 0, whose power below 0 is a pole; or past what is multiplied out
            if (_a.empty())
            {
                return ( (_q > value(0)) ? _a : lose() );
            }

            // a great one of a sum that varies as it stands, a logarithm's
            if ( (whole) && (n > 0) && (_a.products.size() > 1) )
            {
                return ( ( (n > most_expanded) && (varies(_a)) )
                             ? of_exponential(scaled(
                                   kernel_of(expr_form_kind::log, _a, 0),
                                   _q))
                             : ( (n <= most_opened) ? whole_power(_a, n)
                                                    : lose() ) );
            }

            expr_form_product common(value(1));
            const expr_form   rest = apart(_a, whole, common);
            expr_form         made;

            // the number, and the kernels taken out
            made = ( (whole)
                         ? number(expr_whole_power(common.coefficient, n))
                         : number_power(common.coefficient, _q) );

            if (common.exponent)
            {
                made = times(made, of_exponential(scaled(*common.exponent,
                                                         _q)));
            }

            for (std::size_t i = 0; i < common.factors.size(); ++i)
            {
                made = times(made, of_kernel(common.factors[i].kernel,
                                             common.factors[i].power * _q));
            }

            // what is left, which may have a common part of its own by now
            return ( ( (lost()) || (is_one(rest)) )
                         ? made
                         : times(made, ( (expr_form_order(rest, _a) == 0)
                                             ? power_of_rest(rest, _q, n)
                                             : power(rest, _q) )) );
        }

        // over
        //   _a / _b, _b not 0: of two sums one a multiple of the other, but for
        // their factors, those alone.
        expr_form
        over(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            if (_b.products.size() == 1)
            {
                return over_product(_a, _b.products[0]);
            }

            if ( (_a.products.size() > 1) &&
                 (_a.products.size() == _b.products.size()) )
            {
                expr_form_product up(value(1));
                expr_form_product down(value(1));
                const expr_form   a = apart(_a, true, up);
                const expr_form   b = apart(_b, true, down);

                if (expr_form_order(a, b) == 0)
                {
                    return over_product(of_product(up), down);
                }
            }

            return times(_a, power(_b, value(-1)));
        }

        // over_product
        //   _a over the product _b: each kernel's power taken from what each
        // product of _a has of it.
        expr_form
        over_product(
            const expr_form&         _a,
            const expr_form_product& _b
        )
        {
            expr_form made = scaled(_a, value(1) / _b.coefficient);

            for (std::size_t i = 0; i < _b.factors.size(); ++i)
            {
                made = times_kernel(made, _b.factors[i].kernel,
                                    -_b.factors[i].power);
            }

            return ( (_b.exponent)
                         ? times(made, of_exponential(scaled(*_b.exponent,
                                                             value(-1))))
                         : made );
        }

        // root
        //   a square root of _a, which does not vary: of a square its base,
        // whichever sign that has, and of a number below 0, or a product, im
        // times its opposite's; a sum whose value is not known as it is.
        expr_form
        root(
            const expr_form& _a
        )
        {
            if (_a.empty())
            {
                return _a;
            }

            expr_form_product common(value(1));
            const expr_form   rest  = apart(_a, true, common);
            const value       half  = value::ratio(1, 2);
            bool              below = (common.coefficient < value(0));
            expr_form         made  = number_power(
                (below) ? -common.coefficient : common.coefficient, half);
            expr_form         other;
            bool              turn  = false;

            // of a power of a sum half of it, and im for the opposite of one
            const dj_math_imax n = base_of_power(rest, other, turn);

            if (common.exponent)
            {
                made = times(made, of_exponential(scaled(*common.exponent,
                                                         half)));
            }

            for (std::size_t i = 0; i < common.factors.size(); ++i)
            {
                made = times(made, of_kernel(common.factors[i].kernel,
                                             common.factors[i].power * half));
            }

            below = ( ( (n % 2 == 0) && (turn) ) ? !below : below );

            // b - a^2 as well as a^2 - b
            if ( (n % 2 != 0) && (below) && (rest.products.size() > 1) &&
                 (open(rest)) )
            {
                return times(made, power_of_rest(scaled(rest, value(-1)),
                                                 half, 0));
            }

            if (below)
            {
                made = times(made, imaginary());
            }

            if (n % 2 == 0)
            {
                return times(made, whole_power(other, n / 2));
            }

            return ( (is_one(rest))
                         ? made
                         : times(made,
                                 (expr_form_order(rest, _a) != 0)
                                     ? root(rest)
                                     : ( (root_of_square(rest, other))
                                             ? other
                                             : power_of_rest(rest, half,
                                                             0) )) );
        }

        // exponential
        //   e to _a: a number times a logarithm in it a power of that
        // logarithm's argument, the rest e's argument.
        expr_form
        exponential(
            const expr_form& _a
        )
        {
            expr_form rest;
            expr_form made = number(value(1));

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (!product.exponent)                     &&
                     (product.factors.size() == 1)           &&
                     (product.factors[0].power == value(1))  &&
                     (kernel(product.factors[0].kernel).kind ==
                          expr_form_kind::log) )
                {
                    made = times(made,
                                 power(kernel(product.factors[0].kernel).form,
                                       product.coefficient));
                }
                else
                {
                    rest = plus(rest, of_product(product));
                }
            }

            return times(made, of_exponential(rest));
        }

        // is_primes
        //   whether _a is one product of a number above 0 and of primes' roots.
        bool
        is_primes(
            const expr_form& _a
        ) const
        {
            if ( (_a.products.size() != 1)  ||
                 (_a.products[0].exponent)  ||
                 (!(value(0) < _a.products[0].coefficient)) )
            {
                return false;
            }

            const std::vector<expr_form_factor>& factors =
                _a.products[0].factors;

            for (std::size_t i = 0; i < factors.size(); ++i)
            {
                if (kernel(factors[i].kernel).kind != expr_form_kind::prime)
                {
                    return false;
                }
            }

            return true;
        }

        // logarithm
        //   log(_a), as a text has it: of e to a real number that number, and
        // of a power from -1 to 1 the power times its base's.
        expr_form
        logarithm(
            const expr_form& _a
        )
        {
            if (_a.empty())
            {
                return lose();
            }

            if (is_one(_a))
            {
                return expr_form();
            }

            // of a number of primes' powers, theirs, where a value is asked
            if ( (m_values) && (is_primes(_a)) )
            {
                const expr_form_product& product = _a.products[0];
                expr_form                sum     =
                    number_logarithm(product.coefficient);

                for (std::size_t i = 0; i < product.factors.size(); ++i)
                {
                    sum = plus(sum,
                               scaled(kernel_of(
                                          expr_form_kind::log,
                                          of_kernel(product.factors[i].kernel,
                                                    value(1)), 0),
                                      product.factors[i].power));
                }

                return sum;
            }

            if ( (_a.products.size() == 1) &&
                 (_a.products[0].coefficient == value(1)) )
            {
                const expr_form_product& product = _a.products[0];

                if ( (product.factors.empty()) && (product.exponent) &&
                     (is_real(*product.exponent)) )
                {
                    return *product.exponent;
                }

                if ( (product.factors.size() == 1) && (!product.exponent) )
                {
                    const value q = product.factors[0].power;

                    if ( (q > value(-1)) && (q < value(1)) )
                    {
                        noted(product.factors[0].kernel, value(1), q);

                        return scaled(
                            logarithm(of_kernel(product.factors[0].kernel,
                                                value(1))),
                            q);
                    }
                }
            }

            return kernel_of(expr_form_kind::log, _a, 0);
        }

        // made_logarithm
        //   the logarithm of _a an integral makes, but for a constant: its
        // factors', added, each a kernel (the banner's).
        expr_form
        made_logarithm(
            const expr_form& _a
        )
        {
            expr_form sum;

            if ( (_a.empty()) || (!varies(_a)) )
            {
                return ( (_a.empty()) ? lose() : sum );
            }

            expr_form_product common(value(1));
            const expr_form   rest = apart(_a, true, common);

            if ( (common.exponent) && (varies(*common.exponent)) )
            {
                sum = *common.exponent;
            }

            // e to an angle, or to its opposite
            expr_form other;

            if (exponential_of_angle(rest, other))
            {
                return plus(made_logarithm(of_product(common)), other);
            }

            // the square of a cosine: twice its own
            if (square_of_other(rest, other))
            {
                sum = made_logarithm(of_product(common));

                return plus(sum, scaled(made_logarithm(other), value(2)));
            }

            for (std::size_t i = 0; i < common.factors.size(); ++i)
            {
                const expr_form_factor& factor = common.factors[i];

                // of what a sum's kernel is, its own factors
                if (kernel(factor.kernel).varies)
                {
                    const expr_form of = of_kernel(factor.kernel, value(1));

                    sum = plus(sum,
                               scaled( (is_sum(kernel(factor.kernel)))
                                           ? made_logarithm(of)
                                           : made(expr_form_function::made_log,
                                                  of),
                                       factor.power));
                }
            }

            return ( (varies(rest))
                         ? plus(sum, made(expr_form_function::made_log, rest))
                         : sum );
        }

        // made_arctangent
        //   the arctangent of _a an integral makes, but for a constant: a
        // tangent's its argument.
        expr_form
        made_arctangent(
            const expr_form& _a
        )
        {
            if (_a.products.size() == 1)
            {
                const expr_form_product& product = _a.products[0];

                if ( (product.factors.size() == 2)      &&
                     (!product.exponent)                &&
                     (product.coefficient == value(1))  &&
                     (product.factors[0].power +
                          product.factors[1].power ==
                      value(0)) )
                {
                    const expr_form_kernel& a =
                        kernel(product.factors[0].kernel);
                    const expr_form_kernel& b =
                        kernel(product.factors[1].kernel);
                    const bool              up =
                        ( (a.kind == expr_form_kind::sine)    &&
                          (b.kind == expr_form_kind::cosine)  &&
                          (product.factors[0].power == value(1)) );
                    const bool              down =
                        ( (a.kind == expr_form_kind::cosine)  &&
                          (b.kind == expr_form_kind::sine)    &&
                          (product.factors[1].power == value(1)) );

                    if ( ( (up) || (down) ) &&
                         (expr_form_order(a.form, b.form) == 0) )
                    {
                        return a.form;
                    }
                }

                // of 1 over what varies: its opposite's, but for a number
                bool beneath_ = false;
                bool above_   = ( (product.exponent) &&
                                  (varies(*product.exponent)) );

                for (std::size_t i = 0; i < product.factors.size(); ++i)
                {
                    if (kernel(product.factors[i].kernel).varies)
                    {
                        beneath_ = ( (beneath_) ||
                                     (product.factors[i].power < value(0)) );
                        above_   = ( (above_) ||
                                     (product.factors[i].power > value(0)) );
                    }
                }

                if ( (beneath_) && (!above_) )
                {
                    return scaled(made_arctangent(power(_a, value(-1))),
                                  value(-1));
                }
            }

            return made(expr_form_function::made_atan, _a);
        }

        // circular
        //   the sine or the cosine of _a, or by _kind the hyperbolic one; of a
        // multiple of pi exactly where it is one of those known; and as an
        // answer is put in terms of an inverse function's argument, of such a
        // function by that (circular_inverse).
        expr_form
        circular(
            expr_form_kind   _kind,
            const expr_form& _a
        )
        {
            const bool even = ( (_kind == expr_form_kind::cosine) ||
                                (_kind == expr_form_kind::cosh) );
            expr_form  known;

            // of 0
            if (_a.empty())
            {
                return number(value( (even) ? 1 : 0 ));
            }

            // of an argument below 0: its negative's
            if (is_below(_a))
            {
                const expr_form other = circular(_kind, scaled(_a, value(-1)));

                return ( (even) ? other : scaled(other, value(-1)) );
            }

            if ( ( (_kind == expr_form_kind::sine) ||
                   (_kind == expr_form_kind::cosine) )  &&
                 (!varies(_a))                          &&
                 (circular_known(_a, even, known)) )
            {
                return known;
            }

            return ( ( (m_unwound) && (circular_inverse(_kind, _a, known)) )
                         ? known
                         : kernel_of(_kind, _a, 0) );
        }

        // circular_inverse
        //   whether _a is an inverse function of a u, a circular one as _kind
        // is or a hyperbolic one, times a whole number n of 8 at most; and what
        // _kind is of it, to _out: sin(asin(u)) is u and cos(asin(u)) the
        // principal root of 1 - u^2, and of n times it by the sums of angles.
        bool
        circular_inverse(
            expr_form_kind   _kind,
            const expr_form& _a,
            expr_form&       _out
        )
        {
            typedef expr_form_function named;

            const expr_form one = number(value(1));
            dj_math_imax    n   = 0;

            if ( (_a.products.size() != 1) || (_a.products[0].exponent)  ||
                 (_a.products[0].factors.size() != 1)                    ||
                 (_a.products[0].factors[0].power != value(1))           ||
                 (!_a.products[0].coefficient.to(n))                     ||
                 (n < 1) || (n > 8) )
            {
                return false;
            }

            const expr_form_kernel of    =
                kernel(_a.products[0].factors[0].kernel);
            const bool             flat  =
                ( (_kind == expr_form_kind::sinh) ||
                  (_kind == expr_form_kind::cosh) );
            const named            which =
                ( (of.kind == expr_form_kind::atan)
                      ? named::made_atan
                      : ( (of.kind == expr_form_kind::call)
                              ? static_cast<named>(of.number)
                              : named::made_log ) );

            // the inverse of a function of that kind
            if (!( (flat) ? ( (which == named::asinh)  ||
                              (which == named::acosh)  ||
                              (which == named::atanh) )
                          : ( (which == named::asin)  ||
                              (which == named::acos)  ||
                              (which == named::made_atan) ) ))
            {
                return false;
            }

            // the sine and the cosine of one, or the hyperbolic ones
            const value half = value::ratio(1, 2);
            const bool  less = ( (which == named::asin)  ||
                                 (which == named::acos)  ||
                                 (which == named::atanh) );
            expr_form   s    = of.form;
            expr_form   c;

            if (which == named::acosh)
            {
                c = power(minus(s, one), half);
                c = times(c, power(plus(s, one), half));
            }
            else
            {
                c = power(plus(one, scaled(times(s, s),
                                           value( (less) ? -1 : 1 ))), half);
            }

            if ( (which == named::made_atan) || (which == named::atanh) )
            {
                c = power(c, value(-1));
                s = times(s, c);
            }

            if ( (which == named::acos) || (which == named::acosh) )
            {
                std::swap(s, c);
            }

            // of n of them, one after another
            expr_form up     = s;
            expr_form across = c;

            for (dj_math_imax i = 1; ( (!lost()) && (i < n) ); ++i)
            {
                const expr_form a = times(up, c);
                const expr_form b = times(across, s);
                const expr_form p = times(across, c);
                const expr_form q = times(up, s);

                up     = plus(a, b);
                across = ( (flat) ? plus(p, q) : minus(p, q) );
            }

            _out = ( ( (_kind == expr_form_kind::sine) ||
                       (_kind == expr_form_kind::sinh) ) ? up : across );

            return !lost();
        }

        // arctangent, made, signed_of
        //   atan(_a), as a text has it; another function's call, an odd one of
        // an argument that is not below 0; and the sign of a real number.
        expr_form
        arctangent(
            const expr_form& _a
        )
        {
            expr_form known;

            if (_a.empty())
            {
                return _a;
            }

            if (is_below(_a))
            {
                return scaled(arctangent(scaled(_a, value(-1))), value(-1));
            }

            return ( (inverse_known(_a, false, known))
                         ? known
                         : kernel_of(expr_form_kind::atan, _a, 0) );
        }

        expr_form
        made(
            expr_form_function _which,
            const expr_form&   _a
        )
        {
            const bool odd = ( (_which == expr_form_function::asin)   ||
                               (_which == expr_form_function::asinh)  ||
                               (_which == expr_form_function::atanh)  ||
                               (_which == expr_form_function::made_atan) );

            if (_a.empty())
            {
                return ( (odd) ? _a : lose() );
            }

            if ( (odd) && (is_below(_a)) )
            {
                return scaled(made(_which, scaled(_a, value(-1))), value(-1));
            }

            expr_form known;

            // of a number, a part of pi
            if ( ( (_which == expr_form_function::made_atan) &&
                   (inverse_known(_a, false, known)) )          ||
                 ( (_which == expr_form_function::asin) &&
                   (inverse_known(_a, true, known)) ) )
            {
                return known;
            }

            if ( (_which == expr_form_function::acos) &&
                 (inverse_known(scaled(_a, value( (is_below(_a)) ? -1 : 1 )),
                                true, known)) )
            {
                return minus(scaled(pi(), value::ratio(1, 2)),
                             scaled(known, value( (is_below(_a)) ? -1 : 1 )));
            }

            return kernel_of(expr_form_kind::call, _a,
                             static_cast<dj_math_imax>(_which));
        }

        expr_form
        signed_of(
            const expr_form& _a
        )
        {
            if (_a.empty())
            {
                return _a;
            }

            const value by  = content(_a, true);
            const int   way = ( ( (!varies(_a)) && (!open(_a)) && (real(_a)) )
                                    ? sign_of_number(_a)
                                    : 0 );

            // a number's, known
            if (way != 0)
            {
                return number(value(way));
            }

            return scaled( (above(scaled(_a, value(1) / by)))
                               ? number(value(1))
                               : kernel_of(expr_form_kind::sign,
                                           scaled(_a, value(1) / by), 0),
                           value( (by < value(0)) ? -1 : 1 ));
        }

        // ---- its calculus ----------------------------------------------

        // derivative
        //   the derivative of _a by the variable: each product's, by its
        // exponential and by each of its kernels.
        expr_form
        derivative(
            const expr_form& _a
        )
        {
            expr_form sum;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (varies(*product.exponent)) )
                {
                    sum = plus(sum, times(of_product(product),
                                          derivative(*product.exponent)));
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_factor factor = product.factors[j];

                    if (!kernel(factor.kernel).varies)
                    {
                        continue;
                    }

                    expr_form_product rest = product;

                    // the power's own rule
                    rest.coefficient = rest.coefficient * factor.power;
                    rest.factors.erase(rest.factors.begin() +
                                       static_cast<std::ptrdiff_t>(j));
                    sum = plus(
                        sum,
                        times(times(of_product(rest),
                                    of_kernel(factor.kernel,
                                              factor.power - value(1))),
                              kernel_derivative(factor.kernel)));
                }
            }

            return sum;
        }

        // composed
        //   _a with _u for the variable, _u a form in another that takes its
        // place: each kernel made again of what its form then is.
        expr_form
        composed(
            const expr_form& _a,
            const expr_form& _u
        )
        {
            expr_form sum;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form               made    = number(product.coefficient);

                if (product.exponent)
                {
                    made = times(made, exponential(composed(*product.exponent,
                                                            _u)));
                }

                for (std::size_t j = 0; ( (!lost()) &&
                                          (j < product.factors.size()) ); ++j)
                {
                    made = times(made,
                                 kernel_composed(product.factors[j], _u));
                }

                sum = plus(sum, made);
            }

            return sum;
        }

        // ---- polynomials in the variable -------------------------------

        // polynomial_of
        //   whether _a is a polynomial in the variable, its other parts free of
        // it; and it, written to _out.
        bool
        polynomial_of(
            const expr_form& _a,
            polynomial&      _out
        )
        {
            _out.clear();

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                dj_math_imax      n = 0;

                parted(_a.products[i], constant, varying);

                if ( (varying.exponent)            ||
                     (varying.factors.size() > 1)  ||
                     ( (varying.factors.size() == 1) &&
                       ( (varying.factors[0].kernel != 0)   ||
                         (!varying.factors[0].power.to(n))  ||
                         (n < 0)                            ||
                         (n > 256) ) ) )
                {
                    return false;
                }

                const std::size_t at = static_cast<std::size_t>(n);

                if (_out.size() <= at)
                {
                    _out.resize(at + 1);
                }

                _out[at] = plus(_out[at], constant);
            }

            trim(_out);

            return !lost();
        }

        // form_of
        //   the polynomial _p as a form, or its value at _x.
        expr_form
        form_of(
            const polynomial& _p
        )
        {
            return value_at(_p, variable());
        }

        expr_form
        value_at(
            const polynomial& _p,
            const expr_form&  _x
        )
        {
            expr_form sum;

            // Horner's rule
            for (std::size_t i = _p.size(); i > 0; --i)
            {
                sum = plus(times(sum, _x), _p[i - 1]);
            }

            return sum;
        }

        // trim
        //   _p without the coefficients past its degree, known to be 0.
        void
        trim(
            polynomial& _p
        )
        {
            while ( (!_p.empty()) && (nothing(_p.back())) )
            {
                _p.pop_back();
            }

            return;
        }

        // sum_of, product_of, scaled_by, slope_of, monomial
        //   _a + _b _by; _a _b; _a times a number; the derivative of _a; and
        // _x times the variable to the power _n.
        polynomial
        sum_of(
            const polynomial& _a,
            const polynomial& _b,
            const expr_form&  _by
        )
        {
            polynomial sum = _a;

            if (sum.size() < _b.size())
            {
                sum.resize(_b.size());
            }

            for (std::size_t i = 0; i < _b.size(); ++i)
            {
                sum[i] = plus(sum[i], times(_b[i], _by));
            }

            trim(sum);

            return sum;
        }

        polynomial
        product_of(
            const polynomial& _a,
            const polynomial& _b
        )
        {
            polynomial product;

            if ( (_a.empty()) || (_b.empty()) )
            {
                return product;
            }

            product.resize(_a.size() + _b.size() - 1);

            for (std::size_t i = 0; i < _a.size(); ++i)
            {
                for (std::size_t j = 0; j < _b.size(); ++j)
                {
                    product[i + j] = plus(product[i + j],
                                          times(_a[i], _b[j]));
                }
            }

            trim(product);

            return product;
        }

        polynomial
        scaled_by(
            const polynomial& _a,
            const expr_form&  _x
        )
        {
            polynomial scaled_ = _a;

            for (std::size_t i = 0; i < scaled_.size(); ++i)
            {
                scaled_[i] = times(scaled_[i], _x);
            }

            trim(scaled_);

            return scaled_;
        }

        polynomial
        slope_of(
            const polynomial& _a
        )
        {
            polynomial slope;

            for (std::size_t i = 1; i < _a.size(); ++i)
            {
                slope.push_back(scaled(_a[i],
                                       value(static_cast<dj_math_imax>(i))));
            }

            trim(slope);

            return slope;
        }

        polynomial
        monomial(
            const expr_form& _x,
            std::size_t      _n
        )
        {
            polynomial made(_n + 1);

            made[_n] = _x;
            trim(made);

            return made;
        }

        // power_of_polynomial
        //   _a to the power _n.
        polynomial
        power_of_polynomial(
            const polynomial& _a,
            std::size_t       _n
        )
        {
            polynomial power_ = monomial(number(value(1)), 0);

            for (std::size_t i = 0; ( (!lost()) && (i < _n) ); ++i)
            {
                power_ = product_of(power_, _a);
            }

            return power_;
        }

        // divided
        //   _a over _b, not 0: the quotient, and what is left to _rest.
        polynomial
        divided(
            const polynomial& _a,
            const polynomial& _b,
            polynomial&       _rest
        )
        {
            const expr_form by = power(_b.back(), value(-1));
            polynomial      quotient;

            _rest = _a;

            if (_rest.size() >= _b.size())
            {
                quotient.resize(_rest.size() - _b.size() + 1);
            }

            while ( (!lost()) && (_rest.size() >= _b.size()) )
            {
                const std::size_t at   = _rest.size() - _b.size();
                const expr_form   part = times(_rest.back(), by);
                const std::size_t was  = _rest.size();

                quotient[at] = part;

                for (std::size_t i = 0; i < _b.size(); ++i)
                {
                    _rest[at + i] = minus(_rest[at + i], times(_b[i], part));
                }

                // its first is gone, whatever the rules see of it
                _rest.resize(was - 1);
                trim(_rest);
            }

            trim(quotient);

            return quotient;
        }

        // ---- sums in the other variables -------------------------------

        // polynomial_in, form_in
        //   whether _a is a polynomial in the kernel _k, and it, written to
        // _out; and the polynomial _p in it as a form.
        bool
        polynomial_in(
            const expr_form& _a,
            std::size_t      _k,
            polynomial&      _out
        )
        {
            _out.clear();

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form_product rest = _a.products[i];
                dj_math_imax      n    = 0;

                if ( (!power_of(rest, _k).to(n)) || (n < 0) || (n > 64) )
                {
                    return false;
                }

                const std::size_t at = static_cast<std::size_t>(n);

                if (_out.size() <= at)
                {
                    _out.resize(at + 1);
                }

                drop_kernel(rest, _k);
                _out[at] = plus(_out[at], of_product(rest));
            }

            return !lost();
        }

        expr_form
        form_in(
            const polynomial& _p,
            std::size_t       _k
        )
        {
            expr_form sum;

            for (std::size_t i = _p.size(); i > 0; --i)
            {
                sum = plus(times_kernel(sum, _k, value(1)), _p[i - 1]);
            }

            return sum;
        }

        // led_in
        //   whether the sum _a is a polynomial in one of its kernels whose last
        // coefficient is one product; and that kernel and it, to _k and _out.
        bool
        led_in(
            const expr_form& _a,
            std::size_t&     _k,
            polynomial&      _out
        )
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    _k = factors[j].kernel;

                    if ( (polynomial_in(_a, _k, _out))  &&
                         (_out.size() > 1)              &&
                         (_out.back().products.size() == 1) )
                    {
                        return true;
                    }
                }
            }

            return false;
        }

        // multiple_of
        //   whether _a is a multiple of the sum _b, by division in a kernel of
        // theirs; and which, to _by. Numbers past what a word holds are no
        // answer, and lose nothing.
        bool
        multiple_of(
            const expr_form& _a,
            const expr_form& _b,
            expr_form&       _by
        )
        {
            std::size_t k = 0;
            polynomial  a;
            polynomial  b;
            polynomial  rest;

            if ( (lost()) || (_a.empty()) || (!led_in(_b, k, b)) ||
                 (!polynomial_in(_a, k, a)) || (a.size() < b.size()) )
            {
                return false;
            }

            _by = form_in(divided(a, b, rest), k);

            if (lost())
            {
                found_again();

                return false;
            }

            return rest.empty();
        }

        // base_of_power
        //   the greatest power from 2 that the sum _a, or with _below then its
        // opposite, is of another, that written to _base, as a^2 - 2 a b + b^2
        // is of a - b; 1 for none. It is looked for in a sum with a part whose
        // value is not known.
        dj_math_imax
        base_of_power(
            const expr_form& _a,
            expr_form&       _base,
            bool&            _below
        )
        {
            std::size_t k = 0;
            polynomial  a;

            _below = false;

            if ( (lost())                   ||
                 (_a.products.size() < 3)   ||
                 (_a.products.size() > 64)  ||
                 (!open(_a))                ||
                 (!led_in(_a, k, a)) )
            {
                return 1;
            }

            const std::size_t most = a.size() - 1;

            _below = (a.back().products[0].coefficient < value(0));

            for (std::size_t i = 0; ( (_below) && (i < a.size()) ); ++i)
            {
                a[i] = scaled(a[i], value(-1));
            }

            for (std::size_t n = most; n > 1; --n)
            {
                polynomial base;

                if ( (most % n == 0) && (base_to(a, n, base)) )
                {
                    _base = form_in(base, k);

                    return static_cast<dj_math_imax>(n);
                }
            }

            return 1;
        }

        // base_to
        //   whether the polynomial _a, its last coefficient one product, is the
        // power _n of another, that written to _base: its coefficients from the
        // last, each from _a's and those before it, and then the proof.
        bool
        base_to(
            const polynomial& _a,
            std::size_t       _n,
            polynomial&       _base
        )
        {
            const std::size_t  most  = _a.size() - 1;
            const std::size_t  size  = most / _n;
            const dj_math_imax n     = static_cast<dj_math_imax>(_n);
            const value        part  = value::ratio(1, n);
            expr_form_product  last  = _a.back().products[0];
            value              x(0);

            // the root of the last: of its number, and of each kernel's power
            if ( (last.exponent) || (last.coefficient < value(0)) ||
                 (!rational(number_power(last.coefficient, part), x)) )
            {
                return false;
            }

            last.coefficient = x;

            for (std::size_t i = 0; i < last.factors.size(); ++i)
            {
                dj_math_imax whole = 0;

                last.factors[i].power = last.factors[i].power * part;

                if (!last.factors[i].power.to(whole))
                {
                    return false;
                }
            }

            _base.assign(size + 1, expr_form());
            _base[size] = of_product(last);

            const expr_form by = power(scaled(whole_power(_base[size], n - 1),
                                              value(n)),
                                       value(-1));

            for (std::size_t i = 1; ( (!lost()) && (i <= size) ); ++i)
            {
                const polynomial so = power_of_polynomial(_base, _n);

                // none, or a part of it, where the steps are spent
                if ( (lost()) || (so.size() <= most - i) )
                {
                    static_cast<void>(lose());

                    break;
                }

                _base[size - i] = times(minus(_a[most - i], so[most - i]),
                                        by);
            }

            const bool proved = ( (!lost()) &&
                                  (sum_of(power_of_polynomial(_base, _n), _a,
                                          number(value(-1))).empty()) );

            if (lost())
            {
                found_again();

                return false;
            }

            return proved;
        }

        // reduced
        //   _a, which does not vary, over one denominator, its sums beneath to
        // their greatest powers, with each that divides it cancelled, or that
        // it divides taken for what is left of it; _a itself where none is, or
        // that is longer.
        expr_form
        reduced(
            const expr_form& _a
        )
        {
            std::vector<std::size_t>  sums;
            std::vector<dj_math_imax> times_of;
            expr_form                 up       = _a;
            expr_form                 other    = number(value(1));
            expr_form                 by;
            bool                      less     = false;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    dj_math_imax n  = 0;
                    std::size_t  at = 0;

                    if ( (kernel(factors[j].kernel).kind !=
                              expr_form_kind::sum)            ||
                         (!(-factors[j].power).to(n)) || (n <= 0) )
                    {
                        continue;
                    }

                    while ( (at < sums.size()) &&
                            (sums[at] != factors[j].kernel) )
                    {
                        ++at;
                    }

                    if (at == sums.size())
                    {
                        sums.push_back(factors[j].kernel);
                        times_of.push_back(0);
                    }

                    times_of[at] = ( (n > times_of[at]) ? n : times_of[at] );
                }
            }

            if ( (lost()) || (sums.empty()) || (_a.products.size() < 2) ||
                 (_a.products.size() > 64) )
            {
                return _a;
            }

            for (std::size_t i = 0; i < sums.size(); ++i)
            {
                up = times_kernel(up, sums[i], value(times_of[i]));
            }

            for (std::size_t i = 0; ( (!lost()) && (i < sums.size()) ); ++i)
            {
                const expr_form sum = kernel(sums[i]).form;

                while ( (times_of[i] > 0) && (multiple_of(up, sum, by)) )
                {
                    up   = by;
                    less = true;
                    --times_of[i];
                }

                // the sum a multiple of what is left
                expr_form_product common(value(1));

                if ( (times_of[i] > 0) && (up.products.size() > 1) &&
                     (multiple_of(sum, apart(up, true, common), by)) )
                {
                    up    = of_product(common);
                    other = times(other, power(by, value(-1)));
                    less  = true;
                    --times_of[i];
                }
            }

            for (std::size_t i = 0; i < sums.size(); ++i)
            {
                up = times_kernel(up, sums[i], value(-times_of[i]));
            }

            up = times(up, other);

            if (lost())
            {
                found_again();

                return _a;
            }

            return ( ( (less) && (up.products.size() <= _a.products.size()) )
                         ? up
                         : _a );
        }

        // ---- a term read -----------------------------------------------

        // understood
        //   whether the integrand _term, or an antiderivative of it as it is
        // written, is a form, to _out, and takes one cube root alone, real or
        // principal, of a number that may be below 0: the two are no powers of
        // one another there, and one kernel here.
        bool
        understood(
            const expr_term& _term,
            expr_form&       _out
        )
        {
            m_reading = true;

            bool       good = read(_term, _out);
            const bool real = m_kernels[0].real;

            m_reading = false;

            // cbrt's is a real number, and so is the variable
            m_kernels[0].real = true;

            for (std::size_t i = 0; ( (good) && (i < m_cubed.size()) ); ++i)
            {
                const expr_form_kernel& of = kernel(m_cubed[i]);

                good = ( (!has(m_rooted, m_cubed[i]))  ||
                         (of.positive)                 ||
                         ( (is_sum(of)) && (above(of.form)) ) );
            }

            m_kernels[0].real = real;

            return ( (good) && (!lost()) );
        }

        // read
        //   whether _term is a form (the banner's), written to _out: a part of
        // it that does not read the variable, and that no rule takes apart, a
        // number of its own.
        bool
        read(
            const expr_term& _term,
            expr_form&       _out
        )
        {
            if ( (taken_apart(_term, _out)) && (!lost()) )
            {
                return true;
            }

            if ( (refused())                               ||
                 (expr_holds_variable(_term, m_variable))  ||
                 (expr_holds_matrix(_term, m_declared))    ||
                 (expr_holds_quaternion(_term, m_declared)) )
            {
                return false;
            }

            found_again();
            _out = given(_term);

            return !lost();
        }

        // given
        //   _term, which does not read the variable, as a number of its own.
        expr_form
        given(
            const expr_term& _term
        )
        {
            expr_form_kernel made(expr_form_kind::given);
            std::size_t      i = 0;

            while ( (i < m_given.size()) &&
                    (!expr_same_term(m_given[i], _term)) )
            {
                ++i;
            }

            if (i == m_given.size())
            {
                m_given.push_back(_term);
            }

            made.number   = static_cast<dj_math_imax>(i);
            made.term     = _term;
            made.real     = expr_known_real(_term, m_declared);
            made.positive = expr_known_positive(_term, m_declared);
            made.open     = true;

            return of_kernel(place(made), value(1));
        }

    protected:
        // ---- kernels ---------------------------------------------------

        // kernel_of
        //   the kernel of the function _kind of _a, _number which of the calls,
        // to the first power; what it is known to be; and of a call that does
        // not vary the term it is written as.
        expr_form
        kernel_of(
            expr_form_kind   _kind,
            const expr_form& _a,
            dj_math_imax     _number
        )
        {
            const expr_form   made  = function(_kind, _a, _number);
            expr_form_kernel& of    =
                m_kernels[made.products[0].factors[0].kernel];
            const bool        real_ = is_real(_a);

            // log, asin, acos, acosh and atanh are real on a part of the line
            of.real = ( (real_) &&
                        ( (_kind == expr_form_kind::log)
                              ? above(_a)
                              : ( (_kind != expr_form_kind::call)   ||
                                  (_number == static_cast<dj_math_imax>(
                                       expr_form_function::asinh))  ||
                                  (_number >= static_cast<dj_math_imax>(
                                       expr_form_function::made_log)) ) ) );

            if ( (real_) && (_kind == expr_form_kind::cosh) )
            {
                of.positive = true;
            }

            if ( (_kind == expr_form_kind::call) && (!of.varies) )
            {
                of.term = expr_call(function_name(_number),
                                    std::vector<expr_term>(1, term_of(_a)));
            }

            return made;
        }

        // function_name
        //   the name of the function _number, as a text has it.
        static const char*
        function_name(
            dj_math_imax _number
        )
        {
            switch (static_cast<expr_form_function>(_number))
            {
                case expr_form_function::asin:
                    return "asin";
                case expr_form_function::acos:
                    return "acos";
                case expr_form_function::asinh:
                    return "asinh";
                case expr_form_function::acosh:
                    return "acosh";
                case expr_form_function::atanh:
                    return "atanh";
                case expr_form_function::made_atan:
                    return "atan";
                default:
                    break;
            }

            return "log";
        }

        // has
        //   whether _of has _kernel.
        static bool
        has(
            const std::vector<std::size_t>& _of,
            std::size_t                     _kernel
        )
        {
            return (std::find(_of.begin(), _of.end(), _kernel) != _of.end());
        }

        // noted
        //   while the integrand is read, that it takes _kernel to the power
        // _power, and that to _q, for one power of it: where cbrt does so of a
        // whole power, its real cube root; and else, where either is a cube
        // root, a principal one. Square roots go with either.
        void
        noted(
            std::size_t  _kernel,
            const value& _power,
            const value& _q
        )
        {
            dj_rational p = { 0, 1 };
            dj_rational q = { 0, 1 };

            static_cast<void>(_power.to(p));
            static_cast<void>((_power * _q).to(q));

            const bool                cube = ( (m_cube) && (p.den == 1) );
            const bool                root =
                ( (p.den % 3 == 0) || (q.den % 3 == 0) );
            std::vector<std::size_t>& of   = ( (cube) ? m_cubed : m_rooted );

            if ( (m_reading) && (root) && (!has(of, _kernel)) )
            {
                of.push_back(_kernel);
            }

            return;
        }

        // power_of_rest
        //   _a, whose number and common parts are taken out, to the power _q,
        // _n where that is whole: a kernel's own power, or a sum's kernel.
        expr_form
        power_of_rest(
            const expr_form& _a,
            const value&     _q,
            dj_math_imax     _n
        )
        {
            if (_a.empty())
            {
                return lose();
            }

            const expr_form_product& first = _a.products[0];
            const bool               whole = _q.to(_n);
            expr_form                made;

            // one kernel, to a power whose root is that power's part
            if ( (!whole)                              &&
                 (_a.products.size() == 1)             &&
                 (first.coefficient == value(1))       &&
                 (!first.exponent)                     &&
                 (first.factors.size() == 1)           &&
                 (first.factors[0].power > value(-1))  &&
                 (first.factors[0].power <= value(1)) )
            {
                // a sign, 1, 0 or -1, is its own real cube root
                if ( (m_cube) && (kernel(first.factors[0].kernel).kind ==
                                      expr_form_kind::sign) )
                {
                    return _a;
                }

                noted(first.factors[0].kernel, first.factors[0].power, _q);

                return of_kernel(first.factors[0].kernel,
                                 first.factors[0].power * _q);
            }

            // -1: e to a part of im pi
            if ( (_a.products.size() == 1)  &&
                 (!first.exponent)          &&
                 (first.factors.empty()) )
            {
                const expr_form turn = scaled(pi(), _q);
                const expr_form real_ =
                    circular(expr_form_kind::cosine, turn);

                return plus(real_, times(imaginary(),
                                         circular(expr_form_kind::sine,
                                                  turn)));
            }

            // the square of the other function of an angle
            if ( (whole) && (square_of_other(_a, made)) )
            {
                return of_kernel(made.products[0].factors[0].kernel,
                                 value(2 * _n));
            }

            // a number's roots, or its im, brought above
            if ( (whole) && (_n < 0) && (!varies(_a)) && (turned(_a, made)) )
            {
                return whole_power(made, -_n);
            }

            // a power of a sum beneath: that sum's
            if ( (whole) && (_n < 0) )
            {
                bool               below = false;
                const dj_math_imax times_ = base_of_power(_a, made, below);

                if (times_ > 1)
                {
                    return scaled(power(made, value(times_ * _n)),
                                  value( ( (below) && (_n % 2 != 0) ) ? -1
                                                                      : 1 ));
                }
            }

            expr_form_kernel sum(expr_form_kind::sum);

            sum.form     = _a;
            sum.varies   = varies(_a);
            sum.open     = open(_a);
            sum.real     = is_real(_a);
            sum.positive = above(_a);
            function_value(sum);

            // a number not above 0 has no such power in the reals
            sum.open = ( (sum.open) || ( (!sum.varies) && (!sum.positive) ) );

            const std::size_t at = place(sum);

            if (!whole)
            {
                noted(at, value(1), _q);
            }

            return of_kernel(at, _q);
        }

        // exponential_of_angle
        //   whether _a is cosh(u) and sinh(u) added, or one less the other, and
        // so but for a number e to u, or to -u; and that power, to _out.
        bool
        exponential_of_angle(
            const expr_form& _a,
            expr_form&       _out
        )
        {
            if ( (_a.products.size() != 2)                      ||
                 (_a.products[0].exponent)                      ||
                 (_a.products[1].exponent)                      ||
                 (_a.products[0].factors.size() != 1)           ||
                 (_a.products[1].factors.size() != 1)           ||
                 (_a.products[0].factors[0].power != value(1))  ||
                 (_a.products[1].factors[0].power != value(1)) )
            {
                return false;
            }

            const expr_form_kernel& a =
                kernel(_a.products[0].factors[0].kernel);
            const expr_form_kernel& b =
                kernel(_a.products[1].factors[0].kernel);
            const bool              pair =
                ( ( (a.kind == expr_form_kind::sinh) &&
                    (b.kind == expr_form_kind::cosh) ) ||
                  ( (a.kind == expr_form_kind::cosh) &&
                    (b.kind == expr_form_kind::sinh) ) );
            const bool              same =
                (_a.products[0].coefficient == _a.products[1].coefficient);

            if ( (!pair) || (expr_form_order(a.form, b.form) != 0) ||
                 ( (!same) && (_a.products[0].coefficient !=
                               -_a.products[1].coefficient) ) )
            {
                return false;
            }

            _out = scaled(a.form, value( (same) ? 1 : -1 ));

            return true;
        }

        // square_of_other
        //   whether _a is 1 - sin(u)^2 or 1 + sinh(u)^2; and the cosine of u,
        // or its hyperbolic one, whose square that is, to _out.
        bool
        square_of_other(
            const expr_form& _a,
            expr_form&       _out
        )
        {
            for (std::size_t i = 0; ( (_a.products.size() == 2) && (i < 2) );
                 ++i)
            {
                const expr_form_product& one    = _a.products[i];
                const expr_form_product& square = _a.products[1 - i];

                if ( (!is_one(of_product(one)))    ||
                     (square.exponent)             ||
                     (square.factors.size() != 1)  ||
                     (square.factors[0].power != value(2)) )
                {
                    continue;
                }

                const expr_form_kernel& of = kernel(square.factors[0].kernel);
                const bool             wave =
                    ( (of.kind == expr_form_kind::sine) &&
                      (square.coefficient == value(-1)) );

                if ( (wave) || ( (of.kind == expr_form_kind::sinh) &&
                                 (square.coefficient == value(1)) ) )
                {
                    _out = circular( (wave) ? expr_form_kind::cosine
                                            : expr_form_kind::cosh, of.form);

                    return true;
                }
            }

            return false;
        }

        // turned
        //   whether 1 over the sum _a, which does not vary, is one with no root
        // of a prime number, and no im, beneath, written to _out: _a with that
        // root's sign turned, over their product.
        bool
        turned(
            const expr_form& _a,
            expr_form&       _out
        )
        {
            std::size_t at    = 0;
            bool        found = false;
            expr_form   sides[2];

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; ( (!found) && (j < factors.size()) );
                     ++j)
                {
                    const expr_form_kind kind = kernel(factors[j].kernel).kind;

                    found = ( (kind == expr_form_kind::unit) ||
                              ( (kind == expr_form_kind::prime) &&
                                (factors[j].power == value::ratio(1, 2)) ) );
                    at    = ( (found) ? factors[j].kernel : at );
                }
            }

            for (std::size_t i = 0; ( (found) && (i < _a.products.size()) );
                 ++i)
            {
                const value power = power_of(_a.products[i], at);

                // a third root of the same prime: another matter
                if ( (power != value(0)) && (power != value(1)) &&
                     (power != value::ratio(1, 2)) )
                {
                    return false;
                }

                expr_form& side = sides[ (power == value(0)) ? 0 : 1 ];

                side = plus(side, of_product(_a.products[i]));
            }

            if (!found)
            {
                return false;
            }

            const expr_form under = minus(times(sides[0], sides[0]),
                                          times(sides[1], sides[1]));

            if (under.empty())
            {
                return false;
            }

            _out = times(minus(sides[0], sides[1]),
                         power(under, value(-1)));

            return !lost();
        }

        // root_of_square
        //   whether the sum _a is the square of a sum of two products, that
        // written to _out.
        bool
        root_of_square(
            const expr_form& _a,
            expr_form&       _out
        )
        {
            if (_a.products.size() != 3)
            {
                return false;
            }

            for (std::size_t i = 0; i < 2; ++i)
            {
                for (std::size_t j = i + 1; j < 3; ++j)
                {
                    if ( (_a.products[i].coefficient < value(0)) ||
                         (_a.products[j].coefficient < value(0)) )
                    {
                        continue;
                    }

                    const expr_form a = root(of_product(_a.products[i]));
                    const expr_form b = root(of_product(_a.products[j]));

                    for (int way = 1; way >= -1; way -= 2)
                    {
                        _out = plus(a, scaled(b, value(way)));

                        if (expr_form_order(times(_out, _out), _a) == 0)
                        {
                            return true;
                        }
                    }
                }
            }

            return false;
        }

        // kernel_derivative
        //   the derivative of the kernel _i, to the first power.
        expr_form
        kernel_derivative(
            std::size_t _i
        )
        {
            const expr_form_kernel& of   = kernel(_i);
            const expr_form        one   = number(value(1));
            const value            under = value::ratio(-1, 2);

            if (of.kind == expr_form_kind::variable)
            {
                return one;
            }

            const expr_form slope  = derivative(of.form);
            const expr_form square = times(of.form, of.form);

            // by kind
            switch (of.kind)
            {
                case expr_form_kind::sum:
                    return slope;
                case expr_form_kind::log:
                    return over(slope, of.form);
                case expr_form_kind::sine:
                    return times(slope, circular(expr_form_kind::cosine,
                                                 of.form));
                case expr_form_kind::cosine:
                    return scaled(times(slope,
                                        circular(expr_form_kind::sine,
                                                 of.form)),
                                  value(-1));
                case expr_form_kind::sinh:
                    return times(slope, circular(expr_form_kind::cosh,
                                                 of.form));
                case expr_form_kind::cosh:
                    return times(slope, circular(expr_form_kind::sinh,
                                                 of.form));
                case expr_form_kind::atan:
                    return over(slope, plus(one, square));
                case expr_form_kind::sign:
                    return expr_form();
                case expr_form_kind::call:
                    break;
                default:
                    return lose();
            }

            // by the function
            switch (static_cast<expr_form_function>(of.number))
            {
                case expr_form_function::made_log:
                    return over(slope, of.form);
                case expr_form_function::made_atan:
                    return over(slope, plus(one, square));
                case expr_form_function::asin:
                    return times(slope, power(minus(one, square), under));
                case expr_form_function::acos:
                    return scaled(times(slope,
                                        power(minus(one, square), under)),
                                  value(-1));
                case expr_form_function::asinh:
                    return times(slope, power(plus(square, one), under));
                case expr_form_function::acosh:
                {
                    const expr_form less = power(minus(of.form, one), under);

                    return times(slope,
                                 times(less, power(plus(of.form, one),
                                                   under)));
                }
                case expr_form_function::atanh:
                    return over(slope, minus(one, square));
                default:
                    break;
            }

            return lose();
        }

        // holds
        //   whether _a holds the kernel _i, in any part of it.
        bool
        holds(
            const expr_form& _a,
            std::size_t      _i
        ) const
        {
            std::vector<bool> seen;

            return holds(_a, _i, seen);
        }

        bool
        holds(
            const expr_form&   _a,
            std::size_t        _i,
            std::vector<bool>& _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent)                  &&
                     (new_to(_seen, *product.exponent))  &&
                     (holds(*product.exponent, _i, _seen)) )
                {
                    return true;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const std::size_t at = product.factors[j].kernel;

                    // a kernel is of ones numbered before it
                    if ( (at == _i) ||
                         ( (at > _i) && (new_to(_seen, at)) &&
                           (holds(kernel(at).form, _i, _seen)) ) )
                    {
                        return true;
                    }
                }
            }

            return false;
        }

        // kernel_composed
        //   the factor _a with _u for the variable (composed).
        expr_form
        kernel_composed(
            const expr_form_factor& _a,
            const expr_form&        _u
        )
        {
            const expr_form_kernel& of = kernel(_a.kernel);

            // one that stands for another form's power
            if ( (m_raising) && (_a.kernel == m_raised) )
            {
                return ( (m_instead.empty())
                             ? of_kernel_power_of(0, _a.power * m_by)
                             : power(m_instead, _a.power) );
            }

            if ( (!of.varies) &&
                 ( (!m_raising) || (!holds(of.form, m_raised)) ) )
            {
                return of_kernel(_a.kernel, _a.power);
            }

            if (of.kind == expr_form_kind::variable)
            {
                return power(_u, _a.power);
            }

            const expr_form form = composed(of.form, _u);

            if (lost())
            {
                return form;
            }

            // by kind
            switch (of.kind)
            {
                case expr_form_kind::sum:
                    return power(form, _a.power);
                case expr_form_kind::log:
                    return power(logarithm(form), _a.power);
                case expr_form_kind::atan:
                    return power(arctangent(form), _a.power);
                case expr_form_kind::sign:
                    return power(signed_of(form), _a.power);
                case expr_form_kind::call:
                    break;
                default:
                    return power(circular(of.kind, form), _a.power);
            }

            const expr_form_function which =
                static_cast<expr_form_function>(of.number);

            return power( (which == expr_form_function::made_log)
                              ? made_logarithm(form)
                              : ( (which == expr_form_function::made_atan)
                                      ? made_arctangent(form)
                                      : made(which, form) ),
                          _a.power);
        }

        // of_kernel_power_of, of_kernel_power
        //   the kernel _i to the power _q, or to the whole one _n; 1 for 0.
        expr_form
        of_kernel_power_of(
            std::size_t  _i,
            const value& _q
        )
        {
            return ( (_q == value(0)) ? number(value(1))
                                      : of_kernel(_i, _q) );
        }

        expr_form
        of_kernel_power(
            std::size_t  _i,
            dj_math_imax _n
        )
        {
            return ( (_n == 0) ? number(value(1))
                               : of_kernel(_i, value(_n)) );
        }

        // ---- reading ---------------------------------------------------

        // taken_apart
        //   whether the rules take _term apart, into _out.
        bool
        taken_apart(
            const expr_term& _term,
            expr_form&       _out
        )
        {
            if (!expr_is_application(_term))
            {
                return leaf(_term, _out);
            }

            const expr_op&                op       = expr_op_of(_term);
            const std::vector<expr_term>& operands = expr_operands_of(_term);
            const std::size_t             n        = operands.size();
            expr_form                     x[2];
            dj_math_imax                  times_   = 0;

            if (op.kind == expr_op_kind::call)
            {
                return call(op.function, operands, _out);
            }

            // a whole power below 0, as what divides
            if ( (op.kind == expr_op_kind::pow) && (n == 2) &&
                 (whole_exponent(operands[1], times_)) && (times_ < 0) )
            {
                if (!beneath(operands[0], x[0]))
                {
                    return false;
                }

                _out = power(x[0], value(-times_));

                return !lost();
            }

            // what divides, as it is written: its powers, not multiplied out
            if ( (op.kind == expr_op_kind::div) && (n == 2) &&
                 (expr_is_application(operands[1])) )
            {
                const expr_op_kind kind = expr_op_of(operands[1]).kind;

                if ( (kind == expr_op_kind::pow) ||
                     (kind == expr_op_kind::mul) )
                {
                    if ( (!read(operands[0], x[0])) ||
                         (!beneath(operands[1], x[1])) )
                    {
                        return false;
                    }

                    _out = times(x[0], x[1]);

                    return !lost();
                }
            }

            if ( (n == 0) || (n > 2) || (!read(operands[0], x[0])) ||
                 ( (n == 2) && (!read(operands[1], x[1])) ) )
            {
                return false;
            }

            // by the operator
            switch (op.kind)
            {
                case expr_op_kind::add:
                    _out = plus(x[0], x[1]);
                    break;
                case expr_op_kind::sub:
                    _out = minus(x[0], x[1]);
                    break;
                case expr_op_kind::mul:
                    _out = times(x[0], x[1]);
                    break;
                case expr_op_kind::div:
                    _out = over(x[0], x[1]);
                    break;
                case expr_op_kind::neg:
                    _out = scaled(x[0], value(-1));
                    break;
                case expr_op_kind::pos:
                    _out = x[0];
                    break;
                case expr_op_kind::pow:
                    _out = raised(x[0], x[1]);
                    break;
                default:
                    return false;
            }

            return !lost();
        }

        // whole_exponent
        //   whether _term is a whole number, as it stands or with a minus
        // before it; and it, to _n.
        static bool
        whole_exponent(
            const expr_term& _term,
            dj_math_imax&    _n
        )
        {
            if ( (expr_is_application(_term))                   &&
                 (expr_op_of(_term).kind == expr_op_kind::neg)  &&
                 (expr_operands_of(_term).size() == 1)          &&
                 (whole_exponent(expr_operands_of(_term)[0], _n)) )
            {
                _n = -_n;

                return true;
            }

            return ( (expr_is_number(_term))                  &&
                     (expr_atom_of(_term).number.is_exact())  &&
                     (expr_atom_of(_term).number.to(_n)) );
        }

        // beneath
        //   1 over _term, into _out: of a product each factor's, of a whole
        // power that one of what is so read, and of another power its
        // opposite.
        bool
        beneath(
            const expr_term& _term,
            expr_form&       _out
        )
        {
            expr_form    x[2];
            dj_math_imax n = 0;

            if ( (expr_is_application(_term)) &&
                 (expr_operands_of(_term).size() == 2) )
            {
                const expr_op_kind            kind = expr_op_of(_term).kind;
                const std::vector<expr_term>& operands =
                    expr_operands_of(_term);

                if (kind == expr_op_kind::mul)
                {
                    if ( (!beneath(operands[0], x[0])) ||
                         (!beneath(operands[1], x[1])) )
                    {
                        return false;
                    }

                    _out = times(x[0], x[1]);

                    return !lost();
                }

                if ( (kind == expr_op_kind::pow) &&
                     (whole_exponent(operands[1], n)) && (n > 0) )
                {
                    if (!beneath(operands[0], x[0]))
                    {
                        return false;
                    }

                    _out = power(x[0], value(n));

                    return !lost();
                }

                if (kind == expr_op_kind::pow)
                {
                    if ( (!read(operands[0], x[0])) ||
                         (!read(operands[1], x[1])) )
                    {
                        return false;
                    }

                    _out = raised(x[0], scaled(x[1], value(-1)));

                    return !lost();
                }
            }

            if (!read(_term, x[0]))
            {
                return false;
            }

            _out = power(x[0], value(-1));

            return !lost();
        }

        // leaf
        //   a number, exact and real or complex; a named constant; or a
        // variable.
        bool
        leaf(
            const expr_term& _term,
            expr_form&       _out
        )
        {
            const expr_atom& atom = expr_atom_of(_term);

            if (atom.kind == expr_atom_kind::variable)
            {
                const expr_domain domain =
                    expr_domain_of(m_declared, atom.text).domain;

                _out = ( (atom.text == m_variable) ? variable()
                                                   : given(_term) );

                return ( (domain != expr_domain::matrix) &&
                         (domain != expr_domain::quaternion) );
            }

            if (atom.kind == expr_atom_kind::constant)
            {
                _out = ( (atom.text == "pi")
                             ? pi()
                             : ( (atom.text == "im")
                                     ? imaginary()
                                     : of_exponential(number(value(1))) ) );

                return ( (atom.text == "pi")  ||
                         (atom.text == "im")  ||
                         (atom.text == "e") );
            }

            // an inexact number is one given
            if ( (!atom.number.is_exact()) ||
                 (!expr_complex_real_number(atom.number)) )
            {
                return false;
            }

            _out = number(atom.number);

            return true;
        }

        // raised
        //   _a ^ _b: a rational power, or e to _b log(_a).
        expr_form
        raised(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            value q(0);

            return ( (rational(_b, q))
                         ? power(_a, q)
                         : exponential(times(_b, logarithm(_a))) );
        }

        // call
        //   the function _name of _x, into _out; false for one the rules do not
        // know.
        bool
        call(
            const std::string&            _name,
            const std::vector<expr_term>& _x,
            expr_form&                    _out
        )
        {
            expr_form       x[2];
            const expr_form one = number(value(1));

            if ( (_x.empty()) || (_x.size() > 2) || (!read(_x[0], x[0])) ||
                 ( (_x.size() == 2) && (!read(_x[1], x[1])) ) )
            {
                return false;
            }

            if (_x.size() == 2)
            {
                return of_two(_name, x[0], x[1], _out);
            }

            if (_name == "sqrt")
            {
                _out = power(x[0], value::ratio(1, 2));
            }
            else if (_name == "cbrt")
            {
                // a real number's real root: that of -u is less that of u
                const value     way( (is_below(x[0])) ? -1 : 1 );
                const expr_form of = scaled(x[0], way);

                // of a number that may be below 0, one of its own
                if ( (!varies(of)) && (!above(of)) && (!of.empty()) )
                {
                    _out = scaled(given(expr_call(_name,
                                                  std::vector<expr_term>(
                                                      1, term_of(of)))),
                                  way);

                    return !lost();
                }

                m_cubes = true;
                m_cube  = true;
                _out    = scaled(power(of, value::ratio(1, 3)), way);
                m_cube  = false;
            }
            else if ( (_name == "exp") || (_name == "expm1") )
            {
                _out = exponential(x[0]);
                _out = ( (_name == "exp") ? _out : minus(_out, one) );
            }
            else if (_name == "exp2")
            {
                _out = raised(number(value(2)), x[0]);
            }
            else if ( (_name == "log")   || (_name == "log1p") ||
                      (_name == "log2")  || (_name == "log10") )
            {
                _out = logarithm( (_name == "log1p") ? plus(x[0], one)
                                                     : x[0] );

                if ( (_name == "log2") || (_name == "log10") )
                {
                    _out = over(_out, logarithm(number(value(
                               (_name == "log2") ? 2 : 10 ))));
                }
            }
            else
            {
                return of_angle(_name, x[0], _out);
            }

            return !lost();
        }

        // of_two
        //   a function of two numbers.
        bool
        of_two(
            const std::string& _name,
            const expr_form&   _a,
            const expr_form&   _b,
            expr_form&         _out
        )
        {
            const value half = value::ratio(1, 2);
            const bool  both = ( (is_real(_a)) && (is_real(_b)) );

            if (_name == "pow")
            {
                _out = raised(_a, _b);
            }
            else if (_name == "complex")
            {
                _out = plus(_a, times(_b, imaginary()));
            }
            else if ( (_name == "hypot") && (both) )
            {
                _out = power(plus(times(_a, _a), times(_b, _b)), half);
            }
            else if ( ( (_name == "min") || (_name == "max") ) && (both) )
            {
                const expr_form gap = minus(_a, _b);

                _out = scaled(plus(plus(_a, _b),
                                   scaled(times(gap, signed_of(gap)),
                                          value( (_name == "max") ? 1
                                                                  : -1 ))),
                              half);
            }
            else
            {
                return false;
            }

            return !lost();
        }

        // of_angle
        //   a circular or a hyperbolic function of _a, or the inverse of one;
        // or a part of a real number.
        bool
        of_angle(
            const std::string& _name,
            const expr_form&   _a,
            expr_form&         _out
        )
        {
            static const struct
            {
                const char*    name;
                expr_form_kind up;
                expr_form_kind down;
            } angles[] =
                { { "sin",  expr_form_kind::sine,   expr_form_kind::sine   },
                  { "cos",  expr_form_kind::cosine, expr_form_kind::cosine },
                  { "tan",  expr_form_kind::sine,   expr_form_kind::cosine },
                  { "sinh", expr_form_kind::sinh,   expr_form_kind::sinh   },
                  { "cosh", expr_form_kind::cosh,   expr_form_kind::cosh   },
                  { "tanh", expr_form_kind::sinh,   expr_form_kind::cosh   } };

            for (std::size_t i = 0; i < sizeof(angles) / sizeof(angles[0]);
                 ++i)
            {
                if (_name == angles[i].name)
                {
                    _out = circular(angles[i].up, _a);

                    if (angles[i].up != angles[i].down)
                    {
                        _out = over(_out, circular(angles[i].down, _a));
                    }

                    return !lost();
                }
            }

            if (_name == "atan")
            {
                _out = arctangent(_a);

                return !lost();
            }

            for (dj_math_imax i = 1; i <= 5; ++i)
            {
                if (_name == function_name(i))
                {
                    _out = made(static_cast<expr_form_function>(i), _a);

                    return !lost();
                }
            }

            // of a real number
            if (!is_real(_a))
            {
                return false;
            }

            if ( (_name == "abs") || (_name == "sign") )
            {
                _out = ( (above(_a)) ? number(value(1)) : signed_of(_a) );
                _out = ( (_name == "abs") ? times(_out, _a) : _out );

                return !lost();
            }

            _out = ( (_name == "imag") ? expr_form() : _a );

            return ( (_name == "imag") || (_name == "real") ||
                     (_name == "conj") );
        }

        const std::string                 m_variable;
        const expr_declarations&          m_declared;
        std::vector<expr_term>            m_given;
        const expr_antiderivative_options m_options;
        bool                              m_lost;
        // whether a number's logarithm is read as its primes'
        bool                              m_values;
        // whether the integrand is being read; and cbrt in it; whether it has
        // one; the kernels it takes the real cube root of; and those it takes
        // the principal one of, or a root of a cube root
        bool                              m_reading;
        bool                              m_cube;
        bool                              m_cubes;
        std::vector<std::size_t>          m_cubed;
        std::vector<std::size_t>          m_rooted;
        // whether a function of an inverse one is by what that is of
        bool                              m_unwound;
        // the kernel composed takes for a power of the new variable, or for a
        // form in its place
        bool                              m_raising;
        std::size_t                       m_raised;
        value                             m_by;
        expr_form                         m_instead;
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_FORM 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_FORM_HPP
