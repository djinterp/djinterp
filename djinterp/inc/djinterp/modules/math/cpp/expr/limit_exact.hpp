/*******************************************************************************
* djinterp [math]                                                limit_exact.hpp
*
* The limit of a term as a variable nears a point, found by rules, exactly: a
* term, as limit(sin(x) / x, x, 0) is 1 and limit((1 + a / x)^x, x, inf) is
* exp(a); or an infinity; or that there is none; or that the rules do not say.
*   THE RULES are Gruntz's (On computing limits in a symbolic manipulation
* system, ETH Zurich, 1996). The point is taken to infinity: x is p + 1/t from
* above, p - 1/t from below. Of the parts of the term that grow or shrink
* without bound the fastest is found, w, one that shrinks, by the limits of
* the ratios of their logarithms; the term is written as a series in w, its
* coefficients terms of slower parts; and the first of its terms decides: 0
* where w is to a power above 0, an infinity of the coefficient's sign below
* 0, and the coefficient's own limit at 0, by the same rules, of a term one
* part simpler.
*   WHAT IT READS. + - * / ^ mod and !; the exponentials, the logarithms, the
* circular and the hyperbolic functions and their inverses, sqrt and cbrt,
* hypot and atan2; abs, sign, the roundings, fmod, remainder, min and max,
* whose steps the limit decides; piecewise, whose conditions it decides; a sum
* or a product of a few whole indices; and of the term's other variables any
* arithmetic, the limit then a term of them. A factorial is taken at whole
* numbers, as a sequence's is, by Stirling's series. sin and cos of what grows
* without bound are bounded and settle on nothing: x sin(1/x) is 0 at 0, and
* sin(1/x) unknown.
*   WHAT IT PROMISES. An answer is right wherever the term is defined, for
* every value of its other variables in their domains (domain.hpp): where one
* rests on a variable's being above 0, or not 0, and it is not known to be, it
* gives none, unless expr_limit_options' generic lets it take a variable's
* term for one that is not 0. A number is not 0 where its value in pairs of
* doubles says so; one that seems 0 and is by no rule leaves the limit
* unknown. So does a limit that takes more steps than the options allow.
*   STEPS. Step 27 (4c), its fourth part, by the owner's ruling of 2026.12.22
* on S714, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: math::parse("sin(x) / x").limit("x",
* m::expr_number(0)) is a handle of 1; a call of limit in a text asks it first
* and the numeric rule after, as the options say, and simplification writes
* the limits it knows.
*
* OPTIONS
* -------
*   expr_limit_options (summation_options.hpp): its side; its method, by these
* rules, by numbers, or by these first; its steps, the most products of forms
* made, and generic, above.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_LIMIT, _LIMIT_STEPS and _LIMIT_GENERIC (cfg_expr.h) give
* those options' defaults. With D_CFG_MATH_EXPR_COMPILED 1 (cfg_expr.h) it is
* the language's own source's alone, and empty for a program. It compiles from
* C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/limit_exact.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A LIMIT COMES TO
    ---------------------
    1.  expr_limit_found
2.  THE RULES
    ---------
    1.  expr_form_series
    2.  expr_limit_solver
3.  A TERM'S LIMIT
    --------------
    1.  expr_limit_reader
    2.  expr_infinite_point
        expr_limit_exact
        expr_limit_term
*/

#ifndef DJINTERP_MATH_EXPR_LIMIT_EXACT_HPP
#define DJINTERP_MATH_EXPR_LIMIT_EXACT_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::fabs, std::floor, std::isinf, std::ldexp
#include <cstddef>  // std::ptrdiff_t, std::size_t
#include <limits>   // std::numeric_limits
#include <map>      // std::map
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax, dj_rational
#include "../../../parse/cpp/expression/expression_ops.hpp" // structural_equal
#include "../math_common.hpp"          // NS_MATH
#include "../value.hpp"                // value
#include "./binder.hpp"                // expr_holds_variable, expr_bound_of
#include "./complex_kind.hpp"          // expr_complex_real_number
#include "./domain.hpp"                // expr_known_real, expr_known_positive
#include "./limit_form.hpp"            // expr_forms
#include "./operator.hpp"              // expr_op, expr_op_kind
#include "./substitute.hpp"            // expr_substitute
#include "./summation_options.hpp"     // expr_limit_options
#include "./term.hpp"                  // expr_term


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  WHAT A LIMIT COMES TO
//==============================================================================

    // 1.1
    // expr_limit_reached, expr_limit_found
    //   enum and struct: what the rules say of a limit: it is a finite term;
    // it is an infinity, of one sign; there is none, the sides differing; or
    // nothing; and the term, where there is one.
    enum class expr_limit_reached
    {
        finite,
        above,    // inf
        below,    // -inf
        nowhere,  // the two sides differ
        unknown
    };

    struct expr_limit_found
    {
        expr_limit_reached reached;
        expr_term          term;

        expr_limit_found()
            : reached(expr_limit_reached::unknown),
              term()
        {}
    };


//==============================================================================
// 2.  THE RULES
//==============================================================================

    // 2.1
    // expr_form_series
    //   struct: a sum of w^e c, w falling to 0 faster than any c does, each c
    // a form of slower parts: its parts, of rising powers, each a form of
    // numbers; and whether it is all of them, or else the power w^end past
    // which it says nothing.
    struct expr_form_part
    {
        expr_form power;
        expr_form of;
    };

    struct expr_form_series
    {
        std::vector<expr_form_part> parts;
        bool                        exact;
        expr_form                   end;

        // 0.
        expr_form_series()
            : parts(),
              exact(true),
              end()
        {}
    };

    // 2.2
    // expr_limit_solver
    //   class: the forms of one limit, their variable growing without bound:
    // their functions, which ask what sign or what limit an argument has; a
    // form's sign near the limit; and its limit. What the rules do not say is
    // lost: lost() is then true until it is asked, and the answer to be read
    // no more.
    class expr_limit_solver
        : public expr_forms
    {
    public:
        typedef expr_limit_reached reached;

        // a form's limit: what it comes to, and where it is finite the form.
        struct found
        {
            reached   to;
            expr_form form;
        };

        expr_limit_solver(
            std::size_t _steps,
            bool        _generic
        )
            : expr_forms(_steps),
              m_leading(),
              m_rates(),
              m_generic(_generic),
              m_lost(false),
              m_short(false),
              m_depth(0)
        {}

        // lost, lose, found_again
        //   whether the rules had no answer; that they have none; and lost no
        // more, as it was before.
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
            m_lost = false;

            return;
        }

        // given
        //   a part of the term that does not read the limit's variable, the
        // _place-th of them, _term: a number of the value _value, or one not
        // known; real, or above 0, where they say so. A value given is one
        // rounded somewhere, to as few as a float's bits: it is known to
        // 2^-20 of itself, and two that are nearer are not told apart.
        expr_form
        given(
            std::size_t             _place,
            const expr_term&        _term,
            bool                    _real,
            bool                    _positive,
            const expr_form_number* _value
        )
        {
            expr_form_kernel made(expr_form_kind::given);

            made.number   = static_cast<dj_math_imax>(_place);
            made.term     = _term;
            made.real     = _real;
            made.positive = _positive;
            made.open     = (_value == D_NULLPTR);

            if (_value != D_NULLPTR)
            {
                const int digits = expr_work<expr_form_number>::digits;

                made.value = *_value;
                made.slack = std::ldexp(1.0L, ((digits * 2) / 3) - 20);
            }

            return of_kernel(place(made), value(1));
        }

        // ---- functions of a form ---------------------------------------

        // power
        //   _a to the power _q, a rational number: of a form above 0 near the
        // limit, or _above, where _q is not whole; and of one not 0 where it
        // is below 0, which is the caller's word.
        expr_form
        power(
            const expr_form& _a,
            const value&     _q,
            bool             _above = false
        )
        {
            dj_math_imax n     = 0;
            const bool   whole = _q.to(n);

            if (_q == value(0))
            {
                return number(value(1));
            }

            // 0, whose power below 0 is a pole
            if (_a.empty())
            {
                return ( (_q > value(0)) ? _a : lose() );
            }

            if ( (whole) && (_a.products.size() > 1) && (n > 0) && (n <= 8) )
            {
                return whole_power(_a, n);
            }

            // not whole: of what is above 0 alone
            if ( (!whole) && (!_above) && (sign(_a) != 1) )
            {
                return lose();
            }

            return ( (_a.products.size() == 1)
                         ? product_power(_a.products[0], _q, whole)
                         : sum_power(_a, _q, whole) );
        }

        // over
        //   _a / _b, _b not 0.
        expr_form
        over(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            // two sums, one a multiple of the other but for their factors
            if ( (_a.products.size() > 1) &&
                 (_a.products.size() == _b.products.size()) )
            {
                expr_form_product up(value(1));
                expr_form_product down(value(1));

                if (expr_form_order(common(_a, true, up),
                                    common(_b, true, down)) == 0)
                {
                    return times(of_product(up),
                                 power(of_product(down), value(-1)));
                }
            }

            return times(_a, power(_b, value(-1)));
        }

        // exponential
        //   e to _a: each logarithm of it a power, the rest e's argument.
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
                                       product.coefficient, true));
                }
                else
                {
                    rest = plus(rest, of_product(product));
                }
            }

            return times(made, of_exponential(rest));
        }

        // logarithm
        //   the logarithm of _a, above 0 near the limit, or _above: its
        // factors', added.
        expr_form
        logarithm(
            const expr_form& _a,
            bool             _above = false
        )
        {
            if ( (!_above) && (sign(_a) != 1) )
            {
                return lose();
            }

            expr_form_product product(value(1));
            expr_form         rest;

            // the factors, and of a sum what is left of it
            if (_a.products.size() == 1)
            {
                product = _a.products[0];
            }
            else
            {
                rest = common(_a, false, product);
            }

            expr_form sum = ( (rest.empty())
                                  ? expr_form()
                                  : logarithm_kernel(rest) );

            // e's argument, where its power is a real number's
            if (product.exponent)
            {
                if (!real(*product.exponent))
                {
                    return lose();
                }

                sum = plus(sum, *product.exponent);
            }

            for (std::size_t i = 0; i < product.factors.size(); ++i)
            {
                const expr_form_factor factor = product.factors[i];
                const expr_form        of     = of_kernel(factor.kernel,
                                                          value(1));

                // a factor below 0: the logarithm of them all
                if ( (!kernel(factor.kernel).positive) && (sign(of) != 1) )
                {
                    return ( (_a.products.size() == 1)
                                 ? logarithm_kernel(_a)
                                 : lose() );
                }

                sum = plus(sum, scaled(logarithm_kernel(of), factor.power));
            }

            return plus(sum, number_logarithm(product.coefficient));
        }

        // circular
        //   the sine or the cosine of _a: a multiple of pi's exactly where it
        // is one of those known; of what grows without bound, or settles on
        // nothing, a part that swings.
        expr_form
        circular(
            const expr_form& _a,
            bool             _cosine
        )
        {
            // of 0
            if (_a.empty())
            {
                return number(value( (_cosine) ? 1 : 0 ));
            }

            // of an argument whose first number is below 0: its negative's
            if (_a.products[0].coefficient < value(0))
            {
                const expr_form other = circular(scaled(_a, value(-1)),
                                                 _cosine);

                return ( (_cosine) ? other : scaled(other, value(-1)) );
            }

            expr_form known;

            if ( (!varies(_a)) && (circular_known(_a, _cosine, known)) )
            {
                return known;
            }

            const reached to = ( (varies(_a)) ? limit(_a).to
                                              : reached::finite );

            // of a number that may not be real: bounded no more
            if ( (to != reached::finite) && (!real(_a)) )
            {
                return lose();
            }

            return function( (to != reached::finite)
                                 ? expr_form_kind::swinging
                                 : ( (_cosine) ? expr_form_kind::cosine
                                               : expr_form_kind::sine ),
                             _a,
                             (_cosine) ? 2 : 1 );
        }

        // arctangent
        //   the arctangent of _a: pi/2 less that of 1/_a where it grows
        // without bound.
        expr_form
        arctangent(
            const expr_form& _a
        )
        {
            if (_a.empty())
            {
                return _a;
            }

            // one way for both signs
            if (sign(_a) == -1)
            {
                return scaled(arctangent(scaled(_a, value(-1))), value(-1));
            }

            const reached to = ( (varies(_a)) ? limit(_a).to
                                              : reached::finite );

            if (to == reached::above)
            {
                return minus(scaled(pi(), value::ratio(1, 2)),
                             arctangent(over(number(value(1)), _a)));
            }

            if (to != reached::finite)
            {
                return lose();
            }

            // 1, sqrt(3) and 1 / sqrt(3)
            const expr_form known[3] = {
                number(value(1)),
                number_power(value(3), value::ratio(1, 2)),
                number_power(value(3), value::ratio(-1, 2)) };
            const dj_math_imax part[3] = { 4, 3, 6 };

            for (int i = 0; i < 3; ++i)
            {
                if (expr_form_order(_a, known[i]) == 0)
                {
                    return scaled(pi(), value::ratio(1, part[i]));
                }
            }

            return function(expr_form_kind::atan, _a, 0);
        }

        // absolute, signum
        //   |_a| and its sign, by its sign near the limit.
        expr_form
        absolute(
            const expr_form& _a
        )
        {
            const int way = sign(_a);

            return ( (way == 2) ? lose() : scaled(_a, value(way)) );
        }

        expr_form
        signum(
            const expr_form& _a
        )
        {
            const int way = sign(_a);

            // a real number's is bounded, whatever it is
            if (way == 2)
            {
                return ( ( (varies(_a)) && (real(_a)) )
                             ? function(expr_form_kind::swinging, _a, 4)
                             : lose() );
            }

            return number(value(way));
        }

        // floored
        //   the greatest whole number not above _a, near the limit: of what
        // grows without bound, _a less a part that swings from 0 to 1.
        expr_form
        floored(
            const expr_form& _a
        )
        {
            const found  to    = limit(_a);
            value        x(0);
            dj_math_imax whole = 0;

            if (!real(_a))
            {
                return lose();
            }

            // no whole number to settle on
            if ( (to.to == reached::above) || (to.to == reached::below) )
            {
                return minus(_a, function(expr_form_kind::swinging, _a, 3));
            }

            if ( (to.to != reached::finite) || (open(to.form)) )
            {
                return lose();
            }

            // a whole number: it, or the one below as the side has it
            if ( (rational(to.form, x)) && (x.to(whole)) )
            {
                const int way = sign(minus(_a, to.form));

                return ( (way == 2)
                             ? lose()
                             : number( (way == -1) ? x - value(1) : x ) );
            }

            // between two, well away from both
            long double            size = 0.0L;
            const long double      at   =
                expr_work<expr_form_number>::template to<long double>(
                    value_of(to.form, size));
            const long double      closest = std::floor(at + 0.5L);

            if ( (!(std::fabs(at) < 1.0e9L)) ||
                 (std::fabs(at - closest) < 1.0e-9L) )
            {
                return lose();
            }

            return number(value(static_cast<dj_math_imax>(std::floor(at))));
        }

        // factorial
        //   _a!, of a whole number, or of what grows without bound, by
        // Stirling's: x^x e^-x sqrt(2 pi x) times e to a series in 1/x.
        expr_form
        factorial(
            const expr_form& _a
        )
        {
            value        x(0);
            dj_math_imax n = 0;

            if (rational(_a, x))
            {
                value product(1);

                if ( (!x.to(n)) || (n < 0) || (n > 20) )
                {
                    return lose();
                }

                for (dj_math_imax k = 2; k <= n; ++k)
                {
                    product = product * value(k);
                }

                return number(product);
            }

            if ( (!varies(_a)) || (limit(_a).to != reached::above) )
            {
                return lose();
            }

            const expr_form of = logarithm(_a, true);

            return times(
                power(times(scaled(pi(), value(2)), _a),
                      value::ratio(1, 2), true),
                exponential(plus(minus(times(_a, of), _a),
                                 function(expr_form_kind::stirling,
                                          _a, 0))));
        }

        // ---- near the limit --------------------------------------------

        // sign
        //   the sign of _a near the limit, -1, 0 or 1, 0 where it is 0 there;
        // or 2 where the rules do not say.
        int
        sign(
            const expr_form& _a
        );

        // limit
        //   the limit of _a.
        found
        limit(
            const expr_form& _a
        );

    private:
        // a form's first part in its fastest part: it, or that the form is 0,
        // that it falls to 0 past every part found, or that neither is known.
        struct leading
        {
            enum what { first, nothing, vanishes, unknown };

            what      is;
            expr_form power;
            expr_form of;

            leading()
                : is(unknown),
                  power(),
                  of()
            {}
        };

        // the fastest part, w = e^-rate, and how many parts a series has; and
        // the series of the kernels met.
        struct context
        {
            expr_form                                 rate;
            std::size_t                               size;
            std::map<std::size_t, expr_form_series>   kernels;
        };

        typedef expr_form_series series;

        // stuck
        //   whether what is under way is of no more use: lost, or short of
        // parts.
        bool
        stuck() const
        {
            return ( (m_short) || (lost()) );
        }

        // ---- a function's kernel ---------------------------------------

        // function
        //   the kernel _kind of _a, _number its own number, to the first
        // power; its value where _a has one.
        expr_form
        function(
            expr_form_kind   _kind,
            const expr_form& _a,
            dj_math_imax     _number
        )
        {
            expr_form_kernel made(_kind);

            made.form   = _a;
            made.number = _number;
            made.varies = varies(_a);
            made.open   = open(_a);
            made.swings = ( (swings(_a)) ||
                            (_kind == expr_form_kind::swinging) );
            made.real   = real(_a);

            if ( (!made.varies) && (!made.open) )
            {
                function_value(made);
            }

            return of_kernel(place(made), value(1));
        }

        // function_value
        //   the value of the kernel _made, of its form's, and its slack: the
        // argument's error times the function's slope, over its value.
        void
        function_value(
            expr_form_kernel& _made
        )
        {
            typedef expr_work<expr_form_number> work;

            long double            size = 0.0L;
            const expr_form_number x    = value_of(_made.form, size);

            // by kind
            switch (_made.kind)
            {
                case expr_form_kind::log:
                    _made.value = expr_form_log(x);
                    size        = size / work::size(x);
                    break;
                case expr_form_kind::atan:
                    _made.value = expr_form_atan(x);
                    break;
                case expr_form_kind::sine:
                case expr_form_kind::cosine:
                    _made.value = expr_form_circular(
                        x, _made.kind == expr_form_kind::cosine);
                    break;
                default:
                    _made.value = x;
                    break;
            }

            _made.slack    = 1.0L + (size / work::size(_made.value));
            _made.positive = ( (_made.real) &&
                               (_made.value > expr_form_value(value(0))) );

            return;
        }

        // logarithm_kernel
        //   the logarithm of _a, one kernel or a sum with no common factor.
        expr_form
        logarithm_kernel(
            const expr_form& _a
        )
        {
            return function(expr_form_kind::log, _a, 0);
        }

        // number_logarithm
        //   the logarithm of the rational number _x above 0: its primes'.
        expr_form
        number_logarithm(
            const value& _x
        )
        {
            dj_rational x = { 1, 1 };
            expr_form   sum;

            static_cast<void>(_x.to(x));

            for (int under = 0; under < 2; ++under)
            {
                std::vector<dj_math_imax> primes;
                std::vector<dj_math_imax> times_of;

                primes_of( (under == 1) ? x.den : x.num, primes, times_of);

                for (std::size_t i = 0; i < primes.size(); ++i)
                {
                    sum = plus(sum,
                               scaled(logarithm_kernel(
                                          number(value(primes[i]))),
                                      value( (under == 1) ? -times_of[i]
                                                          : times_of[i] )));
                }
            }

            return sum;
        }

        // circular_known
        //   the sine or the cosine of _a where it is a multiple of pi over 6
        // or over 4, written to _out.
        bool
        circular_known(
            const expr_form& _a,
            bool             _cosine,
            expr_form&       _out
        )
        {
            dj_rational q = { 0, 1 };

            // a rational number times pi
            if ( (_a.products.size() != 1)                      ||
                 (_a.products[0].exponent)                      ||
                 (_a.products[0].factors.size() != 1)           ||
                 (_a.products[0].factors[0].power != value(1))  ||
                 (kernel(_a.products[0].factors[0].kernel).kind !=
                      expr_form_kind::pi)                       ||
                 (!_a.products[0].coefficient.to(q))            ||
                 (12 % q.den != 0)                              ||
                 (q.den == 12) )
            {
                return false;
            }

            // in twelfths of pi, a sine's: cos(u) is sin(u + pi/2)
            const dj_math_imax turn =
                ( ((q.num % (2 * q.den)) * (12 / q.den)) +
                  ( (_cosine) ? 6 : 0 ) ) % 24;
            const bool         down = (turn > 12);
            const dj_math_imax half = ( (down) ? turn - 12 : turn );
            const dj_math_imax at   = ( (half > 6) ? 12 - half : half );
            expr_form          size;

            // 0, pi/6, pi/4, pi/3 and pi/2
            switch (at)
            {
                case 0:
                    break;
                case 2:
                    size = ratio(1, 2);
                    break;
                case 3:
                    size = number_power(value(2), value::ratio(-1, 2));
                    break;
                case 4:
                    size = scaled(number_power(value(3),
                                               value::ratio(1, 2)),
                                  value::ratio(1, 2));
                    break;
                case 6:
                    size = number(value(1));
                    break;
                default:
                    return false;
            }

            _out = ( (down) ? scaled(size, value(-1)) : size );

            return true;
        }

        // product_power
        //   the product _a to the power _q; where that is not whole it is
        // above 0, and so is each factor, but for some that are so together.
        expr_form
        product_power(
            const expr_form_product& _a,
            const value&             _q,
            bool                     _whole
        )
        {
            expr_form    made;
            dj_math_imax n = 0;

            if ( (_whole) && (_q.to(n)) )
            {
                made = number(expr_whole_power(_a.coefficient, n));
            }
            else
            {
                // of a number below 0, the factors are below 0 too
                made = number_power( (_a.coefficient < value(0))
                                         ? -_a.coefficient
                                         : _a.coefficient,
                                     _q);
            }

            // the exponential, a real number's where its power is not whole
            if (_a.exponent)
            {
                if ( (!_whole) && (!real(*_a.exponent)) )
                {
                    return lose();
                }

                made = times(made, of_exponential(scaled(*_a.exponent, _q)));
            }

            // the factors above 0, and together those that may not be
            expr_form_product rest(value(1));

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.factors.size()) ); ++i)
            {
                const expr_form_factor factor = _a.factors[i];
                const expr_form        of     = of_kernel(factor.kernel,
                                                          value(1));

                if ( (!_whole)                          &&
                     (!kernel(factor.kernel).positive)  &&
                     (sign(of) != 1) )
                {
                    rest.factors.push_back(factor);
                }
                else
                {
                    made = times(made, of_kernel(factor.kernel,
                                                 factor.power * _q));
                }
            }

            if (!rest.factors.empty())
            {
                expr_form_kernel whole(expr_form_kind::sum);

                rest.coefficient = value( (_a.coefficient < value(0)) ? -1
                                                                      : 1 );
                whole.form     = of_product(rest);
                whole.varies   = varies(whole.form);
                whole.open     = open(whole.form);
                whole.swings   = swings(whole.form);
                whole.real     = real(whole.form);
                whole.positive = true;

                if ( (!whole.varies) && (!whole.open) )
                {
                    function_value(whole);
                }

                made = times(made, of_kernel(place(whole), _q));
            }

            return made;
        }

        // common
        //   the sum _a less what its products have in common, that written to
        // _out: the first one's number, or with _whole false its magnitude;
        // and the least power of each kernel all of them hold, where it is
        // above 0, or that power is whole.
        expr_form
        common(
            const expr_form&   _a,
            bool               _whole,
            expr_form_product& _out
        )
        {
            const expr_form_product& first = _a.products[0];
            expr_form                by;

            _out.coefficient = ( ( (!_whole) &&
                                   (first.coefficient < value(0)) )
                                     ? -first.coefficient
                                     : first.coefficient );

            for (std::size_t i = 0; i < first.factors.size(); ++i)
            {
                expr_form_factor least = first.factors[i];
                bool             held  = true;
                dj_math_imax     n     = 0;

                for (std::size_t j = 1; ( (held) &&
                                          (j < _a.products.size()) ); ++j)
                {
                    const std::vector<expr_form_factor>& factors =
                        _a.products[j].factors;

                    held = false;

                    for (std::size_t k = 0; k < factors.size(); ++k)
                    {
                        if (factors[k].kernel == least.kernel)
                        {
                            held        = true;
                            least.power =
                                ( (factors[k].power < least.power)
                                      ? factors[k].power
                                      : least.power );
                        }
                    }
                }

                if ( (held) &&
                     ( (kernel(least.kernel).positive)  ||
                       ( (_whole) && (least.power.to(n)) ) ) )
                {
                    _out.factors.push_back(least);
                }
            }

            by = number(value(1) / _out.coefficient);

            for (std::size_t i = 0; i < _out.factors.size(); ++i)
            {
                by = times(by, of_kernel(_out.factors[i].kernel,
                                         -_out.factors[i].power));
            }

            return times(_a, by);
        }

        // sum_power
        //   the sum _a to the power _q, one kernel but for its common factors;
        // above 0 near the limit where _q is not whole.
        expr_form
        sum_power(
            const expr_form& _a,
            const value&     _q,
            bool             _whole
        )
        {
            expr_form_product factors(value(1));
            const expr_form   rest = common(_a, _whole, factors);

            if (lost())
            {
                return expr_form();
            }

            // a sum no more: its factors made it one product
            if (rest.products.size() < 2)
            {
                return times(product_power(factors, _q, _whole),
                             power(rest, _q, !_whole));
            }

            expr_form_kernel made(expr_form_kind::sum);

            made.form     = rest;
            made.varies   = varies(rest);
            made.open     = open(rest);
            made.swings   = swings(rest);
            made.real     = real(rest);
            made.positive = ( (!_whole) || (plain_sign(rest) == 1) );

            if ( (!made.varies) && (!made.open) )
            {
                function_value(made);
            }

            const std::size_t at = place(made);

            return times(product_power(factors, _q, _whole),
                         of_kernel(at, _q));
        }

        // ---- signs -----------------------------------------------------

        // plain_sign
        //   the sign of _a, where its products each have it at sight: numbers
        // of one sign times parts above 0, or of 0 or more; or 2.
        int
        plain_sign(
            const expr_form& _a
        ) const
        {
            int  way     = 0;
            bool strict  = false;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];
                const int                of      =
                    ( (product.coefficient < value(0)) ? -1 : 1 );
                bool                     above   = true;

                if ( ( (i > 0) && (of != way) )  ||
                     ( (product.exponent) && (!real(*product.exponent)) ) )
                {
                    return 2;
                }

                way = of;

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_factor& factor = product.factors[j];
                    dj_math_imax            n      = 0;

                    if (kernel(factor.kernel).positive)
                    {
                        continue;
                    }

                    // an even power of a real number: 0, perhaps
                    if ( (!kernel(factor.kernel).real)  ||
                         (!factor.power.to(n))          ||
                         (n % 2 != 0) )
                    {
                        return 2;
                    }

                    above = false;
                }

                strict = ( (strict) || (above) );
            }

            return ( (strict) ? way : ( (_a.empty()) ? 0 : 2 ) );
        }

        // number_sign
        //   the sign of _a, which does not vary: at sight, or by its value; 0
        // where the rules of fractions make it 0; or 2.
        int
        number_sign(
            const expr_form& _a
        )
        {
            int way = plain_sign(_a);

            if (way != 2)
            {
                return way;
            }

            way = ( (open(_a)) ? 0 : sign_of_number(_a) );

            if (way != 0)
            {
                return way;
            }

            return ( (cleared(_a).empty() && (!refused())) ? 0 : 2 );
        }

        // not_nothing
        //   whether _a is known not to be 0 near the limit; or a part not
        // known, where the options take one for a number that is not.
        bool
        not_nothing(
            const expr_form& _a
        )
        {
            const int way  = sign(_a);
            bool      each = (_a.products.size() == 1);

            // one product, no part of which is ever 0
            for (std::size_t i = 0; ( (each) &&
                                      (i < _a.products[0].factors.size()) );
                 ++i)
            {
                const expr_form_kernel& of =
                    kernel(_a.products[0].factors[i].kernel);

                each = ( (of.positive) || (of.kind == expr_form_kind::unit) );
            }

            return ( (each)       ||
                     (way == 1)   ||
                     (way == -1)  ||
                     ( (way == 2) && (m_generic) && (open(_a)) &&
                       (!swings(_a)) ) );
        }

        // compare
        //   -1, 0 or 1 as the number _a is below, equal to or above _b.
        int
        compare(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            if (expr_form_order(_a, _b) == 0)
            {
                return 0;
            }

            const int way = number_sign(minus(_a, _b));

            if (way == 2)
            {
                lose();

                return 0;
            }

            return way;
        }

        // ---- the fastest part ------------------------------------------

        // rate_of
        //   the logarithm of the part of _a that grows or shrinks fastest,
        // one that grows without bound: the variable's own logarithm where
        // that is the variable; none where no part does.
        expr_form
        rate_of(
            const expr_form& _a
        )
        {
            expr_form rate;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (varies(*product.exponent)) )
                {
                    rate = faster(rate, exponential_rate(*product.exponent));
                }

                for (std::size_t j = 0; ( (!lost()) &&
                                          (j < product.factors.size()) ); ++j)
                {
                    rate = faster(rate,
                                  kernel_rate(product.factors[j].kernel));
                }

                if (lost())
                {
                    return expr_form();
                }
            }

            return rate;
        }

        expr_form
        exponential_rate(
            const expr_form& _a
        )
        {
            const reached to = limit(_a).to;

            // by what the argument comes to
            switch (to)
            {
                case reached::above:
                    return faster(_a, rate_of(_a));
                case reached::below:
                    return faster(scaled(_a, value(-1)), rate_of(_a));
                case reached::finite:
                    return rate_of(_a);
                case reached::nowhere:
                case reached::unknown:
                default:
                    break;
            }

            return lose();
        }

        expr_form
        kernel_rate(
            std::size_t _i
        )
        {
            const expr_form_kernel& of = kernel(_i);

            if ( (!of.varies) || (of.kind == expr_form_kind::swinging) )
            {
                return expr_form();
            }

            if (of.kind == expr_form_kind::variable)
            {
                return logarithm(variable(), true);
            }

            const std::map<std::size_t, expr_form>::const_iterator known =
                m_rates.find(_i);

            if (known != m_rates.end())
            {
                return known->second;
            }

            const expr_form rate = rate_of(of.form);

            if (!lost())
            {
                m_rates[_i] = rate;
            }

            return rate;
        }

        // faster
        //   the one of two rates, either of which may be none, whose part is
        // the faster, by the limit of their ratio; of two as fast, the
        // variable's or the shorter.
        expr_form
        faster(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            if ( (_b.empty()) || (lost()) )
            {
                return _a;
            }

            if ( (_a.empty()) || (expr_form_order(_a, _b) == 0) )
            {
                return _b;
            }

            const found to = limit(over(_a, _b));

            // by their ratio
            switch (to.to)
            {
                case reached::above:
                case reached::below:
                    return _a;
                case reached::finite:
                    break;
                case reached::nowhere:
                case reached::unknown:
                default:
                    return lose();
            }

            if (to.form.empty())
            {
                return _b;
            }

            const expr_form own = logarithm(variable(), true);

            if (expr_form_order(_a, own) == 0)
            {
                return _a;
            }

            return ( ( (expr_form_order(_b, own) == 0) ||
                       (_b.products.size() < _a.products.size()) ) ? _b
                                                                   : _a );
        }

        // moved
        //   _a with e to the variable in the variable's place: the same
        // limit, one part slower.
        expr_form
        moved(
            const expr_form&                  _a,
            std::map<std::size_t, expr_form>& _kernels
        )
        {
            expr_form sum;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form                made    =
                    number(product.coefficient);

                if (product.exponent)
                {
                    made = times(made,
                                 exponential(moved(*product.exponent,
                                                   _kernels)));
                }

                for (std::size_t j = 0; ( (!lost()) &&
                                          (j < product.factors.size()) ); ++j)
                {
                    const expr_form_factor& factor = product.factors[j];
                    const expr_form         base   =
                        moved_kernel(factor.kernel, _kernels);

                    made = times(made,
                                 power(base, factor.power, true));
                }

                sum = plus(sum, made);
            }

            return sum;
        }

        expr_form
        moved_kernel(
            std::size_t                       _i,
            std::map<std::size_t, expr_form>& _kernels
        )
        {
            const expr_form_kernel of = kernel(_i);

            if (!of.varies)
            {
                return of_kernel(_i, value(1));
            }

            if (of.kind == expr_form_kind::variable)
            {
                return of_exponential(variable());
            }

            const std::map<std::size_t, expr_form>::const_iterator known =
                _kernels.find(_i);

            if (known != _kernels.end())
            {
                return known->second;
            }

            const expr_form inside = moved(of.form, _kernels);
            const expr_form made   =
                ( (of.kind == expr_form_kind::log)
                      ? logarithm(inside, true)
                      : ( (of.kind == expr_form_kind::sum)
                              ? inside
                              : function(of.kind, inside, of.number) ) );

            _kernels[_i] = made;

            return made;
        }

        // ---- series ----------------------------------------------------

        // constant_series, add_part, shorten
        //   a series of one part that does not vary with w; _of w^_power
        // added to one, in its place; and one cut to its first _size parts,
        // and to those before its end.
        static series
        constant_series(
            const expr_form& _a
        )
        {
            series made;

            if (!_a.empty())
            {
                expr_form_part part;

                part.of = _a;
                made.parts.push_back(part);
            }

            return made;
        }

        void
        add_part(
            series&          _a,
            const expr_form& _power,
            const expr_form& _of
        )
        {
            std::size_t i = _a.parts.size();

            if ( (_of.empty()) || (stuck()) )
            {
                return;
            }

            // from the last back to its place
            while (i > 0)
            {
                const int way = compare(_a.parts[i - 1].power, _power);

                if (way == 0)
                {
                    expr_form& of = _a.parts[i - 1].of;

                    of = packed(plus(of, _of));

                    // a sum that is 0, by the rules of fractions too
                    if ( (of.empty()) ||
                         ( (!varies(of)) && (number_sign(of) == 0) ) )
                    {
                        _a.parts.erase(_a.parts.begin() +
                                       static_cast<std::ptrdiff_t>(i - 1));
                    }

                    return;
                }

                if (way < 0)
                {
                    break;
                }

                --i;
            }

            const expr_form_part part = { _power, _of };

            _a.parts.insert(_a.parts.begin() +
                                static_cast<std::ptrdiff_t>(i),
                            part);

            return;
        }

        void
        shorten(
            series&     _a,
            std::size_t _size
        )
        {
            if (_a.parts.size() > _size)
            {
                _a.end   = _a.parts[_size].power;
                _a.exact = false;
                _a.parts.resize(_size);
            }

            while ( (!_a.exact)          &&
                    (!_a.parts.empty())  &&
                    (!stuck())           &&
                    (compare(_a.parts.back().power, _a.end) >= 0) )
            {
                _a.parts.pop_back();
            }

            return;
        }

        // ends_at
        //   the series _a says nothing past w^_end either.
        void
        ends_at(
            series&          _a,
            const expr_form& _end
        )
        {
            if ( (_a.exact) || (compare(_end, _a.end) < 0) )
            {
                _a.end = _end;
            }

            _a.exact = false;

            return;
        }

        // first_power
        //   the power of the first part of _a, or of what it may begin at.
        static const expr_form&
        first_power(
            const series& _a
        )
        {
            return ( (_a.parts.empty()) ? _a.end : _a.parts[0].power );
        }

        // series_plus, series_scaled, series_times
        //   _a + _b; _of w^_power _a; and _a _b; each to _size parts.
        series
        series_plus(
            const series& _a,
            const series& _b,
            std::size_t   _size
        )
        {
            series sum = _a;

            for (std::size_t i = 0; i < _b.parts.size(); ++i)
            {
                add_part(sum, _b.parts[i].power, _b.parts[i].of);
            }

            if (!_b.exact)
            {
                ends_at(sum, _b.end);
            }

            shorten(sum, _size);

            return sum;
        }

        series
        series_scaled(
            const series&    _a,
            const expr_form& _of,
            const expr_form& _power
        )
        {
            series made;

            made.exact = _a.exact;
            made.end   = ( (_a.exact) ? _a.end : plus(_a.end, _power) );

            for (std::size_t i = 0; ( (!stuck()) &&
                                      (i < _a.parts.size()) ); ++i)
            {
                const expr_form_part part = {
                    plus(_a.parts[i].power, _power),
                    packed(times(_a.parts[i].of, _of)) };

                if (!part.of.empty())
                {
                    made.parts.push_back(part);
                }
            }

            return made;
        }

        series
        series_times(
            const series& _a,
            const series& _b,
            std::size_t   _size
        )
        {
            // one of them one part, or 0
            if ( (_a.exact) && (_a.parts.size() < 2) )
            {
                return ( (_a.parts.empty())
                             ? _a
                             : series_scaled(_b, _a.parts[0].of,
                                             _a.parts[0].power) );
            }

            if ( (_b.exact) && (_b.parts.size() < 2) )
            {
                return series_times(_b, _a, _size);
            }

            series product;

            if (!_a.exact)
            {
                ends_at(product, plus(_a.end, first_power(_b)));
            }

            if (!_b.exact)
            {
                ends_at(product, plus(_b.end, first_power(_a)));
            }

            for (std::size_t i = 0; i < _a.parts.size(); ++i)
            {
                for (std::size_t j = 0; ( (!stuck()) &&
                                          (j < _b.parts.size()) ); ++j)
                {
                    const expr_form power_ = plus(_a.parts[i].power,
                                                  _b.parts[j].power);

                    // past the end, as all after it are
                    if ( (!product.exact) &&
                         (compare(power_, product.end) >= 0) )
                    {
                        break;
                    }

                    add_part(product, power_,
                             times(_a.parts[i].of, _b.parts[j].of));
                }
            }

            shorten(product, _size);

            return product;
        }

        // composed
        //   the sum of _each(k) _a^k, k from 0 to _size, _a falling to 0; what
        // is left past them.
        template<typename Each>
        series
        composed(
            const series& _a,
            const Each&   _each,
            std::size_t   _size
        )
        {
            series sum   = constant_series(number(_each(0)));
            series power_ = constant_series(number(value(1)));

            for (std::size_t k = 1; ( (!stuck()) && (k <= _size) ); ++k)
            {
                const value by = _each(k);

                power_ = series_times(power_, _a, _size);

                // all there is
                if ( (power_.exact) && (power_.parts.empty()) )
                {
                    return sum;
                }

                if (!by.is_exact())
                {
                    refuse();
                }
                else if (by != value(0))
                {
                    sum = series_plus(sum,
                                      series_scaled(power_, number(by),
                                                    expr_form()),
                                      _size);
                }
            }

            ends_at(sum,
                    scaled(first_power(_a),
                           value(static_cast<dj_math_imax>(_size + 1))));
            shorten(sum, _size);

            return sum;
        }

        // split
        //   _a, which does not grow, as what it settles on, written to _at,
        // and what falls to 0, to _rest.
        void
        split(
            const series& _a,
            expr_form&    _at,
            series&       _rest
        )
        {
            _rest = _a;
            _at   = expr_form();

            if ( (!_a.parts.empty()) &&
                 (number_sign(_a.parts[0].power) == -1) )
            {
                lose();
            }

            // not enough of it to say
            if ( (!_a.exact) && (number_sign(_a.end) != 1) )
            {
                m_short = true;
            }

            if ( (!stuck())           &&
                 (!_a.parts.empty())  &&
                 (_a.parts[0].power.empty()) )
            {
                _at = _a.parts[0].of;
                _rest.parts.erase(_rest.parts.begin());
            }

            return;
        }

        // unit
        //   _a as c w^e (1 + r), r falling to 0; c not 0, or above 0 with
        // _above, unless _sure.
        void
        unit(
            const series& _a,
            bool          _above,
            bool          _sure,
            expr_form&    _of,
            expr_form&    _power,
            series&       _rest
        )
        {
            // nothing of it known, or a pole
            if (_a.parts.empty())
            {
                m_short = ( (m_short) || (!_a.exact) );

                if (_a.exact)
                {
                    lose();
                }

                return;
            }

            _of    = _a.parts[0].of;
            _power = _a.parts[0].power;

            if ( (!_sure) &&
                 ( (_above) ? (sign(_of) != 1) : (!not_nothing(_of)) ) )
            {
                lose();

                return;
            }

            _rest = _a;
            _rest.parts.erase(_rest.parts.begin());
            _rest = series_scaled(_rest,
                                  power(_of, value(-1)),
                                  scaled(_power, value(-1)));

            return;
        }

        // series_power
        //   _a to the power _q; what it begins with not 0, or above 0 where
        // _q is not whole, unless _sure.
        series
        series_power(
            const series& _a,
            const value&  _q,
            bool          _sure,
            std::size_t   _size
        )
        {
            dj_math_imax n     = 0;
            const bool   whole = _q.to(n);
            expr_form    of;
            expr_form    at;
            series       rest;

            // a few factors
            if ( (whole) && (n > 0) && (n <= 4) )
            {
                series made = _a;

                for (dj_math_imax i = 1; ( (!stuck()) && (i < n) ); ++i)
                {
                    made = series_times(made, _a, _size);
                }

                return made;
            }

            unit(_a, !whole, _sure, of, at, rest);

            if (stuck())
            {
                return series();
            }

            return series_scaled(
                composed(rest,
                         [&_q](std::size_t _k) -> value
                         {
                             value by(1);

                             // the binomial coefficient
                             for (std::size_t i = 0; i < _k; ++i)
                             {
                                 const value j(static_cast<dj_math_imax>(i));

                                 by = (by * (_q - j)) / (j + value(1));
                             }

                             return by;
                         },
                         _size),
                power(of, _q, true),
                scaled(at, _q));
        }

        // series_of
        //   _a as a series in w.
        series
        series_of(
            const expr_form& _a,
            context&         _in
        )
        {
            series sum;

            for (std::size_t i = 0; ( (!stuck()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form                slow    =
                    number(product.coefficient);
                series                   made;

                // what w does not move
                if ( (product.exponent) && (!varies(*product.exponent)) )
                {
                    slow = times(slow, of_exponential(*product.exponent));
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    // 1 over what swings: bounded no more
                    if ( (kernel(product.factors[j].kernel).kind ==
                              expr_form_kind::swinging) &&
                         (product.factors[j].power < value(0)) )
                    {
                        lose();
                    }

                    if (is_slow(product.factors[j].kernel))
                    {
                        slow = times(slow,
                                     of_kernel(product.factors[j].kernel,
                                               product.factors[j].power));
                    }
                }

                made = constant_series(slow);

                if ( (product.exponent) && (varies(*product.exponent)) )
                {
                    made = series_times(made,
                                        exponential_series(*product.exponent,
                                                           _in),
                                        _in.size);
                }

                for (std::size_t j = 0; ( (!stuck()) &&
                                          (j < product.factors.size()) ); ++j)
                {
                    const expr_form_factor factor = product.factors[j];

                    if (is_slow(factor.kernel))
                    {
                        continue;
                    }

                    const series base = kernel_series(factor.kernel, _in);

                    if (stuck())
                    {
                        break;
                    }

                    made = series_times(made,
                                        series_power(base, factor.power,
                                                     false, _in.size),
                                        _in.size);
                }

                sum = series_plus(sum, made, _in.size);
            }

            return sum;
        }

        // is_slow
        //   whether the kernel _i is slower than w for certain, or no matter
        // what it does: one that does not vary, the variable, which w is e to
        // a power of, or one that swings.
        bool
        is_slow(
            std::size_t _i
        ) const
        {
            const expr_form_kernel& of = kernel(_i);

            return ( (!of.varies)                           ||
                     (of.kind == expr_form_kind::variable)  ||
                     (of.kind == expr_form_kind::swinging) );
        }

        // exponential_series
        //   e to _a in w: of what it settles on, by its ratio to the rate, a
        // power of w and a slower part; times the rest's series.
        series
        exponential_series(
            const expr_form& _a,
            context&         _in
        )
        {
            expr_form at;
            expr_form by;
            series    rest;

            split(series_of(_a, _in), at, rest);

            if (stuck())
            {
                return series();
            }

            // as fast as w: a power of it
            if (varies(at))
            {
                const reached to = limit(at).to;

                if ( (to == reached::above) || (to == reached::below) )
                {
                    const found ratio_ = limit(over(at, _in.rate));

                    if (ratio_.to != reached::finite)
                    {
                        lose();
                    }

                    by = ratio_.form;
                }
                else if (to != reached::finite)
                {
                    lose();
                }
            }

            if (stuck())
            {
                return series();
            }

            return series_scaled(
                composed(rest,
                         [](std::size_t _k) -> value
                         {
                             return factorial_part(_k);
                         },
                         _in.size),
                exponential(minus(at, times(by, _in.rate))),
                scaled(by, value(-1)));
        }

        // factorial_part
        //   1 / k!.
        static value
        factorial_part(
            std::size_t _k
        )
        {
            value by(1);

            for (std::size_t i = 2; i <= _k; ++i)
            {
                by = by / value(static_cast<dj_math_imax>(i));
            }

            return by;
        }

        // kernel_series
        //   the kernel _i, one that w may move, as a series in it.
        series
        kernel_series(
            std::size_t _i,
            context&    _in
        )
        {
            const std::map<std::size_t, series>::const_iterator known =
                _in.kernels.find(_i);

            if (known != _in.kernels.end())
            {
                return known->second;
            }

            const expr_form_kernel of     = kernel(_i);
            const series           inside = series_of(of.form, _in);
            series                 made;

            if (stuck())
            {
                return made;
            }

            // by kind
            switch (of.kind)
            {
                case expr_form_kind::sum:
                    made = inside;
                    break;
                case expr_form_kind::log:
                    made = logarithm_series(inside, _in);
                    break;
                case expr_form_kind::sine:
                    made = circular_series(inside, false, _in.size);
                    break;
                case expr_form_kind::cosine:
                    made = circular_series(inside, true, _in.size);
                    break;
                case expr_form_kind::atan:
                    made = arctangent_series(inside, _in.size);
                    break;
                case expr_form_kind::stirling:
                    made = stirling_series(inside, _i, _in.size);
                    break;
                case expr_form_kind::variable:
                case expr_form_kind::given:
                case expr_form_kind::prime:
                case expr_form_kind::pi:
                case expr_form_kind::unit:
                case expr_form_kind::swinging:
                default:
                    made = constant_series(of_kernel(_i, value(1)));
                    break;
            }

            if (!stuck())
            {
                _in.kernels[_i] = made;
            }

            return made;
        }

        // logarithm_series, circular_series, arctangent_series,
        // stirling_series
        //   a function's series in w, of its argument's, _a: of c w^e (1 + r),
        // log(c) - e rate + log(1 + r); of a + r, sin(a) cos(r) + cos(a)
        // sin(r), and the cosine's; atan(a) + atan(r / (1 + a^2 + a r)); and
        // Stirling's, in 1 / _a, whose terms past the sixth are not taken.
        series
        logarithm_series(
            const series& _a,
            context&      _in
        )
        {
            expr_form of;
            expr_form at;
            series    rest;

            unit(_a, true, false, of, at, rest);

            if (stuck())
            {
                return series();
            }

            return series_plus(
                constant_series(minus(logarithm(of, true),
                                      times(at, _in.rate))),
                composed(rest,
                         [](std::size_t _k) -> value
                         {
                             const dj_math_imax k =
                                 static_cast<dj_math_imax>(_k);

                             return ( (k == 0)
                                          ? value(0)
                                          : value::ratio(
                                                (k % 2 == 0) ? -1 : 1, k) );
                         },
                         _in.size),
                _in.size);
        }

        series
        circular_series(
            const series& _a,
            bool          _cosine,
            std::size_t   _size
        )
        {
            expr_form at;
            series    rest;
            series    made;

            split(_a, at, rest);

            // the two functions of the rest, times the other's of what it
            // settles on
            for (int odd = 0; ( (!stuck()) && (odd < 2) ); ++odd)
            {
                const expr_form by = circular(at, _cosine != (odd == 1));
                const series    of =
                    composed(rest,
                             [odd](std::size_t _k) -> value
                             {
                                 const bool other =
                                     ( (_k % 2 == 1) != (odd == 1) );
                                 const bool below = ( (_k % 4) > 1 );
                                 const value part = factorial_part(_k);

                                 return ( (other) ? value(0)
                                                  : ( (below) ? -part
                                                              : part ) );
                             },
                             _size);

                made = series_plus(
                    made,
                    series_scaled(of,
                                  ( ( (_cosine) && (odd == 1) )
                                        ? scaled(by, value(-1))
                                        : by ),
                                  expr_form()),
                    _size);
            }

            return made;
        }

        series
        arctangent_series(
            const series& _a,
            std::size_t   _size
        )
        {
            expr_form at;
            series    rest;

            split(_a, at, rest);

            if (stuck())
            {
                return series();
            }

            // less the angle of what it settles on
            if (!at.empty())
            {
                const series under = series_plus(
                    constant_series(plus(number(value(1)), times(at, at))),
                    series_scaled(rest, at, expr_form()),
                    _size);

                rest = series_times(rest,
                                    series_power(under, value(-1), real(at),
                                                 _size),
                                    _size);
            }

            return series_plus(
                constant_series(arctangent(at)),
                composed(rest,
                         [](std::size_t _k) -> value
                         {
                             const dj_math_imax k =
                                 static_cast<dj_math_imax>(_k);

                             return ( (k % 2 == 0)
                                          ? value(0)
                                          : value::ratio(
                                                (k % 4 == 1) ? 1 : -1, k) );
                         },
                         _size),
                _size);
        }

        series
        stirling_series(
            const series& _a,
            std::size_t   _i,
            std::size_t   _size
        )
        {
            // B(2k) / (2k (2k - 1)) of 1 / x^(2k - 1)
            static const dj_math_imax parts[6][2] = {
                { 1, 12 }, { -1, 360 }, { 1, 1260 }, { -1, 1680 },
                { 1, 1188 }, { -691, 360360 } };

            // of a slower part, as it is
            if (number_sign(first_power(_a)) != -1)
            {
                if ( (!_a.exact) || (_a.parts.size() > 1) )
                {
                    lose();
                }

                return constant_series(of_kernel(_i, value(1)));
            }

            const series under = series_power(_a, value(-1), false, _size);

            return ( (stuck())
                         ? series()
                         : composed(under,
                                    [](std::size_t _k) -> value
                                    {
                                        return ( (_k % 2 == 0)
                                                     ? value(0)
                                                     : value::ratio(
                                                           parts[_k / 2][0],
                                                           parts[_k / 2][1]) );
                                    },
                                    ( (_size < 12) ? _size : 12 )) );
        }

        // ---- the first part --------------------------------------------

        // leading_of
        //   the first part of _a, which varies, in its fastest part; more
        // parts are asked for while those found cancel.
        const leading&
        leading_of(
            const expr_form& _a
        )
        {
            const typename leadings::const_iterator known =
                m_leading.find(_a);

            if (known != m_leading.end())
            {
                return known->second;
            }

            const bool lost_before  = m_lost;
            const bool short_before = m_short;
            leading    made;

            m_lost  = false;
            m_short = false;

            // a limit within a limit, and so on: not without end
            if (++m_depth <= 48)
            {
                made = leading_at(_a);
            }

            --m_depth;
            m_lost  = lost_before;
            m_short = short_before;

            return (m_leading[_a] = made);
        }

        leading
        leading_at(
            expr_form _a
        )
        {
            leading made;
            context in;

            in.rate = rate_of(_a);

            if ( (lost()) || (in.rate.empty()) )
            {
                return made;
            }

            // the variable itself: e to it
            if (expr_form_order(in.rate, logarithm(variable(), true)) == 0)
            {
                std::map<std::size_t, expr_form> kernels;

                _a      = moved(_a, kernels);
                in.rate = variable();
            }

            for (in.size = 3; ( (!lost()) && (in.size <= 24) ); in.size *= 2)
            {
                m_short = false;
                in.kernels.clear();

                const series all = series_of(_a, in);

                if (lost())
                {
                    break;
                }

                if (m_short)
                {
                    continue;
                }

                if (!all.parts.empty())
                {
                    made.is    = leading::first;
                    made.power = all.parts[0].power;
                    made.of    = all.parts[0].of;

                    break;
                }

                if (all.exact)
                {
                    made.is = leading::nothing;

                    break;
                }

                if (number_sign(all.end) == 1)
                {
                    made.is = leading::vanishes;

                    break;
                }
            }

            // every part found cancels: 0, by the rules of fractions, or not
            // known
            if ( (made.is == leading::unknown)  &&
                 (!lost())                      &&
                 (cleared(_a).empty())          &&
                 (!refused()) )
            {
                made.is = leading::nothing;
            }

            return made;
        }

        typedef std::map<expr_form, leading, expr_form_before> leadings;

        leadings                         m_leading;
        std::map<std::size_t, expr_form> m_rates;
        bool                             m_generic;
        bool                             m_lost;
        bool                             m_short;
        int                              m_depth;
    };

    inline int
    expr_limit_solver::sign(
        const expr_form& _a
    )
    {
        const int plain = plain_sign(_a);

        if (plain != 2)
        {
            return plain;
        }

        if (!varies(_a))
        {
            return number_sign(_a);
        }

        const leading first = leading_of(_a);

        // the first part's, whose power of w is above 0 whatever it is
        return ( (first.is == leading::first)
                     ? sign(first.of)
                     : ( (first.is == leading::nothing) ? 0 : 2 ) );
    }

    inline expr_limit_solver::found
    expr_limit_solver::limit(
        const expr_form& _a
    )
    {
        found made = { reached::finite, _a };

        if (!varies(_a))
        {
            return made;
        }

        // a number times a power of the variable: where every other limit ends
        if ( (_a.products.size() == 1)                &&
             (!_a.products[0].factors.empty())        &&
             (_a.products[0].factors[0].kernel == 0)  &&
             (!varies(over(_a, of_kernel(0,
                                         _a.products[0].factors[0]
                                             .power)))) )
        {
            const int way = sign(_a);

            made.form = expr_form();

            if (_a.products[0].factors[0].power > value(0))
            {
                made.to = ( (way == 1)
                                ? reached::above
                                : ( (way == -1) ? reached::below
                                                : reached::unknown ) );
            }

            return made;
        }

        const leading first = leading_of(_a);

        made.form = expr_form();

        // 0, or past every part found and falling
        if ( (first.is == leading::nothing) ||
             (first.is == leading::vanishes) )
        {
            return made;
        }

        const int way = ( (first.is == leading::first)
                              ? number_sign(first.power)
                              : 2 );

        // by the first part's power of w: 0, the coefficient's, or without
        // bound
        switch (way)
        {
            case 1:
                return made;
            case 0:
                return limit(first.of);
            case -1:
                break;
            default:
                made.to = reached::unknown;

                return made;
        }

        const int above = sign(first.of);

        made.to = ( (above == 1)
                        ? reached::above
                        : ( (above == -1) ? reached::below
                                          : reached::unknown ) );

        return made;
    }


//==============================================================================
// 3.  A TERM'S LIMIT
//==============================================================================

    // 3.1
    // expr_limit_reader
    //   class: a term read as a form near the limit, its variable the form it
    // is given; every other part of it that does not read the variable, and
    // that the forms cannot take apart, one part of theirs, as it is written.
    class expr_limit_reader
    {
    public:
        expr_limit_reader(
            expr_limit_solver&       _solver,
            const expr_declarations& _declared
        )
            : m_solver(_solver),
              m_declared(_declared),
              m_names(),
              m_forms(),
              m_given()
        {}

        // name
        //   the variable _name read as the form _form, till forget_name.
        void
        name(
            const std::string& _name,
            const expr_form&   _form
        )
        {
            m_names.push_back(_name);
            m_forms.push_back(_form);

            return;
        }

        void
        forget_name()
        {
            m_names.pop_back();
            m_forms.pop_back();

            return;
        }

        // read
        //   _term as a form; lost where it is none.
        expr_form
        read(
            const expr_term& _term
        )
        {
            if (m_solver.lost())
            {
                return expr_form();
            }

            const bool      closed = !reads_name(_term);
            const expr_form made   = taken(_term);

            // a part that no rule takes apart, and that no name moves
            if ( (closed)               &&
                 (m_solver.lost())      &&
                 (!m_solver.refused())  &&
                 (is_number_like(_term)) )
            {
                m_solver.found_again();

                return given(_term);
            }

            return made;
        }

        // given
        //   _term, which reads no name, as a part of its own; real where
        // _real says so, or it is known to be.
        expr_form
        given(
            const expr_term& _term,
            bool             _real = false
        )
        {
            std::size_t i = 0;

            while ( (i < m_given.size()) &&
                    (!::djinterp::structural_equal<expr_op, expr_atom>(
                         m_given[i], _term)) )
            {
                ++i;
            }

            if (i == m_given.size())
            {
                m_given.push_back(_term);
            }

            const bool positive = expr_known_positive(_term, m_declared);

            return m_solver.given(i,
                                  _term,
                                  ( (_real) || (positive) ||
                                    (expr_known_real(_term, m_declared)) ),
                                  positive,
                                  D_NULLPTR);
        }

        // regular
        //   whether _term is continuous where the variables that have forms
        // have the numbers these are: each function of it is at the numbers
        // of its arguments, so that its limit there is its value; that written
        // to _x.
        bool
        regular(
            const expr_term& _term,
            expr_form&       _x
        )
        {
            // a leaf, or a part that no name moves
            if ( (!expr_is_application(_term)) || (!reads_name(_term)) )
            {
                _x = read(_term);

                return !m_solver.lost();
            }

            const expr_op&                op       = expr_op_of(_term);
            const std::vector<expr_term>& operands = expr_operands_of(_term);
            std::vector<expr_form>        x(operands.size());

            // no piecewise, no call that binds, and nothing of other kinds
            if (!is_number_like(_term))
            {
                return false;
            }

            for (std::size_t i = 0; i < operands.size(); ++i)
            {
                if (!regular(operands[i], x[i]))
                {
                    return false;
                }
            }

            if (!continuous(op, x, operands))
            {
                return false;
            }

            _x = applied(op, x);

            return !m_solver.lost();
        }

    private:
        typedef expr_limit_solver solver;

        // differs
        //   whether the number _a is known not to be 0, or with _above to be
        // above it.
        bool
        differs(
            const expr_form& _a,
            bool             _above
        )
        {
            const int way = m_solver.sign(_a);

            return ( (way == 1) || ( (way == -1) && (!_above) ) );
        }

        // continuous
        //   whether an operator or a function is, at the numbers _x of its
        // operands _operands.
        bool
        continuous(
            const expr_op&                _op,
            const std::vector<expr_form>& _x,
            const std::vector<expr_term>& _operands
        )
        {
            const std::string& name = _op.function;
            value              q(0);
            dj_math_imax       n    = 0;

            // the arithmetic
            if ( (_op.kind == expr_op_kind::pow) ||
                 ( (_op.kind == expr_op_kind::call) && (name == "pow") ) )
            {
                return ( (differs(_x[0], true)) ||
                         ( (!reads_name(_operands[1]))    &&
                           (m_solver.rational(_x[1], q))  &&
                           (q.to(n))                      &&
                           ( (n >= 0) || (differs(_x[0], false)) ) ) );
            }

            if (_op.kind != expr_op_kind::call)
            {
                return ( (_op.kind == expr_op_kind::div)
                             ? differs(_x[1], false)
                             : ( (_op.kind != expr_op_kind::mod) &&
                                 (_op.kind != expr_op_kind::factorial) ) );
            }

            // the functions of the reals
            for (std::size_t i = 0; i < _x.size(); ++i)
            {
                if (!m_solver.real(_x[i]))
                {
                    return ( (name == "exp") || (name == "sin")   ||
                             (name == "cos") || (name == "sinh")  ||
                             (name == "cosh") );
                }
            }

            const expr_form one = m_solver.number(value(1));

            if ( (name == "sqrt")  || (name == "log")    ||
                 (name == "log2")  || (name == "log10") )
            {
                return differs(_x[0], true);
            }

            if ( (name == "log1p") || (name == "acosh") )
            {
                return differs( (name == "log1p") ? m_solver.plus(_x[0], one)
                                                  : m_solver.minus(_x[0],
                                                                   one),
                                true);
            }

            if ( (name == "asin")  || (name == "acos")  ||
                 (name == "atanh") )
            {
                return differs(m_solver.minus(one, m_solver.times(_x[0],
                                                                  _x[0])),
                               true);
            }

            if (name == "tan")
            {
                return differs(m_solver.circular(_x[0], true), false);
            }

            if ( (name == "sign") || (name == "arg") )
            {
                return differs(_x[0], false);
            }

            if (name == "atan2")
            {
                return ( (differs(_x[1], true)) || (differs(_x[0], false)) );
            }

            // a rounding, between two steps
            if ( (name == "floor")  || (name == "ceil")  ||
                 (name == "trunc")  || (name == "round") )
            {
                const expr_form at =
                    ( (name == "round") ? m_solver.plus(_x[0],
                                                        m_solver.ratio(1, 2))
                                        : _x[0] );

                return ( (differs(m_solver.minus(at, m_solver.floored(at)),
                                  false)) &&
                         (!m_solver.lost()) );
            }

            return ( (name != "fmod")       &&
                     (name != "remainder")  &&
                     (name != "factorial") );
        }

        // reads_name
        //   whether _term reads a variable that has a form.
        bool
        reads_name(
            const expr_term& _term
        ) const
        {
            for (std::size_t i = 0; i < m_names.size(); ++i)
            {
                if (expr_holds_variable(_term, m_names[i]))
                {
                    return true;
                }
            }

            return false;
        }

        // is_number_like
        //   whether _term's value is a real or a complex number where it has
        // one: it holds no matrix, no quaternion and no truth value, no
        // infinity, and no call but the scalar functions'.
        bool
        is_number_like(
            const expr_term& _term
        ) const
        {
            // a leaf
            if (!expr_is_application(_term))
            {
                const expr_atom& atom = expr_atom_of(_term);

                if (atom.kind == expr_atom_kind::number)
                {
                    long double x = 0.0L;

                    return ( (expr_complex_real_number(atom.number))  &&
                             (atom.number.to(x))                      &&
                             (std::fabs(x) <=
                                  (std::numeric_limits<long double>::max)()) );
                }

                if (atom.kind == expr_atom_kind::constant)
                {
                    return ( (atom.text == "pi")  ||
                             (atom.text == "e")   ||
                             (atom.text == "im") );
                }

                const expr_domain domain =
                    expr_domain_of(m_declared, atom.text).domain;

                return ( (domain != expr_domain::matrix) &&
                         (domain != expr_domain::quaternion) );
            }

            const expr_op_kind            kind     = expr_op_of(_term).kind;
            const std::vector<expr_term>& operands = expr_operands_of(_term);
            bool                          scalar   =
                ( (kind == expr_op_kind::add)        ||
                  (kind == expr_op_kind::sub)        ||
                  (kind == expr_op_kind::mul)        ||
                  (kind == expr_op_kind::div)        ||
                  (kind == expr_op_kind::mod)        ||
                  (kind == expr_op_kind::pow)        ||
                  (kind == expr_op_kind::neg)        ||
                  (kind == expr_op_kind::pos)        ||
                  (kind == expr_op_kind::factorial)  ||
                  ( (kind == expr_op_kind::call) &&
                    (scalar_function(expr_op_of(_term).function,
                                     operands.size())) ) );

            for (std::size_t i = 0; ( (scalar) &&
                                      (i < operands.size()) ); ++i)
            {
                scalar = is_number_like(operands[i]);
            }

            return scalar;
        }

        // scalar_function
        //   whether _name of _count arguments is a function of numbers, and
        // gives one.
        static bool
        scalar_function(
            const std::string& _name,
            std::size_t        _count
        )
        {
            static const char* const one[] = {
                "sqrt", "cbrt", "sin", "cos", "tan", "asin", "acos", "atan",
                "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "exp",
                "exp2", "expm1", "log", "log2", "log10", "log1p", "abs",
                "sign", "floor", "ceil", "round", "trunc", "factorial",
                "real", "imag", "conj", "arg" };
            static const char* const two[] = { "atan2", "hypot", "pow",
                                               "fmod", "remainder" };

            for (std::size_t i = 0; ( (_count == 1) && (i < 32) ); ++i)
            {
                if (_name == one[i])
                {
                    return true;
                }
            }

            for (std::size_t i = 0; ( (_count == 2) && (i < 5) ); ++i)
            {
                if (_name == two[i])
                {
                    return true;
                }
            }

            return ( (_count > 0) && ( (_name == "min") ||
                                       (_name == "max") ) );
        }

        // taken
        //   _term taken apart: a leaf, an operator, or a call.
        expr_form
        taken(
            const expr_term& _term
        )
        {
            if (!expr_is_application(_term))
            {
                return leaf(_term);
            }

            const expr_op&                op       = expr_op_of(_term);
            const std::vector<expr_term>& operands = expr_operands_of(_term);

            if (op.kind == expr_op_kind::call)
            {
                return ( (expr_binding_of(op) == expr_binding::none)
                             ? call(op.function, operands)
                             : folded(_term) );
            }

            std::vector<expr_form> x;

            // the operands of the arithmetic alone
            if ( (operands.size() < 1)  ||
                 (operands.size() > 2)  ||
                 ( (operands.size() == 1) !=
                   ( (op.kind == expr_op_kind::neg)  ||
                     (op.kind == expr_op_kind::pos)  ||
                     (op.kind == expr_op_kind::factorial) ) ) )
            {
                return m_solver.lose();
            }

            for (std::size_t i = 0; i < operands.size(); ++i)
            {
                x.push_back(read(operands[i]));
            }

            return ( (m_solver.lost()) ? expr_form() : applied(op, x) );
        }

        // applied
        //   an operator of the arithmetic, or a function of numbers, of its
        // operands _x.
        expr_form
        applied(
            const expr_op&                _op,
            const std::vector<expr_form>& _x
        )
        {
            const std::vector<expr_form>& x = _x;

            // by kind
            switch (_op.kind)
            {
                case expr_op_kind::add:
                    return m_solver.plus(x[0], x[1]);
                case expr_op_kind::sub:
                    return m_solver.minus(x[0], x[1]);
                case expr_op_kind::mul:
                    return m_solver.times(x[0], x[1]);
                case expr_op_kind::div:
                    return m_solver.over(x[0], x[1]);
                case expr_op_kind::pow:
                    return raised(x[0], x[1]);
                case expr_op_kind::mod:
                    return rest_of(x[0], x[1], 0);
                case expr_op_kind::neg:
                    return m_solver.scaled(x[0], value(-1));
                case expr_op_kind::pos:
                    return x[0];
                case expr_op_kind::factorial:
                    return m_solver.factorial(x[0]);
                case expr_op_kind::call:
                    return function(_op.function, x);
                default:
                    break;
            }

            return m_solver.lose();
        }

        // leaf
        //   a number, exact or a part of its own; pi or e; or a variable: its
        // form, where it has one.
        expr_form
        leaf(
            const expr_term& _term
        )
        {
            const expr_atom& atom = expr_atom_of(_term);

            if (atom.kind == expr_atom_kind::variable)
            {
                for (std::size_t i = m_names.size(); i > 0; --i)
                {
                    if (m_names[i - 1] == atom.text)
                    {
                        return m_forms[i - 1];
                    }
                }

                return given(_term);
            }

            if (atom.kind == expr_atom_kind::constant)
            {
                if (atom.text == "e")
                {
                    return m_solver.of_exponential(
                        m_solver.number(value(1)));
                }

                return ( (atom.text == "pi")
                             ? m_solver.pi()
                             : ( (atom.text == "im") ? m_solver.imaginary()
                                                     : m_solver.lose() ) );
            }

            if (!is_number_like(_term))
            {
                return m_solver.lose();
            }

            if (atom.number.is_exact())
            {
                return m_solver.number(atom.number);
            }

            // a number that is not exact: its magnitude, a part of its own
            const bool             below = (atom.number < value(0));
            const value            size  = ( (below) ? -atom.number
                                                     : atom.number );
            const expr_form_number x     = expr_form_value(size);

            if (size == value(0))
            {
                return expr_form();
            }

            // its place past those of the parts not known
            return m_solver.scaled(
                m_solver.given(inexact_place(size),
                               expr_number(size), true, true, &x),
                value( (below) ? -1 : 1 ));
        }

        // inexact_place
        //   the place of the number _x among the parts given.
        std::size_t
        inexact_place(
            const value& _x
        )
        {
            const expr_term term = expr_number(_x);
            std::size_t     i    = 0;

            while ( (i < m_given.size()) &&
                    (!::djinterp::structural_equal<expr_op, expr_atom>(
                         m_given[i], term)) )
            {
                ++i;
            }

            if (i == m_given.size())
            {
                m_given.push_back(term);
            }

            return i;
        }

        // raised
        //   _a ^ _b: a rational power, or e to _b log(_a), of an _a above 0.
        expr_form
        raised(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            value q(0);

            if (m_solver.rational(_b, q))
            {
                return m_solver.power(_a, q);
            }

            // 0 to a power above 0
            if ( (_a.empty()) && (m_solver.sign(_b) == 1) )
            {
                return _a;
            }

            return m_solver.exponential(
                m_solver.times(_b, m_solver.logarithm(_a)));
        }

        // rest_of
        //   what is left of _a over _b: with _way 0 the floored quotient's,
        // mod; 1 the truncated one's, fmod; or 2 the nearest one's, remainder.
        expr_form
        rest_of(
            const expr_form& _a,
            const expr_form& _b,
            int              _way
        )
        {
            const expr_form of = m_solver.over(_a, _b);
            expr_form       whole;

            // by quotient
            switch (_way)
            {
                case 0:
                    whole = m_solver.floored(of);
                    break;
                case 1:
                    whole = truncated(of);
                    break;
                default:
                    whole = nearest(of);
                    break;
            }

            return m_solver.minus(_a, m_solver.times(whole, _b));
        }

        // truncated, nearest
        //   _a without its fraction; and the whole number nearest it, where it
        // is halfway between none.
        expr_form
        truncated(
            const expr_form& _a
        )
        {
            const int way = m_solver.sign(_a);

            return ( (way == 2)
                         ? m_solver.lose()
                         : m_solver.scaled(
                               m_solver.floored(m_solver.scaled(_a,
                                                                value(way))),
                               value(way)) );
        }

        expr_form
        nearest(
            const expr_form& _a
        )
        {
            const expr_form more = m_solver.plus(_a, m_solver.ratio(1, 2));
            const expr_form at   = m_solver.floored(more);

            // halfway: to the even one, which no side has
            return ( (m_solver.sign(m_solver.minus(more, at)) == 0)
                         ? m_solver.lose()
                         : at );
        }

        // call
        //   a function of the table's, of one argument, two or more.
        expr_form
        call(
            const std::string&            _name,
            const std::vector<expr_term>& _x
        )
        {
            // whose conditions the limit decides
            if (_name == "piecewise")
            {
                return branch(_x);
            }

            if (!scalar_function(_name, _x.size()))
            {
                return m_solver.lose();
            }

            std::vector<expr_form> x;

            for (std::size_t i = 0; i < _x.size(); ++i)
            {
                x.push_back(read(_x[i]));
            }

            return ( (m_solver.lost()) ? expr_form() : function(_name, x) );
        }

        // function
        //   a function of numbers, _name, of its arguments _x.
        expr_form
        function(
            const std::string&            _name,
            const std::vector<expr_form>& _x
        )
        {
            const std::vector<expr_form>& x = _x;

            // the greatest or the least
            if ( (_name == "min") || (_name == "max") )
            {
                expr_form best = x[0];

                for (std::size_t i = 1; i < x.size(); ++i)
                {
                    const int way = m_solver.sign(m_solver.minus(x[i],
                                                                 best));

                    if (way == 2)
                    {
                        return m_solver.lose();
                    }

                    best = ( ( (way == 1) == (_name == "max") ) ? x[i]
                                                                : best );
                }

                return best;
            }

            return ( (x.size() == 2) ? of_two(_name, x[0], x[1])
                                     : of_one(_name, x[0]) );
        }

        // of_two
        //   a function of two arguments.
        expr_form
        of_two(
            const std::string& _name,
            const expr_form&   _a,
            const expr_form&   _b
        )
        {
            if (_name == "pow")
            {
                return raised(_a, _b);
            }

            if (_name == "fmod")
            {
                return rest_of(_a, _b, 1);
            }

            if (_name == "remainder")
            {
                return rest_of(_a, _b, 2);
            }

            // hypot(a, b)
            if (_name == "hypot")
            {
                return ( ( (m_solver.real(_a)) && (m_solver.real(_b)) )
                             ? square_root(m_solver.plus(
                                   m_solver.times(_a, _a),
                                   m_solver.times(_b, _b)))
                             : m_solver.lose() );
            }

            // atan2(y, x)
            const int       across = m_solver.sign(_b);
            const int       up     = m_solver.sign(_a);
            const expr_form half   = m_solver.scaled(m_solver.pi(),
                                                     value::ratio(1, 2));

            if ( (across == 2) || (up == 2) || ( (across == 0) &&
                                                 (up == 0) ) )
            {
                return m_solver.lose();
            }

            if (across == 0)
            {
                return m_solver.scaled(half, value(up));
            }

            const expr_form angle =
                m_solver.arctangent(m_solver.over(_a, _b));

            return ( (across == 1)
                         ? angle
                         : m_solver.plus(angle,
                                         m_solver.scaled(
                                             m_solver.pi(),
                                             value( (up == -1) ? -1
                                                               : 1 ))) );
        }

        // square_root
        //   the square root of _a, 0 or above.
        expr_form
        square_root(
            const expr_form& _a
        )
        {
            return m_solver.power(_a, value::ratio(1, 2));
        }

        // of_one
        //   a function of one argument, _a: by the exponential, the
        // logarithm, the circular functions and the arctangent, or by the
        // argument's sign.
        expr_form
        of_one(
            const std::string& _name,
            const expr_form&   _a
        )
        {
            const expr_form one = m_solver.number(value(1));

            if ( (_name == "sqrt") || (_name == "cbrt") )
            {
                const int way = ( (_name == "cbrt") ? m_solver.sign(_a)
                                                    : 1 );

                return ( (way == 2)
                             ? m_solver.lose()
                             : m_solver.scaled(
                                   m_solver.power(
                                       m_solver.scaled(_a, value(way)),
                                       value::ratio(
                                           1, (_name == "sqrt") ? 2 : 3)),
                                   value(way)) );
            }

            if ( (_name == "sin") || (_name == "cos") )
            {
                return m_solver.circular(_a, _name == "cos");
            }

            if (_name == "tan")
            {
                return m_solver.over(m_solver.circular(_a, false),
                                     m_solver.circular(_a, true));
            }

            if (_name == "atan")
            {
                return m_solver.arctangent(_a);
            }

            if ( (_name == "asin") || (_name == "acos") )
            {
                return arc(_a, _name == "acos");
            }

            if ( (_name == "exp") || (_name == "expm1") )
            {
                const expr_form made = m_solver.exponential(_a);

                return ( (_name == "exp") ? made
                                          : m_solver.minus(made, one) );
            }

            if (_name == "exp2")
            {
                return raised(m_solver.number(value(2)), _a);
            }

            if ( (_name == "log")    ||
                 (_name == "log1p")  ||
                 (_name == "log2")   ||
                 (_name == "log10") )
            {
                const expr_form made = m_solver.logarithm(
                    (_name == "log1p") ? m_solver.plus(_a, one) : _a);

                return ( ( (_name == "log2") || (_name == "log10") )
                             ? m_solver.over(
                                   made,
                                   m_solver.logarithm(m_solver.number(
                                       value( (_name == "log2") ? 2
                                                                : 10 ))))
                             : made );
            }

            if (_name == "factorial")
            {
                return m_solver.factorial(_a);
            }

            if ( (_name == "abs")   ||
                 (_name == "sign")  ||
                 (_name == "arg") )
            {
                const expr_form way = m_solver.signum(_a);

                return ( (_name == "abs")
                             ? m_solver.absolute(_a)
                             : ( (_name == "sign")
                                     ? way
                                     : m_solver.scaled(
                                           m_solver.minus(
                                               m_solver.times(way, way), way),
                                           value::ratio(1, 2)) ) );
            }

            return ( (_name.find("inh") + 1 == 0)  &&
                     (_name.find("osh") + 1 == 0)  &&
                     (_name.find("anh") + 1 == 0) )
                       ? part_of(_name, _a)
                       : hyperbolic(_name, _a);
        }

        // arc
        //   asin(_a), the arctangent of _a over sqrt(1 - _a^2), or pi/2 less
        // it, acos(_a).
        expr_form
        arc(
            const expr_form& _a,
            bool             _cosine
        )
        {
            const expr_form half  = m_solver.scaled(m_solver.pi(),
                                                    value::ratio(1, 2));
            const expr_form under = m_solver.minus(
                m_solver.number(value(1)),
                m_solver.times(_a, _a));
            const int       inside = m_solver.sign(under);
            expr_form       angle;

            // past 1, no real number
            if ( (inside == 2) || (inside == -1) )
            {
                return m_solver.lose();
            }

            angle = ( (inside == 0)
                          ? m_solver.times(half, m_solver.signum(_a))
                          : m_solver.arctangent(
                                m_solver.over(_a, square_root(under))) );

            return ( (_cosine) ? m_solver.minus(half, angle) : angle );
        }

        // hyperbolic
        //   sinh, cosh and tanh by e to _a, and their inverses by logarithms;
        // asinh of what is below 0 by its negative's.
        expr_form
        hyperbolic(
            const std::string& _name,
            const expr_form&   _a
        )
        {
            const expr_form one  = m_solver.number(value(1));
            const expr_form up   = m_solver.exponential(_a);
            const expr_form down = m_solver.exponential(
                m_solver.scaled(_a, value(-1)));
            const value     half = value::ratio(1, 2);

            if (_name == "sinh")
            {
                return m_solver.scaled(m_solver.minus(up, down), half);
            }

            if (_name == "cosh")
            {
                return m_solver.scaled(m_solver.plus(up, down), half);
            }

            if (_name == "tanh")
            {
                return m_solver.over(m_solver.minus(up, down),
                                     m_solver.plus(up, down));
            }

            if (_name == "atanh")
            {
                return m_solver.scaled(
                    m_solver.minus(
                        m_solver.logarithm(m_solver.plus(one, _a)),
                        m_solver.logarithm(m_solver.minus(one, _a))),
                    half);
            }

            const expr_form square = m_solver.times(_a, _a);

            if (_name == "acosh")
            {
                return m_solver.logarithm(
                    m_solver.plus(_a, square_root(m_solver.minus(square,
                                                                 one))));
            }

            const int way = m_solver.sign(_a);

            return ( (way == 2)
                         ? m_solver.lose()
                         : m_solver.scaled(
                               m_solver.logarithm(m_solver.plus(
                                   m_solver.scaled(_a, value(way)),
                                   square_root(m_solver.plus(square, one)))),
                               value(way)) );
        }

        // part_of
        //   a rounding, or a part of a number that is real.
        expr_form
        part_of(
            const std::string& _name,
            const expr_form&   _a
        )
        {
            if (_name == "floor")
            {
                return m_solver.floored(_a);
            }

            if (_name == "ceil")
            {
                return m_solver.scaled(
                    m_solver.floored(m_solver.scaled(_a, value(-1))),
                    value(-1));
            }

            if (_name == "trunc")
            {
                return truncated(_a);
            }

            // half away from 0
            if (_name == "round")
            {
                const int way = m_solver.sign(_a);

                return ( (way == 2)
                             ? m_solver.lose()
                             : m_solver.scaled(
                                   m_solver.floored(m_solver.plus(
                                       m_solver.scaled(_a, value(way)),
                                       m_solver.ratio(1, 2))),
                                   value(way)) );
            }

            if (!m_solver.real(_a))
            {
                return m_solver.lose();
            }

            return ( (_name == "imag") ? expr_form() : _a );
        }

        // branch
        //   piecewise's branch that holds near the limit.
        expr_form
        branch(
            const std::vector<expr_term>& _x
        )
        {
            std::size_t i = 0;

            for (; i + 1 < _x.size(); i += 2)
            {
                const int holds = truth(_x[i]);

                if (holds == 2)
                {
                    return m_solver.lose();
                }

                if (holds == 1)
                {
                    return read(_x[i + 1]);
                }
            }

            return ( (i < _x.size()) ? read(_x[i]) : m_solver.lose() );
        }

        // truth
        //   whether a condition holds near the limit, 1 or 0; or 2 where that
        // is not known, by Kleene's logic.
        int
        truth(
            const expr_term& _term
        )
        {
            // true or false
            if (!expr_is_application(_term))
            {
                const bool named = expr_is_constant(_term);

                return ( ( (named) && (expr_atom_of(_term).text == "true") )
                             ? 1
                             : ( ( (named) &&
                                   (expr_atom_of(_term).text == "false") )
                                     ? 0
                                     : 2 ) );
            }

            const expr_op&                op       = expr_op_of(_term);
            const std::vector<expr_term>& operands = expr_operands_of(_term);
            const bool                    all      =
                ( (op.kind == expr_op_kind::logical_and) ||
                  ( (op.kind == expr_op_kind::call) &&
                    (op.function == "all_of") ) );
            const bool                    any      =
                ( (op.kind == expr_op_kind::logical_or) ||
                  ( (op.kind == expr_op_kind::call) &&
                    (op.function == "any_of") ) );

            if ( (op.kind == expr_op_kind::logical_not) &&
                 (operands.size() == 1) )
            {
                const int of = truth(operands[0]);

                return ( (of == 2) ? 2 : 1 - of );
            }

            // the one truth that decides, else unknown where one is
            if ( (all) || (any) )
            {
                int whole = ( (all) ? 1 : 0 );

                for (std::size_t i = 0; i < operands.size(); ++i)
                {
                    const int of = truth(operands[i]);

                    if (of == ( (all) ? 0 : 1 ))
                    {
                        return of;
                    }

                    whole = ( (of == 2) ? 2 : whole );
                }

                return whole;
            }

            return ( (operands.size() == 2) ? relation(op.kind, operands)
                                            : 2 );
        }

        // relation
        //   whether a relation of two numbers holds near the limit, by the
        // sign of their difference.
        int
        relation(
            expr_op_kind                  _kind,
            const std::vector<expr_term>& _x
        )
        {
            if ( (_kind != expr_op_kind::eq)  &&
                 (_kind != expr_op_kind::ne)  &&
                 (_kind != expr_op_kind::lt)  &&
                 (_kind != expr_op_kind::le)  &&
                 (_kind != expr_op_kind::gt)  &&
                 (_kind != expr_op_kind::ge) )
            {
                return 2;
            }

            const expr_form gap = m_solver.minus(read(_x[0]), read(_x[1]));
            const int       way = ( (m_solver.lost()) ? 2
                                                      : m_solver.sign(gap) );

            if (way == 2)
            {
                return 2;
            }

            // by relation
            switch (_kind)
            {
                case expr_op_kind::eq: return ( (way == 0) ? 1 : 0 );
                case expr_op_kind::ne: return ( (way != 0) ? 1 : 0 );
                case expr_op_kind::lt: return ( (way < 0) ? 1 : 0 );
                case expr_op_kind::le: return ( (way <= 0) ? 1 : 0 );
                case expr_op_kind::gt: return ( (way > 0) ? 1 : 0 );
                case expr_op_kind::ge:
                default:
                    break;
            }

            return ( (way >= 0) ? 1 : 0 );
        }

        // folded
        //   a sum or a product of the text's own, of no more than 64 whole
        // indices, written out.
        expr_form
        folded(
            const expr_term& _term
        )
        {
            const expr_result<expr_bound> read_ = expr_bound_of(_term);
            dj_math_imax                  first = 0;
            dj_math_imax                  last  = 0;

            if ( (read_.is_err())                                      ||
                 ( (read_.value().binding != expr_binding::sum) &&
                   (read_.value().binding != expr_binding::product) )  ||
                 (!expr_exact_whole(read_.value().bounds[0]))          ||
                 (!expr_exact_whole(read_.value().bounds[1])) )
            {
                return m_solver.lose();
            }

            const expr_bound& bound = read_.value();
            const bool        sums  = (bound.binding == expr_binding::sum);
            expr_form         whole = m_solver.number(value( (sums) ? 0
                                                                    : 1 ));

            static_cast<void>(
                expr_atom_of(bound.bounds[0]).number.to(first));
            static_cast<void>(expr_atom_of(bound.bounds[1]).number.to(last));

            if ( (last >= first) &&
                 (static_cast<dj_math_umax>(last) -
                      static_cast<dj_math_umax>(first) >= 64) )
            {
                return m_solver.lose();
            }

            for (dj_math_imax k = first; ( (!m_solver.lost()) &&
                                           (k <= last) ); ++k)
            {
                name(bound.variable, m_solver.number(value(k)));

                const expr_form term = read(bound.body);

                forget_name();
                whole = ( (sums) ? m_solver.plus(whole, term)
                                 : m_solver.times(whole, term) );
            }

            return whole;
        }

        solver&                  m_solver;
        const expr_declarations& m_declared;
        std::vector<std::string> m_names;
        std::vector<expr_form>   m_forms;
        std::vector<expr_term>   m_given;
    };

    // 3.2
    // expr_infinite_point
    //   function: 1 or -1 where _point is inf or -inf, and 0 for any other
    // term.
    inline int
    expr_infinite_point(
        const expr_term& _point
    )
    {
        long double x = 0.0L;

        // a sign before one
        if (expr_is_application(_point))
        {
            const expr_op_kind kind = expr_op_of(_point).kind;

            return ( (kind == expr_op_kind::neg)
                         ? -expr_infinite_point(expr_operands_of(_point)[0])
                         : ( (kind == expr_op_kind::pos)
                                 ? expr_infinite_point(
                                       expr_operands_of(_point)[0])
                                 : 0 ) );
        }

        if (expr_is_constant(_point))
        {
            return ( ( (expr_atom_of(_point).text == "inf") ||
                       (expr_atom_of(_point).text == "infinity") ) ? 1
                                                                   : 0 );
        }

        return ( ( (expr_is_number(_point))             &&
                   (expr_atom_of(_point).number.to(x))  &&
                   (std::isinf(x)) )
                     ? ( (x > 0.0L) ? 1 : -1 )
                     : 0 );
    }

    // expr_limit_exact
    //   function: the limit of _body as _variable nears _point, by rules, from
    // the side _options give, or both, whose limits must be one; the domains
    // of the term's other variables _declared's. A finite one is a term, not
    // simplified.
    inline expr_limit_found
    expr_limit_exact(
        const expr_term&          _body,
        const std::string&        _variable,
        const expr_term&          _point,
        const expr_limit_options& _options,
        const expr_declarations&  _declared
    )
    {
        typedef expr_limit_reached reached;

        expr_limit_solver        solver(_options.steps, _options.generic);
        expr_limit_reader        reader(solver, _declared);
        const int                end     = expr_infinite_point(_point);
        // the point's own variable is a real number, as it has to be
        const expr_form          at      =
            ( (end != 0)
                  ? expr_form()
                  : ( (expr_is_variable(_point)) ? reader.given(_point, true)
                                                 : reader.read(_point) ) );
        expr_limit_solver::found sides[2];
        expr_limit_found         answer;
        const bool               both    =
            ( (end == 0) && (_options.side == expr_limit_side::both) );
        const int                first   =
            ( ( (end == 0) && (_options.side == expr_limit_side::left) )
                  ? 1
                  : 0 );

        // where the term is continuous: its value there
        if (end == 0)
        {
            expr_form x;

            reader.name(_variable, at);

            if ( (!solver.lost()) && (reader.regular(_body, x)) )
            {
                answer.reached = reached::finite;
                answer.term    = expr_substitute(_body, _variable, _point);

                return answer;
            }

            reader.forget_name();
            solver.found_again();
        }

        // from above, or from below, or both
        for (int side = first; side < ( (both) ? 2 : first + 1 ); ++side)
        {
            const expr_form step =
                ( (end != 0)
                      ? solver.scaled(solver.variable(), value(end))
                      : solver.scaled(
                            solver.of_kernel(0, value(-1)),
                            value( (side == 0) ? 1 : -1 )) );

            reader.name(_variable, solver.plus(at, step));

            const expr_form form = reader.read(_body);

            reader.forget_name();
            sides[side].to = reached::unknown;

            if (!solver.lost())
            {
                sides[side] = solver.limit(form);
            }

            if ( (solver.lost()) || (sides[side].to == reached::unknown) )
            {
                return answer;
            }
        }

        // two sides, which may differ
        if (both)
        {
            const int gap =
                ( ( (sides[0].to == reached::finite) &&
                    (sides[1].to == reached::finite) )
                      ? solver.sign(solver.minus(sides[0].form,
                                                 sides[1].form))
                      : ( (sides[0].to == sides[1].to) ? 0 : 1 ) );

            if (gap != 0)
            {
                answer.reached = ( (gap == 2) ? reached::unknown
                                              : reached::nowhere );

                return answer;
            }
        }

        answer.reached = sides[first].to;

        if (answer.reached == reached::finite)
        {
            answer.term = solver.term_of(sides[first].form);
        }

        return ( (solver.refused()) ? expr_limit_found() : answer );
    }

    // expr_limit_term
    //   function: what expr_limit_exact says of a limit; and where it has one
    // the limit as a term, inf or -inf among them, written to _out.
    inline expr_limit_reached
    expr_limit_term(
        const expr_term&          _body,
        const std::string&        _variable,
        const expr_term&          _point,
        const expr_limit_options& _options,
        const expr_declarations&  _declared,
        expr_term&                _out
    )
    {
        const expr_limit_found found = expr_limit_exact(_body, _variable,
                                                        _point, _options,
                                                        _declared);

        // by what they say
        switch (found.reached)
        {
            case expr_limit_reached::finite:
                _out = found.term;
                break;
            case expr_limit_reached::above:
                _out = expr_constant("inf");
                break;
            case expr_limit_reached::below:
                _out = expr_application(expr_op(expr_op_kind::neg),
                                        expr_constant("inf"));
                break;
            case expr_limit_reached::nowhere:
            case expr_limit_reached::unknown:
            default:
                break;
        }

        return found.reached;
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_LIMIT_EXACT_HPP
