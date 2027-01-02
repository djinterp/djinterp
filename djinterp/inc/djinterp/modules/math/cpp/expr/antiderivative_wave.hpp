/*******************************************************************************
* djinterp [math]                                        antiderivative_wave.hpp
*
* The antiderivatives of exponentials and waves in the forms of an integrand
* (antiderivative_form.hpp), and what a rule that substitutes one variable for
* another needs.
*   MULTIPLES. A rational function r times a part t whose slope over itself is
* rational, as e ^ (x ^ 2)'s, a root's and x ^ n's are, has an antiderivative
* that is another rational function q times t, or none that is one: q' + (t' /
* t) q = r is solved for q, from its greatest power down (multiple_integral).
* Circular and hyperbolic functions of polynomials are such multiples, by e to
* im times each argument, or to each, and are written back as they were.
*   ANGLES. A rational function of the sine s and the cosine c of one angle, or
* of hyperbolic ones, is (c a(s) + s b(s^2) + d(s^2)) / e(s^2): the first by s,
* the second by c, the third by the tangent; or all of it by the tangent of half
* the angle, whichever is the simpler. Of several multiples of one angle, and of
* phases, by the rules of an angle's sum.
*   A SUBSTITUTION gives the new variable the place of the old one, the kernels
* made meanwhile its own (entered, left); its antiderivative found, the old
* one's form is put for it (substituted).
*   STEPS. Step 28 (4d) made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: antiderivative_rule.hpp's rules are of this class.
*
* OPTIONS
* -------
*   expr_antiderivative_options (antiderivative_options.hpp), as
* antiderivative_rule.hpp has them.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_wave.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WAVES
    -----
    1.  expr_wave_calculus
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WAVE_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WAVE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax, dj_rational
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./antiderivative_form.hpp"      // expr_form_fraction, ...
#include "./antiderivative_options.hpp"   // expr_antiderivative_options
#include "./antiderivative_rational.hpp"  // expr_rational_calculus
#include "./domain.hpp"                   // expr_declarations


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  WAVES
//==============================================================================

    // 1.1
    // expr_wave_calculus
    //   class: the calculus of an integrand's forms with that of the
    // exponentials and waves among them, and of a variable substituted for
    // another; what finds the antiderivative of any form is its solver's.
    class expr_wave_calculus
        : public expr_rational_calculus
    {
    public:
        expr_wave_calculus(
            const expr_antiderivative_options& _options,
            const std::string&                 _variable,
            const expr_declarations&           _declared
        )
            : expr_rational_calculus(_options, _variable, _declared),
              m_last_scope(0),
              m_angle_left(),
              m_weights()
        {}

        virtual ~expr_wave_calculus()
        {}

        // integral, by_part, quotient_rule
        //   the solver's: whether an antiderivative of _f is found, and it, to
        // _out: by any rule; where _f is g(_u) times the slope of _u, with
        // _lighter where g is of less weight than _f; and by what divides.
        virtual bool
        integral(
            const expr_form& _f,
            expr_form&       _out
        ) = 0;

        virtual bool
        by_part(
            const expr_form& _f,
            const expr_form& _u,
            expr_form&       _out,
            bool             _lighter
        ) = 0;

        virtual bool
        quotient_rule(
            const expr_form& _f,
            expr_form&       _out
        ) = 0;

    protected:
        // ---- another variable ------------------------------------------

        // place_of
        //   struct: another variable's, taken in the first's place: the scope,
        // and what the first was known to be.
        struct place_of
        {
            std::size_t scope;
            bool        real;
            bool        positive;
        };

        // entered, left
        //   the variable _u is in the place of the one there was, real and
        // above 0 where _u is, its kernels its own; and the one there was in
        // its place again.
        place_of
        entered(
            const expr_form& _u
        )
        {
            const place_of was = { m_scope, m_kernels[0].real,
                                   m_kernels[0].positive };

            m_scope               = ++m_last_scope;
            m_kernels[0].real     = is_real(_u);
            m_kernels[0].positive = above(_u);

            return was;
        }

        void
        left(
            const place_of& _was
        )
        {
            m_scope               = _was.scope;
            m_kernels[0].real     = _was.real;
            m_kernels[0].positive = _was.positive;

            return;
        }

        // substituted
        //   whether an antiderivative of _g, a form in the variable that was
        // entered in the place of _was's, is found; _was's left in its place
        // again, and it with _u for that variable, to _out.
        bool
        substituted(
            const expr_form& _g,
            const expr_form& _u,
            const place_of&  _was,
            expr_form&       _out
        )
        {
            expr_form  found;
            const bool known = ( (!lost()) && (integral(_g, found)) );

            left(_was);

            if (known)
            {
                _out = composed(found, _u);
            }

            return ( (known) && (!lost()) );
        }

        // rational_rule
        //   a rational function: what of it stands over one product and is that
        // of a slope (slope_integral), each by itself; of the rest a
        // polynomial, and the parts of the factors of what divides; in x ^ n
        // where it is one of that times x ^ (n - 1).
        bool
        rational_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form left = _f;
            expr_form slopes;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form alike;
                expr_form other;
                expr_form found;

                if ( (left.empty()) || (!is_over_a_sum(_f.products[i])) )
                {
                    continue;
                }

                for (std::size_t j = 0; j < left.products.size(); ++j)
                {
                    expr_form& side =
                        ( (is_over_the_same(left.products[j],
                                            _f.products[i])) ? alike : other );

                    side = plus(side, of_product(left.products[j]));
                }

                expr_form_fraction part;

                if ( (fraction_of(alike, part)) &&
                     (slope_integral(part, found)) )
                {
                    slopes = plus(slopes, found);
                    left   = other;
                }

                found_again();
            }

            expr_form_fraction fraction;

            if ( (lost()) || (left.empty()) )
            {
                _out = slopes;

                return !lost();
            }

            if (!fraction_of(left, fraction))
            {
                return false;
            }

            if ( ( (!fraction.under.empty()) && (thinned(left, _out)) ) ||
                 ( (factored(fraction)) &&
                   (fraction_integral(fraction, _out)) ) )
            {
                _out = plus(slopes, _out);

                return !lost();
            }

            return false;
        }

        // is_over_a_sum, is_over_the_same
        //   whether the product _a has a sum that varies beneath; and whether
        // what _a and _b have beneath but for the variable is the same.
        bool
        is_over_a_sum(
            const expr_form_product& _a
        ) const
        {
            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                if ( (_a.factors[i].kernel != 0)            &&
                     (kernel(_a.factors[i].kernel).varies)  &&
                     (_a.factors[i].power < value(0)) )
                {
                    return true;
                }
            }

            return false;
        }

        bool
        is_over_the_same(
            const expr_form_product& _a,
            const expr_form_product& _b
        ) const
        {
            const expr_form_product* sides[2] = { &_a, &_b };

            for (int side = 0; side < 2; ++side)
            {
                const std::vector<expr_form_factor>& factors =
                    sides[side]->factors;

                for (std::size_t i = 0; i < factors.size(); ++i)
                {
                    if ( (factors[i].kernel != 0)            &&
                         (kernel(factors[i].kernel).varies)  &&
                         (factors[i].power < value(0))       &&
                         (power_of(*sides[1 - side], factors[i].kernel) !=
                              factors[i].power) )
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // power_rule, thinned
        //   _f times dx as a function of x ^ n times d(x ^ n), where it is one:
        // n the greatest number that divides each power of x in x _f(x).
        bool
        power_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            return thinned(_f, _out);
        }

        bool
        thinned(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            const expr_form   more = times(_f, variable());
            std::vector<bool> seen;
            dj_math_imax      n    = 0;

            if ( (!common_power(more, n, seen)) || (n < 2) )
            {
                return false;
            }

            const expr_form u   = of_kernel(0, value(n));
            const place_of  was = entered(u);
            const expr_form g   = raised_by(more, 0, value::ratio(1, n),
                                            variable());

            return substituted(scaled(times(g, of_kernel(0, value(-1))),
                                      value::ratio(1, n)),
                               u, was, _out);
        }

        // common_power
        //   whether every power of the variable in _a is whole; and the
        // greatest number that divides them and _n, to _n.
        bool
        common_power(
            const expr_form&   _a,
            dj_math_imax&      _n,
            std::vector<bool>& _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent)                  &&
                     (new_to(_seen, *product.exponent))  &&
                     (!common_power(*product.exponent, _n, _seen)) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_factor& factor = product.factors[j];
                    dj_math_imax            n      = 0;

                    if ( (factor.kernel == 0)
                             ? (!factor.power.to(n))
                             : ( (new_to(_seen, factor.kernel)) &&
                                 (!common_power(kernel(factor.kernel).form,
                                                _n, _seen)) ) )
                    {
                        return false;
                    }

                    _n = ( (factor.kernel == 0)
                               ? expr_gcd(_n, (n < 0) ? -n : n)
                               : _n );
                }
            }

            return true;
        }

        // raised_by
        //   _a with _u for the variable, but for the kernel _kernel, which to a
        // power p is the variable to p _by.
        expr_form
        raised_by(
            const expr_form& _a,
            std::size_t      _kernel,
            const value&     _by,
            const expr_form& _u
        )
        {
            m_raising = true;
            m_raised  = _kernel;
            m_by      = _by;
            m_instead = expr_form();

            const expr_form made = composed(_a, _u);

            m_raising = false;

            return made;
        }

        // instead_of
        //   _a with the form _by for the kernel _kernel.
        expr_form
        instead_of(
            const expr_form& _a,
            std::size_t      _kernel,
            const expr_form& _by
        )
        {
            m_raising = true;
            m_raised  = _kernel;
            m_instead = _by;

            const expr_form made = composed(_a, variable());

            m_raising = false;

            return made;
        }

        // ---- of a form -------------------------------------------------

        // varying_of
        //   the products of _a that vary.
        expr_form
        varying_of(
            const expr_form& _a
        ) const
        {
            expr_form made;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                if (varies(of_product(_a.products[i])))
                {
                    made.products.push_back(_a.products[i]);
                }
            }

            return made;
        }

        // without
        //   the product _a without the kernel _l.
        expr_form
        without(
            const expr_form_product& _a,
            std::size_t              _l
        ) const
        {
            expr_form_product rest = _a;

            for (std::size_t i = 0; i < rest.factors.size(); ++i)
            {
                if (rest.factors[i].kernel == _l)
                {
                    rest.factors.erase(rest.factors.begin() +
                                       static_cast<std::ptrdiff_t>(i));

                    break;
                }
            }

            return of_product(rest);
        }

        // weight
        //   how much there is of _a: its products and their factors, and what
        // those hold, each kernel's and each argument's worked out once, as one
        // stays what it is; or as much as is counted.
        std::size_t
        weight(
            const expr_form& _a
        ) const
        {
            const std::size_t most = static_cast<std::size_t>(-1) / 4;
            std::size_t       sum  = 0;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                sum += 1;

                if (product.exponent)
                {
                    sum += held_weight((2 * product.exponent->place) + 1,
                                       *product.exponent);
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const std::size_t at = product.factors[j].kernel;

                    sum = ( (sum < most) ? sum : most );

                    if (kernel(at).varies)
                    {
                        sum += held_weight(2 * at, kernel(at).form);
                    }
                }

                sum = ( (sum < most) ? sum : most );
            }

            return sum;
        }

        // held_weight
        //   that of a part that holds _of, whose place among the weights is
        // _at: an even one for a kernel, an odd one for an argument.
        std::size_t
        held_weight(
            std::size_t      _at,
            const expr_form& _of
        ) const
        {
            if ( (_at >= m_weights.size()) || (m_weights[_at] == 0) )
            {
                const std::size_t held = 1 + weight(_of);

                if (_at >= m_weights.size())
                {
                    m_weights.resize(_at + 1, 0);
                }

                m_weights[_at] = held;
            }

            return m_weights[_at];
        }

        // is_circular
        //   whether a kernel is a sine's or a cosine's, or a hyperbolic one's.
        static bool
        is_circular(
            expr_form_kind _kind
        )
        {
            return ( (_kind == expr_form_kind::sine)    ||
                     (_kind == expr_form_kind::cosine)  ||
                     (_kind == expr_form_kind::sinh)    ||
                     (_kind == expr_form_kind::cosh) );
        }

        // ---- exponentials and waves ------------------------------------

        // wave_rule
        //   rational functions times e to polynomials and circular or
        // hyperbolic functions of such: these alone, of one angle, by the sine
        // and the cosine as far as that goes; the rest by e to im times each
        // angle, or to each, written as they were.
        bool
        wave_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form left = _f;
            expr_form made;
            bool      im   = false;
            bool      flat = false;
            bool      e    = false;

            if ( (angle_polynomial_rule(_f, made)) && (!lost()) )
            {
                left = m_angle_left;
                _out = made;
            }

            found_again();

            // each product's functions as exponentials
            expr_form waves;

            for (std::size_t i = 0; i < left.products.size(); ++i)
            {
                const expr_form_product& product = left.products[i];

                if (product.exponent)
                {
                    e  = ( (e) || (varies(*product.exponent)) );
                    im = ( (im) || (holds(*product.exponent, 2)) );
                }

                waves = plus(waves, unwoven(product, flat));
            }

            expr_form sum;

            if (!multiples_integral(waves, sum))
            {
                return false;
            }

            _out = plus(_out, woven(sum, !im, (flat) && (!e)));

            return !lost();
        }

        // multiples_integral
        //   whether each part of _f, a rational function times one product of
        // exponentials and roots, has an antiderivative that is another such
        // multiple of it; and their sum, to _out.
        bool
        multiples_integral(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<expr_form>         parts;
            std::vector<expr_form_product> of;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form_product rest = _f.products[i];
                expr_form_product one(value(1));
                std::size_t       j = 0;

                if ( (rest.exponent) && (varies(*rest.exponent)) )
                {
                    one.exponent = rest.exponent;
                    rest.exponent.reset();
                }

                // each root by what its power has past a whole one
                for (std::size_t k = 0; k < rest.factors.size(); )
                {
                    const expr_form_factor factor = rest.factors[k];
                    dj_math_imax           n      = 0;

                    if ( (!kernel(factor.kernel).varies) ||
                         (factor.power.to(n)) )
                    {
                        ++k;

                        continue;
                    }

                    const value      whole = value(floor_of(factor.power));
                    expr_form_factor past  = factor;

                    past.power = factor.power - whole;
                    one.factors.push_back(past);

                    if (whole == value(0))
                    {
                        rest.factors.erase(rest.factors.begin() +
                                           static_cast<std::ptrdiff_t>(k));
                    }
                    else
                    {
                        rest.factors[k].power = whole;
                        ++k;
                    }
                }

                while ( (j < of.size()) &&
                        (expr_form_order(of[j], one, false) != 0) )
                {
                    ++j;
                }

                if (j == of.size())
                {
                    of.push_back(one);
                    parts.push_back(expr_form());
                }

                parts[j] = plus(parts[j], normal(rest));
            }

            for (std::size_t j = 0; ( (!lost()) && (j < parts.size()) ); ++j)
            {
                expr_form one;

                if ( ( (of[j].factors.empty()) && (!of[j].exponent) )
                         ? (!rational_rule(parts[j], one))
                         : (!multiple_integral(parts[j], of_product(of[j]),
                                               one)) )
                {
                    return false;
                }

                _out = plus(_out, one);
            }

            return !lost();
        }

        // unwoven
        //   the product _a with its circular functions of what varies as
        // exponentials of im, and its hyperbolic ones, which _flat then says it
        // has, as those of real numbers.
        expr_form
        unwoven(
            const expr_form_product& _a,
            bool&                    _flat
        )
        {
            expr_form_product rest(_a.coefficient);
            expr_form         made;

            rest.exponent = _a.exponent;

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                if (!( (kernel(_a.factors[i].kernel).varies) &&
                       (is_circular(kernel(_a.factors[i].kernel).kind)) ))
                {
                    rest.factors.push_back(_a.factors[i]);
                }
            }

            made = of_product(rest);

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.factors.size()) ); ++i)
            {
                const expr_form_kernel& of    = kernel(_a.factors[i].kernel);
                const bool             plain  =
                    ( (of.kind == expr_form_kind::sinh) ||
                      (of.kind == expr_form_kind::cosh) );
                const bool             odd    =
                    ( (of.kind == expr_form_kind::sine) ||
                      (of.kind == expr_form_kind::sinh) );
                dj_math_imax           n      = 0;

                if ( (!of.varies) || (!is_circular(of.kind)) )
                {
                    continue;
                }

                const expr_form angle = ( (plain) ? of.form
                                                  : times(imaginary(),
                                                          of.form) );
                const expr_form up    = of_exponential(angle);
                const expr_form down  = of_exponential(scaled(angle,
                                                              value(-1)));
                expr_form       one   = scaled(
                    plus(up, scaled(down, value( (odd) ? -1 : 1 ))),
                    value::ratio(1, 2));

                // over im, the sine's
                if ( (odd) && (!plain) )
                {
                    one = scaled(times(one, imaginary()), value(-1));
                }

                static_cast<void>(_a.factors[i].power.to(n));
                _flat = ( (_flat) || (plain) );
                made  = times(made, whole_power(one, n));
            }

            return made;
        }

        // woven
        //   _a with e to im t, where _waves, as cos(t) + im sin(t); and with
        // _flat, where each exponential has its reciprocal beside it, e to t as
        // cosh(t) + sinh(t).
        expr_form
        woven(
            const expr_form& _a,
            bool             _waves,
            bool             _flat
        )
        {
            expr_form sum;
            bool      pairs = _flat;

            for (std::size_t i = 0; ( (pairs) && (i < _a.products.size()) );
                 ++i)
            {
                bool other = !_a.products[i].exponent;

                for (std::size_t j = 0; ( (!other) &&
                                          (j < _a.products.size()) ); ++j)
                {
                    other = ( (_a.products[j].exponent) &&
                              (plus(*_a.products[i].exponent,
                                    *_a.products[j].exponent).empty()) );
                }

                pairs = other;
            }

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form_product product = _a.products[i];
                expr_form         real_;
                expr_form         turn;

                if ( (!product.exponent) || (!varies(*product.exponent)) )
                {
                    sum = plus(sum, of_product(product));

                    continue;
                }

                // e's argument, its part in im apart
                for (std::size_t j = 0; j < product.exponent->products.size();
                     ++j)
                {
                    expr_form_product one = product.exponent->products[j];
                    const bool        im  = ( (_waves) &&
                                              (power_of(one, 2) ==
                                                   value(1)) );
                    expr_form&        to  = ( (im) ? turn : real_ );

                    if (im)
                    {
                        to = plus(to, scaled(times(of_product(one),
                                                   imaginary()),
                                             value(-1)));
                    }
                    else
                    {
                        to = plus(to, of_product(one));
                    }
                }

                product.exponent.reset();

                expr_form made = of_product(product);

                if ( (!real_.empty()) && (pairs) )
                {
                    const expr_form even =
                        circular(expr_form_kind::cosh, real_);

                    made = times(made,
                                 plus(even, circular(expr_form_kind::sinh,
                                                     real_)));
                }
                else if (!real_.empty())
                {
                    made = times(made, exponential(real_));
                }

                if (!turn.empty())
                {
                    const expr_form even =
                        circular(expr_form_kind::cosine, turn);

                    made = times(made,
                                 plus(even,
                                      times(imaginary(),
                                            circular(expr_form_kind::sine,
                                                     turn))));
                }

                sum = plus(sum, made);
            }

            return sum;
        }

        // multiple_integral
        //   whether the rational function _r times _t, of a rational slope over
        // itself w, exponentials and roots, has an antiderivative that is a
        // rational function times _t, and that, to _out: with _r n over the
        // product of p^k, w's divisors among the p, over each p^(k - 1) then,
        // its polynomial above q such that q' s - q u + w s q = n, s the
        // product of each p and u that of its slope and k - 1 over the others;
        // which is found from the greatest power down, or is none.
        bool
        multiple_integral(
            const expr_form& _r,
            const expr_form& _t,
            expr_form&       _out
        )
        {
            const expr_form    rate   = derivative(_t);
            const expr_form    w      = times(rate, power(_t, value(-1)));
            expr_form_fraction slope;
            expr_form_fraction fraction;
            polynomial         s      = monomial(number(value(1)), 0);
            polynomial         u;
            polynomial         q;
            polynomial         by;
            expr_form          under_ = number(value(1));

            for (std::size_t i = 0; i < w.products.size(); ++i)
            {
                if (!is_rational(w.products[i]))
                {
                    return false;
                }
            }

            if ( (w.empty()) || (!fraction_of(_r, fraction)) ||
                 (!fraction_of(w, slope)) )
            {
                return false;
            }

            // apart, or where that is not known as they are written
            expr_form_fraction apart_ = fraction;
            expr_form_fraction other  = slope;

            if ( (factored(apart_)) && (factored(other)) )
            {
                fraction = apart_;
                slope    = other;
            }

            found_again();

            // w's divisors among them, and the polynomial above over them too
            std::vector<expr_form_divisor> all = fraction.under;
            std::vector<std::size_t>       times_of;

            for (std::size_t i = 0; i < all.size(); ++i)
            {
                times_of.push_back(all[i].times);
                all[i].times = 1;
            }

            for (std::size_t i = 0; i < slope.under.size(); ++i)
            {
                const std::size_t was = all.size();
                expr_form_divisor one = slope.under[i];

                one.times = 1;
                add_divisor(one, all);

                if (all.size() > was)
                {
                    times_of.push_back(1);
                    fraction.over = product_of(fraction.over, one.of);
                }
            }

            for (std::size_t i = 0; i < all.size(); ++i)
            {
                const polynomial&  p = all[i].of;
                const dj_math_imax k = static_cast<dj_math_imax>(
                                           times_of[i]) - 1;

                u      = sum_of(product_of(u, p),
                                product_of(slope_of(p), s),
                                number(value(k)));
                s      = product_of(s, p);
                under_ = times(under_, ( (k == 0)
                                             ? number(value(1))
                                             : power(form_of(p),
                                                     value(-k)) ));
            }

            // w s, a polynomial
            if (!polynomial_of(over_all(slope, s), by))
            {
                return false;
            }

            polynomial n = fraction.over;

            while ( (!lost()) && (!n.empty()) )
            {
                // the least power of q whose greatest part is n's
                const std::size_t at =
                    n.size() - ( (by.size() + 1 > s.size()) ? by.size()
                                                            : s.size() - 1 );
                const std::size_t was = n.size();

                if (at > n.size())
                {
                    return false;
                }

                const polynomial one = monomial(number(value(1)), at);
                polynomial       sum = product_of(slope_of(one), s);

                sum = sum_of(sum, product_of(one, u), number(value(-1)));
                sum = sum_of(sum, product_of(one, by), number(value(1)));

                if (sum.size() != was)
                {
                    return false;
                }

                const expr_form part = times(n.back(), under(sum.back()));

                n = sum_of(n, sum, scaled(part, value(-1)));

                // its greatest power is gone, whatever the rules see of it
                n.resize( (n.size() < was) ? n.size() : was - 1);
                trim(n);
                q = sum_of(q, one, part);
            }

            _out = times(times(form_of(q), under_), _t);

            return !lost();
        }

        // over_all
        //   _a times the polynomial _s, a multiple of the product of its
        // divisors, each once, as they are.
        expr_form
        over_all(
            const expr_form_fraction& _a,
            const polynomial&         _s
        )
        {
            polynomial over_ = product_of(_a.over, _s);
            polynomial rest;

            for (std::size_t i = 0; i < _a.under.size(); ++i)
            {
                for (std::size_t j = 0; j < _a.under[i].times; ++j)
                {
                    over_ = divided(over_, _a.under[i].of, rest);

                    if (!rest.empty())
                    {
                        return lose();
                    }
                }
            }

            return form_of(over_);
        }

        // ---- functions of one angle ------------------------------------

        // angle_pair
        //   struct: a(s) + c b(s), s and c the sine and the cosine of an angle,
        // or its hyperbolic ones: a polynomial in both, c^2 written by s^2.
        struct angle_pair
        {
            polynomial a;
            polynomial b;
        };

        // angle_of
        //   whether _a is a function of the sines and cosines, or the
        // hyperbolic ones, _flat, of whole multiples of one angle of a constant
        // slope, and of nothing else that varies; and that angle, to _angle.
        bool
        angle_of(
            const expr_form&   _a,
            expr_form&         _angle,
            bool&              _flat,
            std::vector<bool>& _seen
        )
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (varies(*product.exponent)) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(
                        product.factors[j].kernel);
                    const bool             flat =
                        ( (of.kind == expr_form_kind::sinh) ||
                          (of.kind == expr_form_kind::cosh) );
                    dj_math_imax           n  = 0;

                    if (!of.varies)
                    {
                        continue;
                    }

                    if (!product.factors[j].power.to(n))
                    {
                        return false;
                    }

                    if (of.kind == expr_form_kind::sum)
                    {
                        if ( (new_to(_seen, product.factors[j].kernel)) &&
                             (!angle_of(of.form, _angle, _flat, _seen)) )
                        {
                            return false;
                        }

                        continue;
                    }

                    if ( (!is_circular(of.kind))                   ||
                         ( (!_angle.empty()) && (flat != _flat) )  ||
                         (varies(derivative(of.form)))             ||
                         (!angle_shared(varying_of(of.form), _angle)) )
                    {
                        return false;
                    }

                    _flat = flat;
                }
            }

            return !_angle.empty();
        }

        // phased
        //   _angle with the number of the first sine or cosine in _a that has
        // it once added, where each in _a is a whole multiple of that sum; or
        // as it is.
        expr_form
        phased(
            const expr_form& _a,
            const expr_form& _angle
        )
        {
            for (std::size_t i = 0; i < m_kernels.size(); ++i)
            {
                const expr_form_kernel& of = kernel(i);

                if ( (of.varies) && (is_circular(of.kind)) && (holds(_a, i)) &&
                     (expr_form_order(varying_of(of.form), _angle) == 0) )
                {
                    return ( (is_multiple_of(_a, of.form)) ? of.form
                                                           : _angle );
                }
            }

            return _angle;
        }

        // is_multiple_of
        //   whether each sine and cosine in _a, or hyperbolic one, is of a
        // multiple of _angle.
        bool
        is_multiple_of(
            const expr_form& _a,
            const expr_form& _angle
        )
        {
            for (std::size_t i = 0; i < m_kernels.size(); ++i)
            {
                const expr_form_kernel& of = kernel(i);
                expr_form              angle = _angle;

                if ( (of.varies) && (is_circular(of.kind)) &&
                     (holds(_a, i)) && (!angle_shared(of.form, angle)) )
                {
                    return false;
                }
            }

            return true;
        }

        // is_single
        //   whether each sine and cosine in _a, or hyperbolic one, is of _angle
        // itself.
        bool
        is_single(
            const expr_form& _a,
            const expr_form& _angle
        ) const
        {
            std::vector<bool> seen;

            return is_single(_a, _angle, seen);
        }

        bool
        is_single(
            const expr_form&   _a,
            const expr_form&   _angle,
            std::vector<bool>& _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(factors[j].kernel);

                    if ( (of.varies) && (new_to(_seen, factors[j].kernel)) &&
                         ( (is_circular(of.kind))
                               ? (expr_form_order(of.form, _angle) != 0)
                               : (!is_single(of.form, _angle, _seen)) ) )
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // angle_shared
        //   whether _a and _angle, none at first, are whole multiples of one
        // angle, and that, to _angle.
        bool
        angle_shared(
            const expr_form& _a,
            expr_form&       _angle
        )
        {
            dj_rational q = { 1, 1 };

            if (_angle.empty())
            {
                _angle = _a;

                return true;
            }

            const value by = _a.products[0].coefficient /
                             _angle.products[0].coefficient;

            if ( (!by.to(q)) ||
                 (expr_form_order(_a, scaled(_angle, by)) != 0) )
            {
                return false;
            }

            _angle = scaled(_angle, value::ratio(1, q.den));

            return true;
        }

        // pair_sum, pair_product, pair_power, pair_of
        //   two pairs added, the second times a number; multiplied, c^2 being 1
        // - s^2, or with _flat 1 + s^2; to a whole power; and the sine or the
        // cosine, _even, of _k times the angle.
        angle_pair
        pair_sum(
            const angle_pair& _x,
            const angle_pair& _y
        )
        {
            angle_pair       sum;
            const expr_form  one = number(value(1));

            sum.a = sum_of(_x.a, _y.a, one);
            sum.b = sum_of(_x.b, _y.b, one);

            return sum;
        }

        angle_pair
        pair_product(
            const angle_pair& _x,
            const angle_pair& _y,
            bool              _flat
        )
        {
            angle_pair      product;
            const expr_form one = number(value(1));

            product.a = sum_of(product_of(_x.a, _y.a),
                               product_of(product_of(_x.b, _y.b),
                                          square_of_cosine(_flat)),
                               one);
            product.b = sum_of(product_of(_x.a, _y.b),
                               product_of(_x.b, _y.a),
                               one);

            return product;
        }

        polynomial
        square_of_cosine(
            bool _flat
        )
        {
            polynomial made(3);

            made[0] = number(value(1));
            made[2] = number(value( (_flat) ? 1 : -1 ));

            return made;
        }

        angle_pair
        pair_power(
            const angle_pair& _x,
            dj_math_imax      _n,
            bool              _flat
        )
        {
            angle_pair made;

            made.a = monomial(number(value(1)), 0);

            for (dj_math_imax i = 0; ( (!lost()) && (i < _n) ); ++i)
            {
                made = pair_product(made, _x, _flat);
            }

            return made;
        }

        angle_pair
        pair_of(
            dj_math_imax _k,
            bool         _even,
            bool         _flat
        )
        {
            angle_pair      sine;
            angle_pair      cosine;
            angle_pair      s;
            angle_pair      c;
            const expr_form one = number(value(1));

            sine.a   = monomial(one, 1);
            cosine.b = monomial(one, 0);
            c.a      = monomial(one, 0);

            // sin and cos of i + 1 times it from those of i
            for (dj_math_imax i = 0; ( (!lost()) && (i < _k) ); ++i)
            {
                const angle_pair next = pair_sum(
                    pair_product(s, cosine, _flat),
                    pair_product(c, sine, _flat));
                angle_pair       less = pair_product(s, sine, _flat);

                less.a = scaled_by(less.a, number(value( (_flat) ? 1 : -1 )));
                less.b = scaled_by(less.b, number(value( (_flat) ? 1 : -1 )));
                c      = pair_sum(pair_product(c, cosine, _flat), less);
                s      = next;
            }

            return ( (_even) ? c : s );
        }

        // pair_of_angle
        //   the sine or the cosine, _even, of _a: a whole multiple of _angle
        // and a number, by the rules of an angle's sum.
        angle_pair
        pair_of_angle(
            const expr_form& _a,
            const expr_form& _angle,
            bool             _even,
            bool             _flat
        )
        {
            const expr_form turn = varying_of(_a);
            const expr_form of   = varying_of(_angle);
            const value     by   = turn.products[0].coefficient /
                                   of.products[0].coefficient;
            const expr_form rest = minus(_a, scaled(_angle, by));
            dj_math_imax    k    = 1;

            static_cast<void>(by.to(k));

            const bool below = (k < 0);
            angle_pair s     = pair_of( (below) ? -k : k, false, _flat);
            angle_pair c     = pair_of( (below) ? -k : k, true, _flat);

            if (below)
            {
                s = pair_scaled(s, number(value(-1)));
            }

            if (rest.empty())
            {
                return ( (_even) ? c : s );
            }

            const expr_form sine   = circular( (_flat) ? expr_form_kind::sinh
                                                       : expr_form_kind::sine,
                                               rest);
            const expr_form cosine = circular( (_flat)
                                                   ? expr_form_kind::cosh
                                                   : expr_form_kind::cosine,
                                               rest);

            return ( (_even)
                         ? pair_sum(pair_scaled(c, cosine),
                                    pair_scaled(s, scaled(sine, value(
                                        (_flat) ? 1 : -1 ))))
                         : pair_sum(pair_scaled(s, cosine),
                                    pair_scaled(c, sine)) );
        }

        angle_pair
        pair_scaled(
            const angle_pair& _x,
            const expr_form&  _by
        )
        {
            angle_pair scaled_;

            scaled_.a = scaled_by(_x.a, _by);
            scaled_.b = scaled_by(_x.b, _by);

            return scaled_;
        }

        // angle_fraction
        //   _a, a function of _angle (angle_of), as one pair over another.
        void
        angle_fraction(
            const expr_form& _a,
            const expr_form& _angle,
            bool             _flat,
            angle_pair&      _over,
            angle_pair&      _under
        )
        {
            const angle_pair one = pair_power(angle_pair(), 0, _flat);

            _over  = angle_pair();
            _under = one;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form                constant;
                expr_form_product        varying(value(1));
                angle_pair               up;
                angle_pair               down    = one;

                parted(product, constant, varying);
                up.a = monomial(constant, 0);

                for (std::size_t j = 0; j < varying.factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(
                        varying.factors[j].kernel);
                    dj_math_imax           n  = 0;
                    angle_pair             part[2];

                    static_cast<void>(varying.factors[j].power.to(n));
                    part[0] = one;
                    part[1] = one;

                    if (of.kind == expr_form_kind::sum)
                    {
                        angle_fraction(of.form, _angle, _flat, part[0],
                                       part[1]);
                    }
                    else
                    {
                        part[0] = pair_of_angle(
                            of.form, _angle,
                            ( (of.kind == expr_form_kind::cosine) ||
                              (of.kind == expr_form_kind::cosh) ),
                            _flat);
                    }

                    const bool         below = (n < 0);
                    const dj_math_imax size  = ( (below) ? -n : n );

                    up   = pair_product(up,
                                        pair_power(part[ (below) ? 1 : 0 ],
                                                   size, _flat),
                                        _flat);
                    down = pair_product(down,
                                        pair_power(part[ (below) ? 0 : 1 ],
                                                   size, _flat),
                                        _flat);
                }

                // over one divisor, or over both
                if (pair_same(down, _under))
                {
                    _over = pair_sum(_over, up);

                    continue;
                }

                _over  = pair_sum(pair_product(_over, down, _flat),
                                  pair_product(up, _under, _flat));
                _under = pair_product(_under, down, _flat);
            }

            return;
        }

        static bool
        pair_same(
            const angle_pair& _x,
            const angle_pair& _y
        )
        {
            bool same = ( (_x.a.size() == _y.a.size()) &&
                          (_x.b.size() == _y.b.size()) );

            for (std::size_t i = 0; ( (same) && (i < _x.a.size()) ); ++i)
            {
                same = (expr_form_order(_x.a[i], _y.a[i]) == 0);
            }

            for (std::size_t i = 0; ( (same) && (i < _x.b.size()) ); ++i)
            {
                same = (expr_form_order(_x.b[i], _y.b[i]) == 0);
            }

            return same;
        }

        // half_of
        //   the even powers of _a, or with _odd its odd ones, each over s.
        static polynomial
        half_of(
            const polynomial& _a,
            bool              _odd
        )
        {
            polynomial made;

            for (std::size_t i = ( (_odd) ? 1 : 0 ); i < _a.size(); i += 2)
            {
                made.push_back(_a[i]);
            }

            while ( (!made.empty()) && (made.back().empty()) )
            {
                made.pop_back();
            }

            return made;
        }

        // angle_polynomial_rule
        //   of a polynomial in the sine and the cosine of one angle, a(s) + c
        // b(s): b's integral at s, and that of a's odd powers of s at c; a's
        // even ones left, m_angle_left.
        bool
        angle_polynomial_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form         angle;
            std::vector<bool> seen;
            bool              flat = false;
            angle_pair        up;
            angle_pair        down;

            if (!angle_of(_f, angle, flat, seen))
            {
                return false;
            }

            angle = phased(_f, angle);

            if (!is_single(_f, angle))
            {
                return false;
            }

            angle_fraction(_f, angle, flat, up, down);

            const polynomial odd  = half_of(up.a, true);
            const polynomial even = half_of(up.a, false);
            const expr_form  s    = circular( (flat) ? expr_form_kind::sinh
                                                     : expr_form_kind::sine,
                                              angle);

            if ( (lost()) || ( (odd.empty()) && (up.b.empty()) ) ||
                 (!angle_parts(up.b, odd, polynomial(),
                               monomial(number(value(1)), 0), angle, flat,
                               _out)) )
            {
                return false;
            }

            m_angle_left = value_at(even, times(s, s));

            return !lost();
        }

        // angle_parts
        //   the antiderivative of (c _cosine(s) + s _odd(s^2) + _even(s^2)) /
        // _under(s^2), or _under(s) of the first, over the angle's slope: by
        // the sine, the cosine and the tangent.
        bool
        angle_parts(
            const polynomial& _cosine,
            const polynomial& _odd,
            const polynomial& _even,
            const polynomial& _under,
            const expr_form&  _angle,
            bool              _flat,
            expr_form&        _out
        )
        {
            const expr_form by     = under(derivative(_angle));
            const expr_form one    = number(value(1));
            const value     turn   = value( (_flat) ? -1 : 1 );
            const expr_form s      = circular( (_flat) ? expr_form_kind::sinh
                                                       : expr_form_kind::sine,
                                               _angle);
            const expr_form c      = circular( (_flat)
                                                   ? expr_form_kind::cosh
                                                   : expr_form_kind::cosine,
                                               _angle);
            const bool      even   = half_of(_under, true).empty();
            expr_form       part;

            _out = expr_form();

            // c dx is ds
            if (!_cosine.empty())
            {
                const place_of was = entered(s);

                if (!substituted(over(form_of(_cosine), form_of(_under)), s,
                                 was, part))
                {
                    return false;
                }

                _out = plus(_out, part);
            }

            if ( ( (_odd.empty()) && (_even.empty()) ) || (!even) )
            {
                _out = times(_out, by);

                return ( (even) || ( (_odd.empty()) && (_even.empty()) ) );
            }

            const polynomial down = half_of(_under, false);

            // s dx is -dc, or dc; s^2 is 1 - c^2, or c^2 - 1
            if (!_odd.empty())
            {
                const place_of  was = entered(c);
                const expr_form t   = variable();
                const expr_form at  = scaled(minus(one, times(t, t)), turn);

                if (!substituted(scaled(over(value_at(_odd, at),
                                             value_at(down, at)),
                                        -turn),
                                 c, was, part))
                {
                    return false;
                }

                _out = plus(_out, part);
            }

            // dx is dt / (1 + t^2) of the tangent t, s^2 then t^2 / (1 + t^2)
            if (!_even.empty())
            {
                const expr_form tangent = over(s, c);
                const place_of  was     = entered(tangent);
                const expr_form square  = times(variable(), variable());
                const expr_form w       = power(plus(one, scaled(square,
                                                                 turn)),
                                                value(-1));
                const expr_form at      = times(square, w);

                if (!substituted(times(over(value_at(_even, at),
                                            value_at(down, at)), w),
                                 tangent, was, part))
                {
                    return false;
                }

                _out = plus(_out, part);
            }

            _out = times(_out, by);

            return !lost();
        }

        // angle_rule
        //   a rational function of the sine and the cosine of one angle: one of
        // angle_parts' three where that is all there is, or where nothing but
        // powers of the sine and the cosine divides; else by its tangent, where
        // it is a function of that; or by the tangent of half the angle: the
        // simplest of these.
        bool
        angle_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form         angle;
            std::vector<bool> seen;
            bool              flat = false;
            angle_pair        up;
            angle_pair        down;

            if (!angle_of(_f, angle, flat, seen))
            {
                return false;
            }

            angle = phased(_f, angle);

            // of several angles: first by what divides, as it stands
            if (!is_single(_f, angle))
            {
                if (quotient_rule(_f, _out))
                {
                    return true;
                }

                found_again();
                _out = expr_form();
            }

            // of the cosine or of the sine alone, but for its slope
            for (int i = 0; ( (is_single(_f, angle)) && (i < 2) ); ++i)
            {
                const expr_form_kind kind =
                    ( (i == 0) ? ( (flat) ? expr_form_kind::cosh
                                          : expr_form_kind::cosine )
                               : ( (flat) ? expr_form_kind::sinh
                                          : expr_form_kind::sine ) );

                if (by_part(_f, circular(kind, angle), _out, true))
                {
                    return true;
                }

                found_again();
                _out = expr_form();
            }

            angle_fraction(_f, angle, flat, up, down);

            // the cosine of what divides multiplied out
            if (!down.b.empty())
            {
                angle_pair by = down;

                if (down.a.empty())
                {
                    by.b = monomial(number(value(1)), 0);
                }
                else
                {
                    by.b = scaled_by(down.b, number(value(-1)));
                }

                up   = pair_product(up, by, flat);
                down = pair_product(down, by, flat);
            }

            // and its odd powers of the sine
            polynomial under_ = down.a;

            if ( (!half_of(under_, true).empty()) && (!up.a.empty()) )
            {
                polynomial by = under_;

                for (std::size_t i = 1; i < by.size(); i += 2)
                {
                    by[i] = scaled(by[i], value(-1));
                }

                under_ = product_of(under_, by);
                up.a   = product_of(up.a, by);
                up.b   = product_of(up.b, by);
            }

            const polynomial odd  = half_of(up.a, true);
            const polynomial even = half_of(up.a, false);
            const int        many = ( (up.b.empty()) ? 0 : 1 ) +
                                    ( (odd.empty()) ? 0 : 1 ) +
                                    ( (even.empty()) ? 0 : 1 );
            expr_form        parts;
            expr_form        half;

            if (lost())
            {
                return false;
            }

            // a part of what divides, and a part of its slope
            if ( (many > 1) && (by_slope(_f, angle, flat, _out)) )
            {
                return true;
            }

            found_again();

            bool known = ( (many < 2) || (is_plain(under_, flat)) );

            known = ( (known) &&
                      (angle_parts(up.b, odd, even, under_, angle, flat,
                                   parts)) );
            found_again();

            if ( (known) && (many < 2) )
            {
                _out = parts;

                return true;
            }

            // by the tangent, of the whole angle and of its half
            const expr_form s   = circular( (flat) ? expr_form_kind::sinh
                                                   : expr_form_kind::sine,
                                            angle);
            const expr_form c   = circular( (flat) ? expr_form_kind::cosh
                                                   : expr_form_kind::cosine,
                                            angle);
            expr_form       whole;
            const bool      all = by_part(_f, over(s, c), whole, true);

            found_again();

            const bool halved_ = half_angle(_f, angle, flat, half);

            found_again();

            // the simplest of them
            bool found = known;

            _out = parts;

            for (int i = 0; i < 2; ++i)
            {
                const expr_form& other = ( (i == 0) ? whole : half );

                if ( ( (i == 0) ? all : halved_ ) &&
                     ( (!found) || (weight(other) < weight(_out)) ) )
                {
                    _out  = other;
                    found = true;
                }
            }

            return found;
        }

        // by_slope
        //   _f as one line in the sine and the cosine over another, d: a d + b
        // d' + c, so that it is a x + b log(d) and c times 1 over d.
        bool
        by_slope(
            const expr_form& _f,
            const expr_form& _angle,
            bool             _flat,
            expr_form&       _out
        )
        {
            angle_pair up;
            angle_pair down;

            angle_fraction(_f, _angle, _flat, up, down);

            if ( (up.a.size() > 2) || (up.b.size() > 1)  ||
                 (down.a.size() > 2)                     ||
                 (down.b.size() != 1) )
            {
                return false;
            }

            up.a.resize(2);
            up.b.resize(1);
            down.a.resize(2);

            const value     turn = value( (_flat) ? -1 : 1 );
            const expr_form s    = circular( (_flat) ? expr_form_kind::sinh
                                                     : expr_form_kind::sine,
                                             _angle);
            const expr_form c    = circular( (_flat) ? expr_form_kind::cosh
                                                     : expr_form_kind::cosine,
                                             _angle);
            const expr_form size = plus(times(down.a[1], down.a[1]),
                                        scaled(times(down.b[0], down.b[0]),
                                               turn));

            // e to an angle divides
            if (nothing(size))
            {
                return false;
            }

            const expr_form one  = under(size);
            const expr_form a    = times(
                plus(times(up.a[1], down.a[1]),
                     scaled(times(up.b[0], down.b[0]), turn)), one);
            const expr_form b    = times(
                minus(times(up.b[0], down.a[1]), times(up.a[1], down.b[0])),
                one);
            const expr_form left = minus(up.a[0], times(a, down.a[0]));
            const expr_form d    = plus(plus(times(down.a[1], s),
                                             times(down.b[0], c)),
                                        down.a[0]);
            expr_form       rest;

            // no more than 1 over it, or that itself
            if ( (nothing(a)) && (nothing(b)) )
            {
                return false;
            }

            if ( (!nothing(left)) &&
                 (!integral(times(left, power(d, value(-1))), rest)) )
            {
                return false;
            }

            const expr_form by = times(b, under(derivative(_angle)));

            _out = plus(plus(times(a, variable()),
                             times(by, made_logarithm(d))),
                        rest);

            return !lost();
        }

        // is_plain
        //   whether _a, a polynomial in the sine, is a number times powers of
        // it and of the cosine's square.
        bool
        is_plain(
            polynomial _a,
            bool       _flat
        )
        {
            const polynomial square = square_of_cosine(_flat);
            polynomial       rest;

            while ( (_a.size() > 1) && (_a[0].empty()) )
            {
                _a.erase(_a.begin());
            }

            while (_a.size() > 2)
            {
                const polynomial quotient = divided(_a, square, rest);

                if (!rest.empty())
                {
                    return false;
                }

                _a = quotient;
            }

            return (_a.size() == 1);
        }

        // half_angle
        //   _f by the tangent t of half of _angle: its sine is 2 t / (1 + t^2),
        // its cosine (1 - t^2) / (1 + t^2), and dx 2 dt / (1 + t^2) over the
        // angle's slope; of hyperbolic functions with -t^2 for t^2.
        bool
        half_angle(
            const expr_form& _f,
            const expr_form& _angle,
            bool             _flat,
            expr_form&       _out
        )
        {
            const expr_form one   = number(value(1));
            const expr_form half  = scaled(_angle, value::ratio(1, 2));
            const expr_form by    = under(derivative(_angle));
            const expr_form sine  = circular(
                (_flat) ? expr_form_kind::sinh : expr_form_kind::sine, half);
            const expr_form u     = over(
                sine, circular( (_flat) ? expr_form_kind::cosh
                                        : expr_form_kind::cosine, half));
            angle_pair      up;
            angle_pair      down;

            angle_fraction(_f, _angle, _flat, up, down);

            const place_of  was    = entered(u);
            const expr_form square = scaled(times(variable(), variable()),
                                            value( (_flat) ? -1 : 1 ));
            const expr_form w      = power(plus(one, square), value(-1));
            const expr_form s      = scaled(times(variable(), w), value(2));
            const expr_form c      = times(minus(one, square), w);
            const expr_form g      = over(
                plus(value_at(up.a, s), times(c, value_at(up.b, s))),
                plus(value_at(down.a, s), times(c, value_at(down.b, s))));

            return substituted(scaled(times(times(g, w), by), value(2)), u,
                               was, _out);
        }

        // the variables substituted so far
        std::size_t m_last_scope;
        // what angle_polynomial_rule leaves
        expr_form   m_angle_left;
        // each kernel's weight, by its number, 0 until it is asked for
        mutable std::vector<std::size_t> m_weights;
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_WAVE 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WAVE_HPP
