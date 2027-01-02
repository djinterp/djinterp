/*******************************************************************************
* djinterp [math]                                        antiderivative_rule.hpp
*
* The rules an antiderivative is found by (antiderivative.hpp): the forms of an
* integrand (antiderivative_form.hpp) taken apart, and each kind of part
* integrated.
*   WHAT IT INTEGRATES.
*     rational functions: a polynomial over what divides it, by the parts of
*       its factors, each of the first degree or the second: factors of whole
*       numbers, found, and what a square root, a cube root of a number or a
*       quartic's resolvent makes of them; or factors with other variables
*       among theirs, as they are written, or as x^2 - a^2 and x^3 + a^3 have
*       them; and u' over a polynomial in u, by u;
*     powers: x ^ n, and any part whose slope over itself is a number, or a
*       number over x;
*     a rational function times e to a polynomial, and the circular and
*       hyperbolic functions of polynomials in whole powers: by the rational
*       function whose product with e has that derivative, or none has;
*     rational functions of the sine and the cosine of one angle, or of the
*       hyperbolic ones: by the sine, the cosine, the tangent, or the tangent
*       of half the angle; and of e to a multiple of x;
*     roots: of x, of a x + b, or of a quotient of two such, any; the square
*       root of a quadratic beside a rational function; and those of 1 +
*       cos(w), 1 - cos(w) and their like, by half of w;
*     by parts: a polynomial in a logarithm, or in an inverse function; and a
*       polynomial times what has an antiderivative of its own;
*     by substitution: f(u) u', of a part u the integrand has, and of x ^ n;
*       and of a function of a logarithm of a x + b, or of an inverse function
*       of it, by that, as sin(log(x)) and exp(asin(x));
*     and the sign and the magnitude of a real a x + b.
*   WHAT IT DOES NOT. An integrand whose antiderivative is no term of the
* language, as e ^ (-x ^ 2)'s and sin(x) / x's, or one these rules do not reach:
* nothing is said of it, and which of the two it is neither. This is not
* Risch's decision procedure.
*   STEPS. Step 28 (4d) made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr_antiderivative asks it.
*
* OPTIONS
* -------
*   expr_antiderivative_options (antiderivative_options.hpp): generic, whether
* a number not known is taken not to be 0; steps, the most products made; and
* logarithm.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_rule.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RULES
    ---------
    1.  expr_antiderivative_solver
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RULE_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RULE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::acos
#include <complex>  // std::complex, std::exp, std::log, ...
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax, dj_rational
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./antiderivative_form.hpp"      // expr_form_fraction, ...
#include "./antiderivative_options.hpp"   // expr_antiderivative_options
#include "./antiderivative_writer.hpp"    // expr_form_writer
#include "./domain.hpp"                   // expr_declarations


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  THE RULES
//==============================================================================

    // 1.1
    // expr_antiderivative_solver
    //   class: the forms of one integrand, and the rules (the banner's), each
    // of which says whether it found an antiderivative and writes it. One that
    // substitutes finds that of a form in another variable, which takes the
    // first's place, and puts the first back.
    class expr_antiderivative_solver
        : public expr_form_writer
    {
    public:
        expr_antiderivative_solver(
            const expr_antiderivative_options& _options,
            const std::string&                 _variable,
            const expr_declarations&           _declared
        )
            : expr_form_writer(_options, _variable, _declared),
              m_open(),
              m_scopes(),
              m_inverted(false)
        {}

        // solved
        //   whether an antiderivative of the term _f is found, and proved,
        // where the options ask for that: read back as it is written, its slope
        // is _f's form by the rules, or near enough at numbers for each
        // variable; or as it was found, where each logarithm is of a magnitude,
        // which has no slope of a complex number. It, to _out, not simplified.
        bool
        solved(
            const expr_term& _f,
            expr_term&       _out
        )
        {
            expr_form f;
            expr_form found;

            if ( (!understood(_f, f)) || (!integral(f, found)) )
            {
                return false;
            }

            // its fractions that cancel, and its number, one of any, away
            found = settled(varying_of(recombined(found)));

            if (lost())
            {
                return false;
            }

            _out = ( (found.empty()) ? expr_number(value(0))
                                     : written(found) );

            // its slope the integrand's, unless it is wanted as it is made
            if (m_options.proved)
            {
                expr_form back = found;

                if ( (m_options.logarithm != expr_logarithm::magnitude) &&
                     (!understood(_out, back)) )
                {
                    return false;
                }

                const expr_form gap = minus(derivative(back), f);

                if ( (!proved(gap)) && (!is_near(gap)) )
                {
                    return false;
                }
            }

            return !lost();
        }

        // valued
        //   whether the term _a, which does not read the variable, is one of
        // the forms; and it as they write it, its functions' values those they
        // know, to _out.
        bool
        valued(
            const expr_term& _a,
            expr_term&       _out
        )
        {
            expr_form a;

            m_values = true;

            if ( (!read(_a, a)) || (varies(a)) )
            {
                return false;
            }

            _out = term_of(a);

            return !lost();
        }

        // integral
        //   whether an antiderivative of _f is found, and it, to _out: of its
        // rational part, of its exponentials and waves, and of what else there
        // is, each part of kernels of its own; or of the whole, where a part
        // has none.
        bool
        integral(
            const expr_form& _f,
            expr_form&       _out
        ) D_OVERRIDE
        {
            const std::size_t deepest = 24;

            _out = expr_form();

            // nothing, or a number
            if ( (_f.empty()) || (!varies(_f)) )
            {
                _out = times(_f, variable());

                return !lost();
            }

            // one that is under way already
            for (std::size_t i = 0; i < m_open.size(); ++i)
            {
                if ( (m_scopes[i] == m_scope) &&
                     (expr_form_order(m_open[i], _f) == 0) )
                {
                    return false;
                }
            }

            if ( (m_open.size() >= deepest) || (lost()) )
            {
                return false;
            }

            m_open.push_back(_f);
            m_scopes.push_back(m_scope);

            const bool found = by_parts_of_it(_f, _out);

            m_open.pop_back();
            m_scopes.pop_back();

            return found;
        }

    private:
        typedef expr_antiderivative_solver self;
        typedef bool (self::*rule)(const expr_form&, expr_form&);

        // ---- the whole -------------------------------------------------

        // tried
        //   whether _rule finds an antiderivative of _f, and it, to _out;
        // nothing it lost on the way is lost after it.
        bool
        tried(
            rule             _rule,
            const expr_form& _f,
            expr_form&       _out
        )
        {
            _out = expr_form();
            found_again();

            const bool found = ( ((this->*_rule)(_f, _out)) && (!lost()) );

            found_again();

            return ( (found) && (!refused()) );
        }

        // by_parts_of_it
        //   integral's work: _f's parts, and then the whole.
        bool
        by_parts_of_it(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<expr_form> parts;
            expr_form              one;
            std::size_t            many = 0;
            bool                   all  = true;

            kinds_of(_f, parts);

            for (std::size_t i = 0; ( (all) && (i < parts.size()) ); ++i)
            {
                if (parts[i].empty())
                {
                    continue;
                }

                ++many;
                all  = ( (i == 0) ? ( (tried(&self::rational_rule, parts[i],
                                             one)) ||
                                      (tried(&self::substitution_rule,
                                             parts[i], one)) )
                                  : ( (i == 1) ? ( (tried(&self::wave_rule,
                                                          parts[i], one)) ||
                                                   (tried(&self::opened_rule,
                                                          parts[i], one)) )
                                               : ruled(parts[i], one) ) );
                _out = plus(_out, one);
            }

            if (all)
            {
                return !lost();
            }

            // the parts not yet counted
            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                many += ( ( (!parts[i].empty()) && (i > 1) ) ? 1 : 0 );
            }

            return ( (many > 1) && (ruled(_f, _out)) );
        }

        // ruled
        //   whether one of the rules for what is neither rational nor a wave
        // finds an antiderivative of _f.
        bool
        ruled(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            static const rule rules[] = { &self::slope_rule,
                                          &self::line_rule,
                                          &self::inverse_rule,
                                          &self::multiple_rule,
                                          &self::root_rule,
                                          &self::quadratic_root_rule,
                                          &self::angle_rule,
                                          &self::quotient_rule,
                                          &self::exponential_rule,
                                          &self::sign_rule,
                                          &self::power_rule,
                                          &self::primitive_rule,
                                          &self::substitution_rule,
                                          &self::half_root_rule,
                                          &self::apart_rule,
                                          &self::polynomial_rule,
                                          &self::opened_rule,
                                          &self::constant_rule };

            for (std::size_t i = 0; i < sizeof(rules) / sizeof(rules[0]); ++i)
            {
                if (tried(rules[i], _f, _out))
                {
                    return true;
                }
            }

            return false;
        }

        // opened_rule
        //   _f with its great powers of sums multiplied out.
        bool
        opened_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            const expr_form g = opened(_f, false);

            return ( (!lost()) && (expr_form_order(g, _f) != 0) &&
                     (integral(g, _out)) );
        }

        // kinds_of
        //   _f's products by their kind, a form each: the rational ones; the
        // exponentials and waves; and the others, those that share a kernel
        // together.
        void
        kinds_of(
            const expr_form&        _f,
            std::vector<expr_form>& _parts
        )
        {
            std::vector<std::vector<std::size_t> > held;

            _parts.assign(2, expr_form());

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const expr_form_product& product = _f.products[i];
                std::vector<std::size_t> kernels;

                if (is_rational(product))
                {
                    _parts[0].products.push_back(product);

                    continue;
                }

                if (is_wave(product))
                {
                    _parts[1].products.push_back(product);

                    continue;
                }

                others_of(product, kernels);

                expr_form made = of_product(product);

                // with each part that shares one of its kernels
                for (std::size_t j = 0; j < held.size(); )
                {
                    if (!shares(held[j], kernels))
                    {
                        ++j;

                        continue;
                    }

                    made = plus(made, _parts[j + 2]);
                    kernels.insert(kernels.end(), held[j].begin(),
                                   held[j].end());
                    held.erase(held.begin() + static_cast<std::ptrdiff_t>(j));
                    _parts.erase(_parts.begin() +
                                 static_cast<std::ptrdiff_t>(j + 2));
                }

                held.push_back(kernels);
                _parts.push_back(made);
            }

            return;
        }

        // others_of, shares
        //   the kernels of the product _a that vary and are neither the
        // variable nor a polynomial beneath; an exponential one of its own, of
        // a line one with each of a line, of what holds kernels each of those;
        // and whether two such lists have one in common.
        void
        others_of(
            const expr_form_product&  _a,
            std::vector<std::size_t>& _out
        )
        {
            if ( (_a.exponent) && (varies(*_a.exponent)) )
            {
                const std::size_t was = _out.size();

                for (std::size_t i = 0; i < _a.exponent->products.size(); ++i)
                {
                    const std::vector<expr_form_factor>& factors =
                        _a.exponent->products[i].factors;

                    for (std::size_t j = 0; j < factors.size(); ++j)
                    {
                        if ( (factors[j].kernel != 0) &&
                             (kernel(factors[j].kernel).varies) )
                        {
                            _out.push_back(factors[j].kernel);
                        }
                    }
                }

                if (_out.size() == was)
                {
                    _out.push_back(static_cast<std::size_t>(-1));
                }
            }

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                expr_form_product one(value(1));

                one.factors.push_back(_a.factors[i]);

                if ( (kernel(_a.factors[i].kernel).varies) &&
                     (!is_rational(one)) )
                {
                    _out.push_back(_a.factors[i].kernel);
                }
            }

            return;
        }

        static bool
        shares(
            const std::vector<std::size_t>& _a,
            const std::vector<std::size_t>& _b
        )
        {
            bool one = false;

            for (std::size_t i = 0; i < _a.size(); ++i)
            {
                for (std::size_t j = 0; j < _b.size(); ++j)
                {
                    one = ( (one) || (_a[i] == _b[j]) );
                }
            }

            return one;
        }

        // is_wave
        //   whether the product _a is a rational function times e to a
        // polynomial, and to numbers times logarithms of polynomials; roots of
        // polynomials; and circular or hyperbolic functions of polynomials to
        // whole powers above 0: of the first or the last, one at least.
        bool
        is_wave(
            const expr_form_product& _a
        )
        {
            polynomial p;
            bool       waves = false;

            for (std::size_t i = 0;
                 ( (_a.exponent) && (i < _a.exponent->products.size()) ); ++i)
            {
                expr_form_product one = _a.exponent->products[i];

                waves = ( (waves) || (varies(of_product(one))) );

                // a number times a logarithm of a polynomial
                for (std::size_t j = 0; j < one.factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(
                        one.factors[j].kernel);

                    if ( (of.varies) && (of.kind == expr_form_kind::log)  &&
                         (one.factors[j].power == value(1))               &&
                         (polynomial_of(of.form, p)) )
                    {
                        one.factors.erase(one.factors.begin() +
                                          static_cast<std::ptrdiff_t>(j));

                        if (varies(of_product(one)))
                        {
                            return false;
                        }

                        break;
                    }
                }

                if (!polynomial_of(of_product(one), p))
                {
                    return false;
                }
            }

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                const expr_form_kernel& of = kernel(_a.factors[i].kernel);
                expr_form_product       one(value(1));
                dj_math_imax            n  = 0;

                one.factors.push_back(_a.factors[i]);

                if ( (is_rational(one)) ||
                     ( (!_a.factors[i].power.to(n)) &&
                       ( (_a.factors[i].kernel == 0) ||
                         ( (of.kind == expr_form_kind::sum) &&
                           (polynomial_of(of.form, p)) ) ) ) )
                {
                    continue;
                }

                if ( (!is_circular(of.kind))       ||
                     (!_a.factors[i].power.to(n))  ||
                     (n < 0)                       ||
                     (n > 16)                      ||
                     (!polynomial_of(of.form, p)) )
                {
                    return false;
                }

                waves = true;
            }

            return waves;
        }

        // ---- powers and roots ------------------------------------------

        // slope_rule
        //   each product by its slope over itself: a number r, it over r; or a
        // number n over x, as x ^ n's, it times x over n + 1, or times x log(x)
        // where n is -1.
        bool
        slope_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));

                parted(_f.products[i], constant, varying);

                const expr_form of    = of_product(varying);
                const expr_form slope = derivative(of);
                const expr_form rate  = times(slope, power(of, value(-1)));
                const expr_form n     = times(rate, variable());
                const expr_form all   = times(constant, of);

                if ( (lost()) || (rate.empty()) ||
                     ( (varies(rate)) && (varies(n)) ) )
                {
                    return false;
                }

                if (!varies(rate))
                {
                    _out = plus(_out, times(all, under(rate)));

                    continue;
                }

                const expr_form more = plus(n, number(value(1)));
                const expr_form by   = ( (nothing(more))
                                             ? made_logarithm(variable())
                                             : under(more) );

                _out = plus(_out, times(times(all, variable()), by));
            }

            return !lost();
        }

        // multiple_rule
        //   rational functions times roots, whose antiderivatives are multiples
        // of those roots.
        bool
        multiple_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                std::vector<std::size_t> kernels;

                others_of(_f.products[i], kernels);

                for (std::size_t j = 0; j < kernels.size(); ++j)
                {
                    polynomial p;

                    if ( (kernels[j] >= m_kernels.size()) ||
                         ( (kernels[j] != 0) &&
                           ( (kernel(kernels[j]).kind !=
                                  expr_form_kind::sum) ||
                             (!polynomial_of(kernel(kernels[j]).form,
                                             p)) ) ) )
                    {
                        return false;
                    }
                }
            }

            return multiples_integral(_f, _out);
        }

        // root_rule
        //   the roots of x, of a x + b, or of a quotient of such, by the root v
        // whose whole powers they are: x and dx functions of v.
        bool
        root_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<std::size_t>  kernels;
            std::vector<dj_math_imax> dens;
            std::vector<bool>         seen;

            roots_in(_f, kernels, dens, seen);

            for (std::size_t i = 0; i < kernels.size(); ++i)
            {
                const value     m   = value(dens[i]);
                const expr_form u   = of_kernel(kernels[i], value(1) / m);
                const place_of  was = entered(u);
                const expr_form w   = of_kernel(0, m);
                expr_form       x   = w;

                if ( (kernels[i] != 0) &&
                     (!line_solved(kernel(kernels[i]).form, w, x)) )
                {
                    left(was);
                    found_again();

                    continue;
                }

                const expr_form of = raised_by(_f, kernels[i], m, x);

                if (substituted(times(of, derivative(x)), u, was, _out))
                {
                    return true;
                }

                found_again();
            }

            return false;
        }

        // roots_in
        //   the kernels _a holds to powers that are not whole, the variable's
        // and sums', each with the least common denominator of those.
        void
        roots_in(
            const expr_form&           _a,
            std::vector<std::size_t>&  _kernels,
            std::vector<dj_math_imax>& _dens,
            std::vector<bool>&         _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) &&
                     (new_to(_seen, *product.exponent)) )
                {
                    roots_in(*product.exponent, _kernels, _dens, _seen);
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_factor& factor = product.factors[j];
                    const expr_form_kernel& of     = kernel(factor.kernel);
                    dj_rational             q      = { 0, 1 };
                    std::size_t             at     = 0;

                    if (!of.varies)
                    {
                        continue;
                    }

                    if (new_to(_seen, factor.kernel))
                    {
                        roots_in(of.form, _kernels, _dens, _seen);
                    }

                    static_cast<void>(factor.power.to(q));

                    if ( (q.den == 1) ||
                         ( (factor.kernel != 0) &&
                           (of.kind != expr_form_kind::sum) ) )
                    {
                        continue;
                    }

                    while ( (at < _kernels.size()) &&
                            (_kernels[at] != factor.kernel) )
                    {
                        ++at;
                    }

                    if (at == _kernels.size())
                    {
                        _kernels.push_back(factor.kernel);
                        _dens.push_back(1);
                    }

                    _dens[at] = (_dens[at] / expr_gcd(_dens[at], q.den)) *
                                q.den;
                }
            }

            return;
        }

        // line_solved
        //   whether _a is (a x + b) / (c x + d); and x where that is _w, to
        // _x: (d w - b) / (a - c w).
        bool
        line_solved(
            const expr_form& _a,
            const expr_form& _w,
            expr_form&       _x
        )
        {
            expr_form_fraction  line;
            polynomial          down = monomial(number(value(1)), 0);

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                if (!is_rational(_a.products[i]))
                {
                    return false;
                }
            }

            if ( (!fraction_of(_a, line))  ||
                 (line.over.size() > 2)    ||
                 (line.under.size() > 1)   ||
                 ( (line.under.size() == 1) &&
                   ( (line.under[0].times != 1) ||
                     (line.under[0].of.size() > 2) ) ) )
            {
                return false;
            }

            if (!line.under.empty())
            {
                down = line.under[0].of;
            }

            line.over.resize(2);
            down.resize(2);

            const expr_form rest = minus(line.over[1], times(down[1], _w));

            // a number, whatever x is
            if (rest.empty())
            {
                return false;
            }

            _x = over(minus(times(down[0], _w), line.over[0]), rest);

            return !lost();
        }

        // quadratic_root_rule
        //   a rational function beside the root y of a quadratic, R / y: of a
        // polynomial R its multiple of y and a number over y; of a part over (x
        // - r)^k that by y / (x - r)^(k - 1); and what then has no y above it
        // by a logarithm, an arctangent or an inverse sine.
        bool
        quadratic_root_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::size_t        at = 0;
            polynomial         q;
            expr_form_fraction fraction;

            // the one root, and nothing else that is not rational
            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const expr_form_product& product = _f.products[i];
                std::vector<std::size_t> kernels;

                others_of(product, kernels);

                if ( (kernels.size() != 1) ||
                     ( (at != 0) && (kernels[0] != at) ) )
                {
                    return false;
                }

                at = kernels[0];
            }

            if ( (at >= m_kernels.size())                  ||
                 (kernel(at).kind != expr_form_kind::sum)  ||
                 (!polynomial_of(kernel(at).form, q))      ||
                 (q.size() != 3) )
            {
                return false;
            }

            const expr_form y = of_kernel(at, value::ratio(1, 2));
            const expr_form r = times(_f, y);

            for (std::size_t i = 0; i < r.products.size(); ++i)
            {
                if (!is_rational(r.products[i]))
                {
                    return false;
                }
            }

            if ( (!fraction_of(r, fraction)) || (!factored(fraction)) )
            {
                return false;
            }

            polynomial                            whole;
            std::vector<std::vector<polynomial> > parts;
            expr_form                             left;

            parts_of(fraction, whole, parts);
            _out = polynomial_over_root(whole, q, y, left);

            for (std::size_t i = 0; ( (!lost()) && (i < parts.size()) ); ++i)
            {
                const polynomial& by = fraction.under[i].of;

                if (by.size() == 2)
                {
                    _out = plus(_out, lines_over_root(parts[i], by, q, y));

                    continue;
                }

                for (std::size_t k = 1; k <= parts[i].size(); ++k)
                {
                    expr_form one;

                    if (!quadratic_over_root(parts[i][k - 1], by, k, q, y,
                                             one))
                    {
                        return false;
                    }

                    _out = plus(_out, one);
                }
            }

            if (!nothing(left))
            {
                _out = plus(_out, times(left, inverse_root(q, y)));
            }

            return !lost();
        }

        // polynomial_over_root
        //   the antiderivative of _p over _y, the root of _q, but for a number
        // over _y, that added to _left: each power x ^ n of it by x ^ (n - 1)
        // _y.
        expr_form
        polynomial_over_root(
            polynomial        _p,
            const polynomial& _q,
            const expr_form&  _y,
            expr_form&        _left
        )
        {
            expr_form        sum;
            const polynomial slope = slope_of(_q);

            while ( (!lost()) && (_p.size() > 1) )
            {
                const std::size_t n    = _p.size() - 1;
                const value       size = value(static_cast<dj_math_imax>(n));
                const expr_form   by   = scaled(times(_p[n], under(_q[2])),
                                                value(1) / size);
                const expr_form   half = scaled(by, value::ratio(-1, 2));

                sum = plus(sum, times(times(by,
                                            value_at(monomial(
                                                number(value(1)), n - 1),
                                                variable())),
                                      _y));

                // what the slope of that leaves
                if (n > 1)
                {
                    _p = sum_of(_p, product_of(monomial(number(value(1)),
                                                        n - 2),
                                               _q),
                                scaled(by, value(1) - size));
                }

                _p = sum_of(_p, product_of(monomial(number(value(1)), n - 1),
                                           slope),
                            half);
                _p.resize( (_p.size() > n) ? n : _p.size());
                trim(_p);
            }

            _left = plus(_left, (_p.empty()) ? expr_form() : _p[0]);

            return sum;
        }

        // lines_over_root
        //   the antiderivative of the sum of _parts, numbers, over the powers
        // of the line _by from the first, over _y, the root of _q: with u = x
        // less the line's zero r, each by _y over the power before; the first
        // by a logarithm, or an arctangent where _q is below 0 at r; and where
        // _q is 0 there each by _y over its own.
        expr_form
        lines_over_root(
            const std::vector<polynomial>& _parts,
            const polynomial&              _by,
            const polynomial&              _q,
            const expr_form&               _y
        )
        {
            const expr_form        one   = under(_by[1]);
            const expr_form        r     = scaled(times(_by[0], one),
                                                  value(-1));
            const expr_form        u     = minus(variable(), r);
            const expr_form        q_0   = value_at(_q, r);
            const expr_form        q_1   = value_at(slope_of(_q), r);
            const bool             at    = nothing(q_0);
            std::vector<expr_form> c(_parts.size() + 1);
            expr_form              by    = number(value(1));
            expr_form              sum;

            for (std::size_t k = 1; k <= _parts.size(); ++k)
            {
                by   = times(by, one);
                c[k] = ( (_parts[k - 1].empty())
                             ? expr_form()
                             : times(_parts[k - 1][0], by) );
            }

            for (std::size_t j = _parts.size(); ( (!lost()) &&
                                                  (j > ( (at) ? 0u : 1u )) );
                 --j)
            {
                const value     n    = value(static_cast<dj_math_imax>(j));
                const value     half = value::ratio(1, 2);
                const expr_form of   =
                    ( (at) ? scaled(times(c[j], under(q_1)),
                                    value(1) / (half - n))
                           : scaled(times(c[j], under(q_0)),
                                    value(1) / (value(1) - n)) );

                sum      = plus(sum, times(times(of, _y),
                                           power(u, (at) ? -n
                                                         : value(1) - n)));
                c[j - 1] = plus(c[j - 1],
                                times(of,
                                      ( (at)
                                            ? scaled(_q[2], n - value(1))
                                            : scaled(q_1, n - (half +
                                                               value(1))) )));

                if ( (!at) && (j > 1) )
                {
                    c[j - 2] = plus(c[j - 2],
                                    times(of, scaled(_q[2], n - value(2))));
                }
            }

            if ( (at) || (c[1].empty()) )
            {
                return sum;
            }

            // 1 over u y
            const expr_form line = plus(scaled(q_0, value(2)), times(q_1, u));

            if (is_line_of_logarithms(q_0))
            {
                const expr_form s = root(scaled(q_0, value(-1)));
                const expr_form w = under(s);

                return plus(sum,
                            times(times(c[1], w),
                                  made_arctangent(
                                      times(scaled(times(line, w),
                                                   value::ratio(1, 2)),
                                            power(_y, value(-1))))));
            }

            const expr_form s    = root(q_0);
            const expr_form of   = times(c[1], under(s));
            const expr_form less = made_logarithm(u);

            return plus(sum,
                        times(of, minus(less, made_logarithm(plus(
                                                  line,
                                                  scaled(times(s, _y),
                                                         value(2)))))));
        }

        // quadratic_over_root
        //   whether the antiderivative of the line _part over _by ^ _k, over
        // _y, the root of _q, is known, and it, to _out: of a _by that is _q
        // but for a number; or for _k 1 of one of the same middle, by _y and by
        // x less that middle over _y.
        bool
        quadratic_over_root(
            const polynomial& _part,
            const polynomial& _by,
            std::size_t       _k,
            const polynomial& _q,
            const expr_form&  _y,
            expr_form&        _out
        )
        {
            const value     half = value::ratio(1, 2);
            const value     k    = value(static_cast<dj_math_imax>(_k));
            polynomial      part = _part;

            _out = expr_form();
            part.resize(2);

            if (_part.empty())
            {
                return true;
            }

            const expr_form size = times(_q[2], power(_by[2], value(-1)));

            // _q itself, times a number
            if ( (nothing(minus(_q[1], times(size, _by[1])))) &&
                 (nothing(minus(_q[0], times(size, _by[0])))) )
            {
                const expr_form all  = power(size, k);
                const expr_form of   = scaled(times(part[1], under(_q[2])),
                                              half);
                const expr_form left = minus(part[0], times(of, _q[1]));
                const expr_form line =
                    scaled(times(of, times(_y, power(form_of(_q), -k))),
                           value(1) / (half - k));

                _out = times(all,
                             plus(line, times(left, inverse_root_power(
                                                        _q, _y, _k))));

                return !lost();
            }

            const expr_form middle = scaled(times(_by[1], under(_by[2])),
                                            half);

            if ( (_k != 1) ||
                 (!nothing(minus(times(_by[1], _q[2]),
                                 times(_q[1], _by[2])))) )
            {
                return false;
            }

            // _by is a (u^2 + d), and _q is q_2 u^2 + c
            const expr_form u    = plus(variable(), middle);
            const expr_form one  = under(_by[2]);
            const expr_form d    = minus(times(_by[0], one),
                                         times(middle, middle));
            const expr_form c    = minus(value_at(_q, scaled(middle,
                                                             value(-1))),
                                         expr_form());
            const expr_form gap  = minus(times(_q[2], d), c);
            polynomial      up(3);
            polynomial      down(3);

            up[0]   = gap;
            up[2]   = number(value(1));
            down[0] = d;
            down[2] = scaled(gap, value(-1));

            if (nothing(gap))
            {
                return false;
            }

            const expr_form first = composed(inverse_quadratic(up, 1), _y);
            const expr_form by    = times(u, power(_y, value(-1)));

            _out = times(one, plus(
                times(part[1], first),
                times(minus(part[0], times(part[1], middle)),
                      composed(inverse_quadratic(down, 1), by))));

            return !lost();
        }

        // inverse_root_power
        //   the antiderivative of 1 over _q ^ _k _y, _y the root of _q, by the
        // one before; that of _k 1 has none before.
        expr_form
        inverse_root_power(
            const polynomial& _q,
            const expr_form&  _y,
            std::size_t       _k
        )
        {
            const value     k     = value(static_cast<dj_math_imax>(_k));
            const expr_form by    = scaled(under(gap_of(_q)),
                                           value(1) /
                                               (k - value::ratio(1, 2)));
            const expr_form slope = form_of(slope_of(_q));
            const expr_form first = times(times(slope, by),
                                          times(_y, power(form_of(_q), -k)));

            return ( ( (_k == 1) || (lost()) )
                         ? first
                         : plus(first,
                                times(scaled(times(_q[2], by),
                                             (k - value(1)) * value(4)),
                                      inverse_root_power(_q, _y, _k - 1))) );
        }

        // inverse_root
        //   the antiderivative of 1 over _y, the root of _q, a x^2 + b x + c:
        // of an a above 0 an inverse hyperbolic sine, where _q is known to be
        // above 0 and by what, or a logarithm; of one below 0 an inverse sine,
        // where its zeros are known, or an arctangent.
        expr_form
        inverse_root(
            const polynomial& _q,
            const expr_form&  _y
        )
        {
            const expr_form gap   = gap_of(_q);
            const expr_form slope = form_of(slope_of(_q));
            const bool      below = is_line_of_logarithms(_q[2]);
            const expr_form s     = root(scaled(_q[2], value( (below) ? -1
                                                                      : 1 )));
            const expr_form w     = under(s);
            const expr_form r     = root(scaled(gap, value( (below) ? -1
                                                                    : 1 )));
            const bool      known =
                ( (open(r)) ? above(r)
                            : ( (is_real(r)) && (sign_of_number(r) > 0) ) );

            // a (x + h)^2, whose root is x + h times a number
            if (nothing(gap))
            {
                const expr_form line = scaled(times(slope, under(_q[2])),
                                              value::ratio(1, 2));
                const expr_form by   = times(line, power(_y, value(-1)));

                return times(by, made_logarithm(slope));
            }

            if (known)
            {
                return scaled(
                    times(w, made( (below) ? expr_form_function::asin
                                           : expr_form_function::asinh,
                                   times(slope, under(r)))),
                    value( (below) ? -1 : 1 ));
            }

            if (below)
            {
                return scaled(
                    times(w, made_arctangent(
                                 times(scaled(times(slope, w),
                                              value::ratio(1, 2)),
                                       power(_y, value(-1))))),
                    value(-1));
            }

            return times(w, made_logarithm(plus(slope,
                                                scaled(times(s, _y),
                                                       value(2)))));
        }

        // ---- by substitution -------------------------------------------

        // exponential_rule
        //   a function of e to one w of a constant slope, its powers whole: by
        // e to w.
        bool
        exponential_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form         w;
            std::vector<bool> seen;

            return ( (exponent_shared(_f, w, seen)) && (!w.empty()) &&
                     (by_part(_f, of_exponential(w), _out, true)) );
        }

        // exponent_shared
        //   whether the arguments of e in _a, and of its hyperbolic functions,
        // are of constant slopes and, but for numbers added, whole multiples of
        // one, that to _w.
        bool
        exponent_shared(
            const expr_form&   _a,
            expr_form&         _w,
            std::vector<bool>& _seen
        )
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (varies(*product.exponent)) &&
                     ( (varies(derivative(*product.exponent))) ||
                       (!angle_shared(varying_of(*product.exponent), _w)) ) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(
                        product.factors[j].kernel);

                    if ( (!of.varies) || (product.factors[j].kernel == 0) ||
                         (!new_to(_seen, product.factors[j].kernel)) )
                    {
                        continue;
                    }

                    if ( ( (of.kind == expr_form_kind::sinh) ||
                           (of.kind == expr_form_kind::cosh) ) &&
                         (!varies(derivative(of.form))) )
                    {
                        if (!angle_shared(varying_of(of.form), _w))
                        {
                            return false;
                        }

                        continue;
                    }

                    if (!exponent_shared(of.form, _w, _seen))
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // substitution_rule
        //   _f as g(u) times the slope of a part u of it, a function's or its
        // argument: the greatest first, and one of a simpler g alone.
        bool
        substitution_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<expr_form> parts;
            std::vector<bool>      seen;
            expr_form              front;

            parts_in(_f, parts, seen);

            // what a polynomial that multiplies all of it is the slope of
            if (polynomial_in_front(_f, front))
            {
                add_part(front, parts);
            }

            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                if (by_part(_f, parts[i], _out, true))
                {
                    return true;
                }

                found_again();

                if (refused())
                {
                    return false;
                }
            }

            return false;
        }

        // polynomial_in_front
        //   whether _f is a polynomial of the first degree or more times one
        // part that varies; and that polynomial's antiderivative, to _out.
        bool
        polynomial_in_front(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form_product key(value(1));
            expr_form         all;
            polynomial        p;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                dj_math_imax      n = 0;

                parted(_f.products[i], constant, varying);

                if ( (!power_of(varying, 0).to(n)) || (n < 0) )
                {
                    return false;
                }

                const expr_form left = without(varying, 0);

                key = ( (i == 0) ? left.products[0] : key );

                if (expr_form_order(left.products[0], key, false) != 0)
                {
                    return false;
                }

                all = plus(all, times(constant, of_kernel_power(0, n)));
            }

            if ( (!polynomial_of(all, p)) || (p.size() < 2) )
            {
                return false;
            }

            _out = expr_form();

            for (std::size_t i = 0; i < p.size(); ++i)
            {
                const dj_math_imax n = static_cast<dj_math_imax>(i) + 1;

                _out = plus(_out, scaled(times(p[i], of_kernel(0, value(n))),
                                         value::ratio(1, n)));
            }

            return !lost();
        }

        // line_rule
        //   a function of a line to a power that is not known, or is great, and
        // of no other so raised: by the line.
        bool
        line_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<std::size_t> logs;
            polynomial               line;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                if (_f.products[i].exponent)
                {
                    raised_in(*_f.products[i].exponent, logs);
                }
            }

            return ( (logs.size() == 1)                           &&
                     (kernel(logs[0]).form.products.size() > 1)   &&
                     (polynomial_of(kernel(logs[0]).form, line))  &&
                     (line.size() == 2)                           &&
                     (by_part(_f, kernel(logs[0]).form, _out, false)) );
        }

        // raised_in
        //   the logarithms of what varies among the factors of e's argument _a,
        // each once, to _logs.
        void
        raised_in(
            const expr_form&          _a,
            std::vector<std::size_t>& _logs
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const std::size_t at    = factors[j].kernel;
                    bool              known = false;

                    for (std::size_t k = 0; k < _logs.size(); ++k)
                    {
                        known = ( (known) || (_logs[k] == at) );
                    }

                    if ( (!known) && (kernel(at).varies) &&
                         (kernel(at).kind == expr_form_kind::log) )
                    {
                        _logs.push_back(at);
                    }
                }
            }

            return;
        }

        // parts_in
        //   the parts of _a a function might be of, the variable but for: each
        // kernel that varies and what it is of, and each exponential and its
        // argument; those of the greatest weight first.
        void
        parts_in(
            const expr_form&        _a,
            std::vector<expr_form>& _parts,
            std::vector<bool>&      _seen
        )
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (varies(*product.exponent)) &&
                     (new_to(_seen, *product.exponent)) )
                {
                    add_part(of_exponential(*product.exponent), _parts);
                    add_part(*product.exponent, _parts);
                    parts_in(*product.exponent, _parts, _seen);
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const std::size_t      at = product.factors[j].kernel;
                    const expr_form_kernel& of = kernel(at);

                    if ( (at == 0) || (!of.varies) || (!new_to(_seen, at)) )
                    {
                        continue;
                    }

                    add_part(of_kernel(at, value(1)), _parts);
                    add_part(of.form, _parts);
                    parts_in(of.form, _parts, _seen);

                    // the angle's other function, and its tangent
                    if (is_circular(of.kind))
                    {
                        const bool      flat = ( (of.kind ==
                                                      expr_form_kind::sinh) ||
                                                 (of.kind ==
                                                      expr_form_kind::cosh) );
                        const expr_form s    = circular(
                            (flat) ? expr_form_kind::sinh
                                   : expr_form_kind::sine, of.form);
                        const expr_form c    = circular(
                            (flat) ? expr_form_kind::cosh
                                   : expr_form_kind::cosine, of.form);

                        add_part(s, _parts);
                        add_part(c, _parts);
                        add_part(over(s, c), _parts);
                    }
                }
            }

            return;
        }

        void
        add_part(
            const expr_form&        _a,
            std::vector<expr_form>& _parts
        ) const
        {
            const std::size_t size = weight(_a);
            std::size_t       at   = 0;
            bool              line = true;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                line = ( (line) && (is_multiple(_a.products[i])) );
            }

            // the variable, or a line
            if ( (_a.empty()) || (!varies(_a)) || (line) )
            {
                return;
            }

            for (std::size_t i = 0; i < _parts.size(); ++i)
            {
                if (expr_form_order(_parts[i], _a) == 0)
                {
                    return;
                }

                at += ( (weight(_parts[i]) >= size) ? 1 : 0 );
            }

            _parts.insert(_parts.begin() + static_cast<std::ptrdiff_t>(at),
                          _a);

            return;
        }

        // is_multiple
        //   whether the product _a does not vary, or is the variable times what
        // does not.
        bool
        is_multiple(
            const expr_form_product& _a
        ) const
        {
            bool line = ( (!_a.exponent) || (!varies(*_a.exponent)) );

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                line = ( (line) &&
                         ( (!kernel(_a.factors[i].kernel).varies) ||
                           ( (_a.factors[i].kernel == 0) &&
                             (_a.factors[i].power == value(1)) ) ) );
            }

            return line;
        }

        // by_part
        //   whether _f is g(_u) times _u's slope, and an antiderivative of g,
        // with _lighter one of less weight than _f, is found: its value at _u,
        // to _out.
        bool
        by_part(
            const expr_form& _f,
            const expr_form& _u,
            expr_form&       _out,
            bool             _lighter
        ) D_OVERRIDE
        {
            const expr_form slope = derivative(_u);

            if ( (lost()) || (slope.empty()) )
            {
                return false;
            }

            // the part, a kernel of its own for as long as this takes
            expr_form_kernel made(expr_form_kind::given);

            made.number   = -static_cast<dj_math_imax>(m_kernels.size()) - 1;
            made.varies   = true;
            made.open     = true;
            made.real     = is_real(_u);
            made.positive = above(_u);

            const std::size_t      t = place(made);
            std::vector<expr_form> keys[2];
            std::vector<expr_form> rests[2];

            by_kernel(in_terms(_f, _u, t), t, keys[0], rests[0]);
            by_kernel(in_terms(slope, _u, t), t, keys[1], rests[1]);

            if ( (lost()) || (keys[1].empty()) )
            {
                return false;
            }

            // each rest a number times the slope's first
            expr_form sides[2];

            for (int side = 0; side < 2; ++side)
            {
                for (std::size_t i = 0; i < keys[side].size(); ++i)
                {
                    expr_form by;

                    if (!multiple_of(rests[side][i], rests[1][0], by))
                    {
                        return false;
                    }

                    sides[side] = plus(sides[side], times(by, keys[side][i]));
                }
            }

            // each side of the variable, in turn, as each may make kernels
            const place_of  was = entered(_u);
            const expr_form a   = raised_by(sides[0], t, value(1),
                                            variable());
            const expr_form b   = raised_by(sides[1], t, value(1),
                                            variable());
            const expr_form g   = over_parts(a, b);

            if ( (_lighter) && (weight(g) >= weight(_f)) )
            {
                left(was);

                return false;
            }

            return substituted(g, _u, was, _out);
        }

        // over_parts
        //   _a over _b: over a polynomial each polynomial of _a's, that times
        // what is no whole power of the variable, by itself, so that one _b
        // divides is without it: (1 + tan(x)^2) (1 - x^2) over 1 - x^2.
        expr_form
        over_parts(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            polynomial                     b;
            expr_form                      made;
            std::vector<expr_form_product> keys;
            std::vector<polynomial>        parts;

            if ( (_b.products.size() < 2) || (!polynomial_of(_b, b)) )
            {
                return over(_a, _b);
            }

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                dj_math_imax      n = 0;
                std::size_t       j = 0;

                parted(_a.products[i], constant, varying);

                if ( (power_of(varying, 0).to(n)) && (n >= 0) )
                {
                    varying = without(varying, 0).products[0];
                }
                else
                {
                    n = 0;
                }

                while ( (j < keys.size()) &&
                        (expr_form_order(keys[j], varying, false) != 0) )
                {
                    ++j;
                }

                if (j == keys.size())
                {
                    keys.push_back(varying);
                    parts.push_back(polynomial());
                }

                parts[j] = sum_of(parts[j],
                                  monomial(constant,
                                           static_cast<std::size_t>(n)),
                                  number(value(1)));
            }

            for (std::size_t j = 0; ( (!lost()) && (j < keys.size()) ); ++j)
            {
                polynomial       rest;
                const polynomial by = divided(parts[j], b, rest);

                made = plus(made,
                            times(of_product(keys[j]),
                                  (rest.empty())
                                      ? form_of(by)
                                      : over(form_of(parts[j]), _b)));
            }

            return made;
        }

        // multiple_of
        //   whether _a is a number times _b, which is not 0, and that number,
        // to _by.
        bool
        multiple_of(
            const expr_form& _a,
            const expr_form& _b,
            expr_form&       _by
        )
        {
            expr_form         b;
            expr_form         a;
            expr_form_product first(value(1));
            expr_form_product other(value(1));

            parted(_b.products[0], b, first);
            b = expr_form();

            // what each has of _b's first part that varies
            for (std::size_t i = 0; i < _b.products.size(); ++i)
            {
                expr_form constant;

                parted(_b.products[i], constant, other);
                b = ( (expr_form_order(other, first, false) == 0)
                          ? plus(b, constant)
                          : b );
            }

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form constant;

                parted(_a.products[i], constant, other);
                a = ( (expr_form_order(other, first, false) == 0)
                          ? plus(a, constant)
                          : a );
            }

            if ( (a.empty()) || (b.empty()) )
            {
                return false;
            }

            _by = over(a, b);

            return ( (nothing(minus(_a, times(_by, _b)))) && (!lost()) );
        }

        // by_kernel
        //   _a as a sum of parts that hold the kernel _t and not the variable,
        // _keys, times the rest of each, _rests; a part of both is a rest.
        void
        by_kernel(
            const expr_form&        _a,
            std::size_t             _t,
            std::vector<expr_form>& _keys,
            std::vector<expr_form>& _rests
        )
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form_product        key(value(1));
                expr_form_product        rest(product.coefficient);
                expr_form                powers[2];
                std::size_t              j = 0;

                for (std::size_t k = 0; k < product.factors.size(); ++k)
                {
                    expr_form_product one(value(1));

                    one.factors.push_back(product.factors[k]);

                    const bool mine = ( (holds(of_product(one), _t)) &&
                                        (!holds(of_product(one), 0)) );

                    ( (mine) ? key : rest ).factors.push_back(
                        product.factors[k]);
                }

                for (std::size_t k = 0;
                     ( (product.exponent) &&
                       (k < product.exponent->products.size()) ); ++k)
                {
                    const expr_form one  = of_product(
                        product.exponent->products[k]);
                    const bool      mine = ( (holds(one, _t)) &&
                                             (!holds(one, 0)) );

                    powers[ (mine) ? 0 : 1 ] = plus(powers[ (mine) ? 0 : 1 ],
                                                    one);
                }

                const expr_form of   = times(of_product(key),
                                             of_exponential(powers[0]));
                const expr_form left = times(of_product(rest),
                                             of_exponential(powers[1]));

                while ( (j < _keys.size()) &&
                        (expr_form_order(_keys[j], of) != 0) )
                {
                    ++j;
                }

                if (j == _keys.size())
                {
                    _keys.push_back(of);
                    _rests.push_back(expr_form());
                }

                _rests[j] = plus(_rests[j], left);
            }

            return;
        }

        // in_terms
        //   _a with the kernel _t for _u, wherever it is seen: _u itself, times
        // a number and with one added; its powers; an exponential's, whole
        // ones; of a sine or a cosine also the other's square; and in what else
        // holds no more of the variable then.
        expr_form
        in_terms(
            const expr_form& _a,
            const expr_form& _u,
            std::size_t      _t
        )
        {
            const expr_form          t     = of_kernel(_t, value(1));
            const expr_form_product& first = _u.products[0];
            const bool               one   = (_u.products.size() == 1);
            const bool               power_ =
                ( (one) && (first.exponent) && (first.factors.empty()) );
            const bool               kernel_ =
                ( (one) && (!first.exponent)       &&
                  (first.factors.size() == 1)      &&
                  (first.coefficient == value(1))  &&
                  (first.factors[0].power == value(1)) );
            expr_form                by;
            expr_form                rest;
            expr_form                x;
            polynomial               line;

            // of a line, the variable too; of another polynomial what is one
            // in it
            if (polynomial_of(_u, line))
            {
                polynomial p;
                expr_form  made;

                if (line.size() == 2)
                {
                    x = over(minus(t, line[0]), line[1]);
                }
                else if ( (varies(_a)) && (polynomial_of(_a, p))  &&
                          (p.size() > line.size())                &&
                          (digits_of(p, line, t, made)) )
                {
                    return made;
                }
            }

            // a multiple of it and a number
            if ( (!power_) && (varies(_a)) &&
                 (multiple_seen(_a, _u, by, rest)) )
            {
                return plus(times(by, t), rest);
            }

            expr_form sum;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                expr_form_product product = _a.products[i];
                expr_form         made    = number(product.coefficient);

                if ( (one) && (!power_) && (!kernel_) )
                {
                    made = times(made, tangent_taken(product, _u, _t));
                    made = times(made, powers_taken(product, first, _t));
                }

                if (product.exponent)
                {
                    made = times(made,
                                 (power_)
                                     ? exponent_in_terms(*product.exponent,
                                                         _u, _t)
                                     : exponential_in_terms(
                                           *product.exponent, _u, _t));
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_factor& factor = product.factors[j];

                    if ( (kernel_) &&
                         (factor.kernel == first.factors[0].kernel) )
                    {
                        made = times(made, of_kernel(_t, factor.power));

                        continue;
                    }

                    made = times(made,
                                 ( (factor.kernel == 0) && (!x.empty()) )
                                     ? power(x, factor.power)
                                     : kernel_in_terms(factor, _u, _t));
                }

                sum = plus(sum, made);
            }

            return sum;
        }

        // digits_of
        //   whether the polynomial _a is one in _u, each remainder over it a
        // number; and it with _t for _u, to _out.
        bool
        digits_of(
            polynomial        _a,
            const polynomial& _u,
            const expr_form&  _t,
            expr_form&        _out
        )
        {
            expr_form by = number(value(1));

            _out = expr_form();

            while (!_a.empty())
            {
                polynomial       rest;
                const polynomial more = divided(_a, _u, rest);

                if ( (lost()) || (rest.size() > 1) )
                {
                    return false;
                }

                _out = plus(_out, times(by, (rest.empty()) ? expr_form()
                                                           : rest[0]));
                by   = times(by, _t);
                _a   = more;
            }

            return !lost();
        }

        // inverse_rule
        //   what holds a function of the logarithm of a line in x, or of an
        // inverse circular or hyperbolic function of one, by that, t: the line
        // is e to t, or the sine of t, and so on, so that sin(log(x)) dx is
        // sin(t) e^t dt. Once, as what it leaves may be such a function again.
        bool
        inverse_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<expr_form> parts;
            std::vector<bool>      seen;
            bool                   found = false;

            if (m_inverted)
            {
                return false;
            }

            parts_in(_f, parts, seen);

            for (std::size_t i = 0; ( (!found) && (i < parts.size()) ); ++i)
            {
                polynomial line;

                if ( (!is_inverse(parts[i], line)) ||
                     (!is_within(_f, parts[i].products[0].factors[0].kernel)) )
                {
                    continue;
                }

                m_inverted = true;
                found      = by_inverse(_f, parts[i], line, _out);
                m_inverted = false;

                if (!found)
                {
                    found_again();
                }
            }

            return found;
        }

        // is_inverse
        //   whether _u is the logarithm of a line in the variable, or an
        // inverse circular or hyperbolic function of one; and that, to _line.
        bool
        is_inverse(
            const expr_form& _u,
            polynomial&      _line
        )
        {
            if ( (_u.products.size() != 1) || (_u.products[0].exponent)  ||
                 (_u.products[0].factors.size() != 1)                    ||
                 (_u.products[0].factors[0].power != value(1))           ||
                 (_u.products[0].coefficient != value(1)) )
            {
                return false;
            }

            const expr_form_kernel& of = kernel(
                _u.products[0].factors[0].kernel);
            const bool              call =
                ( (of.kind == expr_form_kind::call) &&
                  (of.number < static_cast<dj_math_imax>(
                                   expr_form_function::made_log)) );

            return ( ( (call) || (of.kind == expr_form_kind::log) ||
                       (of.kind == expr_form_kind::atan) )  &&
                     (polynomial_of(of.form, _line))        &&
                     (_line.size() == 2) );
        }

        // half_wave
        //   struct: what a root of 1 + cos(w), or of its like, is by half of w:
        // the sum is _by times the square of r; and the sine and the cosine of
        // w, or its hyperbolic ones, their kernels and each by half of w.
        struct half_wave
        {
            expr_form   r;
            value       by;
            std::size_t waves[2];
            expr_form   halves[2];

            half_wave()
                : r(),
                  by(0),
                  waves(),
                  halves()
            {}
        };

        // half_root_rule
        //   what a root of 1 + cos(w), or of its like (is_square_of_half),
        // multiplies: that sum is a number times the square of an r in half of
        // w, so that its root over r is a number but for its sign, and has no
        // slope. The rest, w's own sine and cosine by half of w, is integrated
        // with r in the root's place, and takes the root over r as a factor.
        bool
        half_root_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::size_t  at = 0;
            half_wave    half;
            expr_form    g;
            expr_form    found;
            dj_math_imax n = 0;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _f.products[i].factors;

                for (std::size_t j = 0; ( (at == 0) && (j < factors.size()) );
                     ++j)
                {
                    at = ( ( (!factors[j].power.to(n)) &&
                             (is_square_of_half(factors[j].kernel, half)) )
                               ? factors[j].kernel
                               : 0 );
                }

                // of each product an odd power of the root
                const value power_ = power_of(_f.products[i], at) * value(2);

                if ( (at == 0) || (!power_.to(n)) || (n % 2 == 0) )
                {
                    return false;
                }

                expr_form_product rest = _f.products[i];
                expr_form         by   = scaled(
                    power(half.r, value(n)),
                    expr_whole_power(half.by, (n - 1) / 2));

                drop_kernel(rest, at);

                for (int k = 0; k < 2; ++k)
                {
                    const value times_ = power_of(rest, half.waves[k]);

                    if ( (times_ != value(0)) && (times_.to(n)) )
                    {
                        drop_kernel(rest, half.waves[k]);
                        by = times(by, power(half.halves[k], times_));
                    }
                }

                g = plus(g, times(of_product(rest), by));
            }

            if ( (at == 0) || (!integral(g, found)) )
            {
                return false;
            }

            const expr_form root_ = of_kernel(at, value::ratio(1, 2));

            _out = times(found, times(root_, power(half.r, value(-1))));

            return !lost();
        }

        // is_square_of_half
        //   whether the kernel _i is 1 + cos(w), 1 - cos(w), 1 + cosh(w) or
        // cosh(w) - 1, or one of the first two of a sine, which is the cosine
        // of w - pi / 2; and what that and w's functions are by half of it, to
        // _half.
        bool
        is_square_of_half(
            std::size_t _i,
            half_wave&  _half
        )
        {
            const expr_form_kernel of = kernel(_i);

            if ( (of.kind != expr_form_kind::sum) || (!of.varies) ||
                 (of.form.products.size() != 2) )
            {
                return false;
            }

            const bool               first = (!varies(of_product(
                                                  of.form.products[0])));
            const expr_form_product& one   =
                of.form.products[ (first) ? 0 : 1 ];
            const expr_form_product& wave  =
                of.form.products[ (first) ? 1 : 0 ];
            const bool               below = (wave.coefficient < value(0));

            if ( (one.exponent) || (!one.factors.empty()) || (wave.exponent)  ||
                 (wave.factors.size() != 1)                                   ||
                 (wave.factors[0].power != value(1)) )
            {
                return false;
            }

            const expr_form_kernel w    = kernel(wave.factors[0].kernel);
            const bool             flat = (w.kind == expr_form_kind::cosh);
            const bool             turn = (w.kind == expr_form_kind::sine);
            const value            size = ( (below) ? -wave.coefficient
                                                    : wave.coefficient );

            // of numbers of one size, the sum not below 0
            if ( ( (one.coefficient != size) &&
                   ( (!flat) || (one.coefficient != -size) ) )  ||
                 ( (flat) && (below) )                          ||
                 ( (!flat) && (w.kind != expr_form_kind::cosine) && (!turn) ) )
            {
                return false;
            }

            const expr_form quarter = ( (turn)
                                            ? scaled(pi(), value::ratio(1, 2))
                                            : expr_form() );
            const expr_form half    = scaled(minus(w.form, quarter),
                                             value::ratio(1, 2));
            const expr_form s       = circular(
                (flat) ? expr_form_kind::sinh : expr_form_kind::sine, half);
            const expr_form c       = circular(
                (flat) ? expr_form_kind::cosh : expr_form_kind::cosine, half);

            // cos(2 v) = 1 - 2 s^2 and sin(2 v) = 2 s c; of w = 2 v + pi / 2
            // the sine and less the cosine; cosh(2 v) = 1 + 2 s^2
            const expr_form even = plus(number(value(1)),
                                        scaled(times(s, s),
                                               value( (flat) ? 2 : -2 )));
            const expr_form odd  = scaled(times(s, c),
                                          value( (turn) ? -2 : 2 ));

            _half.by = size * value(2);
            _half.r  = ( ( (below) || (one.coefficient < value(0)) ) ? s : c );

            // of w itself, each of the coefficient 1
            for (int k = 0; k < 2; ++k)
            {
                const expr_form own = kernel_of(
                    (k == 0) ? ( (flat) ? expr_form_kind::sinh
                                        : expr_form_kind::sine )
                             : ( (flat) ? expr_form_kind::cosh
                                        : expr_form_kind::cosine ),
                    w.form, 0);

                if (own.products.empty())
                {
                    return false;
                }

                _half.waves[k]  = own.products[0].factors[0].kernel;
                _half.halves[k] = ( ((k == 0) == turn) ? even : odd );
            }

            return !lost();
        }

        // is_within
        //   whether the kernel _i is in the argument of a function that _a
        // holds, or in e's: but not a logarithm there, which is a power.
        bool
        is_within(
            const expr_form& _a,
            std::size_t      _i
        ) const
        {
            const bool power_ = (kernel(_i).kind == expr_form_kind::log);

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && (!power_) &&
                     (holds(*product.exponent, _i)) )
                {
                    return true;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of =
                        kernel(product.factors[j].kernel);

                    if ( (product.factors[j].kernel != _i)  &&
                         (of.kind != expr_form_kind::sum)   &&
                         (holds(of.form, _i)) )
                    {
                        return true;
                    }
                }
            }

            return false;
        }

        // by_inverse
        //   inverse_rule's work, by the function _u of _line: that as a
        // function of t, and the root of 1 less its square, or of 1 more, the
        // other function of t, of which dx is a power.
        bool
        by_inverse(
            const expr_form&  _f,
            const expr_form&  _u,
            const polynomial& _line,
            expr_form&        _out
        )
        {
            typedef expr_form_function named;

            const std::size_t      at    = _u.products[0].factors[0].kernel;
            const expr_form_kernel of    = kernel(at);
            const expr_form        one   = number(value(1));
            const named            which =
                ( (of.kind == expr_form_kind::atan)
                      ? named::made_atan
                      : ( (of.kind == expr_form_kind::log)
                              ? named::made_log
                              : static_cast<named>(of.number) ) );
            const bool             flat  = ( (which == named::asinh)  ||
                                             (which == named::acosh)  ||
                                             (which == named::atanh) );
            const bool             more  = ( (which == named::asinh) ||
                                             (which == named::made_atan) );

            // what the other function is the root of, in the variable there
            // was; an acosh's is that of u - 1 times that of u + 1
            const expr_form square = ( (which == named::acosh)
                                           ? minus(of.form, one)
                                           : plus(one, scaled(
                                                 times(of.form, of.form),
                                                 value( (more) ? 1 : -1 ))) );
            const expr_form next   = plus(of.form, one);
            const place_of  was    = entered(_u);
            const expr_form s      = circular(
                (flat) ? expr_form_kind::sinh : expr_form_kind::sine,
                variable());
            const expr_form c      = circular(
                (flat) ? expr_form_kind::cosh : expr_form_kind::cosine,
                variable());
            expr_form       line;
            expr_form       other;
            expr_form       g;
            dj_math_imax    dx = 1;

            // by the function
            switch (which)
            {
                case named::asin:
                case named::asinh:
                    line  = s;
                    other = c;
                    break;
                case named::acos:
                    line  = c;
                    other = s;
                    break;
                case named::acosh:
                    line  = c;
                    other = s;
                    break;
                case named::atanh:
                case named::made_atan:
                    line  = over(s, c);
                    other = power(c, value(-1));
                    dx    = 2;
                    break;
                default:
                    line = exponential(variable());
                    break;
            }

            const expr_form x  = over(minus(line, _line[0]), _line[1]);
            const expr_form by = ( (other.empty())
                                       ? derivative(x)
                                       : scaled(under(_line[1]), value(
                                             (which == named::acos) ? -1
                                                                    : 1 )) );

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _f.products.size()) ); ++i)
            {
                expr_form_product rest = _f.products[i];
                expr_form         made = by;

                if (!other.empty())
                {
                    const dj_math_imax n = roots_taken(rest, square, made);

                    made = times(made, power(other, value(dx + n)));

                    if (which == named::acosh)
                    {
                        const dj_math_imax m = roots_taken(rest, next, made);

                        // of the two roots one power, a whole one of the last
                        if ((m - n) % 2 != 0)
                        {
                            left(was);

                            return false;
                        }

                        made = times(made, power(plus(c, one),
                                                 value((m - n) / 2)));
                    }
                }

                g = plus(g, times(made, raised_by(of_product(rest), at,
                                                  value(1), x)));
            }

            // back, each function of _u by what that is of
            expr_form  found;
            const bool known = ( (!lost()) && (integral(g, found)) );

            left(was);

            if (known)
            {
                m_unwound = true;
                _out      = composed(found, _u);
                m_unwound = false;
            }

            return ( (known) && (!lost()) );
        }

        // roots_taken
        //   how often the root of the sum _b the product _a has, twice the
        // power of _b that it has: _a without it, and _by times that power of
        // the number above 0 that _a's is of _b; 0, where it has none.
        dj_math_imax
        roots_taken(
            expr_form_product& _a,
            const expr_form&   _b,
            expr_form&         _by
        )
        {
            for (std::size_t j = 0; j < _a.factors.size(); ++j)
            {
                const expr_form_factor factor = _a.factors[j];
                const value            twice  = factor.power + factor.power;
                expr_form              number_;
                value                  size(0);
                dj_math_imax           n = 0;

                if ( (kernel(factor.kernel).kind == expr_form_kind::sum)  &&
                     (twice.to(n))                                        &&
                     (multiple_of(kernel(factor.kernel).form, _b,
                                  number_))                               &&
                     (rational(number_, size)) && (size > value(0)) )
                {
                    _by = times(_by, number_power(size, factor.power));
                    drop_kernel(_a, factor.kernel);

                    return n;
                }
            }

            return 0;
        }

        // tangent_taken
        //   of a _u that is a tangent, and _t for it: what the product _a has
        // of its angle's sine and cosine, and of sums of them (tangent_sum) to
        // whole powers, where it is a function of _t, and _a without that;
        // else 1, and _a as it is. A sine is a cosine times _t, and an even
        // power of the cosine one of 1 + _t^2, or of 1 - _t^2 of a hyperbolic
        // one.
        expr_form
        tangent_taken(
            expr_form_product& _a,
            const expr_form&   _u,
            std::size_t        _t
        )
        {
            const expr_form   one  = number(value(1));
            const std::size_t no   = m_kernels.size();
            expr_form_product rest = _a;
            expr_form         made = one;
            std::size_t       s    = no;
            std::size_t       c    = no;
            dj_math_imax      n    = 0;

            for (std::size_t i = 0; i < _u.products[0].factors.size(); ++i)
            {
                const std::size_t at = _u.products[0].factors[i].kernel;

                ( (is_other(kernel(at).kind)) ? c : s ) = at;
            }

            if ( (s == no) || (c == no) || (!is_tangent_of(_u, kernel(c))) ||
                 (!power_of(_a, s).to(n)) )
            {
                return one;
            }

            value power_ = power_of(_a, c) + value(n);

            made = of_kernel_power_of(_t, value(n));
            drop_kernel(rest, s);
            drop_kernel(rest, c);

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                const expr_form_factor& factor = _a.factors[i];
                expr_form               sum;
                dj_math_imax            of     = 0;

                if ( (kernel(factor.kernel).kind == expr_form_kind::sum)  &&
                     (factor.power.to(n))                                 &&
                     (tangent_sum(kernel(factor.kernel).form, s, c, _t,
                                  sum, of)) )
                {
                    made   = times(made, power(sum, factor.power));
                    power_ = power_ + (value(of) * factor.power);
                    drop_kernel(rest, factor.kernel);
                }
            }

            if ( (lost()) || (!power_.to(n)) || (n % 2 != 0) )
            {
                return one;
            }

            _a = rest;

            return times(made, power(tangent_square(c, _t), value(-n / 2)));
        }

        // tangent_square
        //   1 + _t^2, of a _t that is the tangent of the angle of the cosine
        // _c: 1 over its square; and of a hyperbolic one 1 - _t^2.
        expr_form
        tangent_square(
            std::size_t _c,
            std::size_t _t
        )
        {
            return plus(number(value(1)),
                        scaled(of_kernel(_t, value(2)),
                               value( (kernel(_c).kind == expr_form_kind::cosh)
                                          ? -1
                                          : 1 )));
        }

        // tangent_sum
        //   whether the sum _a is the cosine _c to a power, _n, times a
        // function of the tangent _t, and that, to _out: each part of it whole
        // powers of the sine _s and of _c, of one parity together.
        bool
        tangent_sum(
            const expr_form& _a,
            std::size_t      _s,
            std::size_t      _c,
            std::size_t      _t,
            expr_form&       _out,
            dj_math_imax&    _n
        )
        {
            const expr_form square = tangent_square(_c, _t);
            bool            seen   = false;
            dj_math_imax    k      = 0;
            dj_math_imax    m      = 0;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                if ( (!power_of(_a.products[i], _s).to(k)) ||
                     (!power_of(_a.products[i], _c).to(m)) )
                {
                    return false;
                }

                _n   = ( ( (i == 0) || (k + m > _n) ) ? k + m : _n );
                seen = ( (seen) || (k != 0) || (m != 0) );
            }

            for (std::size_t i = 0; ( (seen) && (i < _a.products.size()) ); ++i)
            {
                expr_form_product rest = _a.products[i];

                static_cast<void>(power_of(rest, _s).to(k));
                static_cast<void>(power_of(rest, _c).to(m));
                drop_kernel(rest, _s);
                drop_kernel(rest, _c);

                if ( ((_n - k - m) % 2 != 0) || (varies(of_product(rest))) )
                {
                    return false;
                }

                const expr_form left = times(of_product(rest),
                                             of_kernel_power_of(_t, value(k)));
                const expr_form by   = power(square,
                                             value((_n - k - m) / 2));

                _out = plus(_out, times(left, by));
            }

            return ( (seen) && (!lost()) );
        }

        // powers_taken
        //   the kernel _t to the power the product _a has of the product _u,
        // each kernel of _u's to that times its power there, and _a without
        // them; 1 where it has none.
        expr_form
        powers_taken(
            expr_form_product&       _a,
            const expr_form_product& _u,
            std::size_t              _t
        )
        {
            if ( (_u.exponent) || (_u.factors.empty()) )
            {
                return number(value(1));
            }

            const value  n     = power_of(_a, _u.factors[0].kernel) /
                                 _u.factors[0].power;
            dj_math_imax whole = 0;

            for (std::size_t i = 0; i < _u.factors.size(); ++i)
            {
                if ( (!n.to(whole)) ||
                     (power_of(_a, _u.factors[i].kernel) !=
                          n * _u.factors[i].power) )
                {
                    return number(value(1));
                }
            }

            for (std::size_t i = 0; ( (n != value(0)) &&
                                      (i < _u.factors.size()) ); ++i)
            {
                _a = without(_a, _u.factors[i].kernel).products[0];
            }

            return of_kernel_power_of(_t, n);
        }

        // multiple_seen
        //   whether _a is _by, a number, times _u and _rest, another.
        bool
        multiple_seen(
            const expr_form& _a,
            const expr_form& _u,
            expr_form&       _by,
            expr_form&       _rest
        )
        {
            const expr_form a = varying_of(_a);
            const expr_form u = varying_of(_u);

            if ( (a.empty()) || (u.empty()) ||
                 (a.products.size() != u.products.size()) )
            {
                return false;
            }

            const bool seen = multiple_of(a, u, _by);

            if (seen)
            {
                _rest = minus(_a, times(_by, _u));
            }

            return seen;
        }

        // exponent_in_terms, exponential_in_terms
        //   e to _a with _t for _u: of a _u that is e to w, _t to a whole power
        // times e to what is left, where each part of w that varies is as many
        // times in _a, so that what is left is less than _a; and of any other,
        // e to _a's own terms.
        expr_form
        exponent_in_terms(
            const expr_form& _a,
            const expr_form& _u,
            std::size_t      _t
        )
        {
            const expr_form&  w    = *_u.products[0].exponent;
            const expr_form   of   = varying_of(w);
            const std::size_t most = varying_of(_a).products.size();
            dj_math_imax      n    = 0;

            // _a's multiple of w, by w's first part that varies
            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _a.products.size()) ); ++i)
            {
                if (expr_form_order(_a.products[i], of.products[0],
                                    false) != 0)
                {
                    continue;
                }

                const value     by   = _a.products[i].coefficient /
                                       of.products[0].coefficient;
                const expr_form rest = minus(_a, scaled(w, by));

                if ( (by.to(n)) &&
                     (varying_of(rest).products.size() +
                          of.products.size() == most) )
                {
                    return times(of_kernel(_t, by),
                                 exponential_in_terms(rest, _u, _t));
                }
            }

            return exponential_in_terms(_a, _u, _t);
        }

        expr_form
        exponential_in_terms(
            const expr_form& _a,
            const expr_form& _u,
            std::size_t      _t
        )
        {
            if ( (lost()) || (!varies(_a)) )
            {
                return of_exponential(_a);
            }

            const expr_form made = in_terms(_a, _u, _t);

            return ( (holds(made, 0)) ? of_exponential(_a)
                                      : exponential(made) );
        }

        // kernel_in_terms
        //   the factor _a with _t for _u: a square of the function whose square
        // the one of _u gives; a hyperbolic one of a multiple of e's argument;
        // and a function of what then holds no more of the variable.
        expr_form
        kernel_in_terms(
            const expr_form_factor& _a,
            const expr_form&        _u,
            std::size_t             _t
        )
        {
            const expr_form_kernel   of    = kernel(_a.kernel);
            const expr_form          same  = of_kernel(_a.kernel, _a.power);
            const expr_form_product& first = _u.products[0];
            const expr_form          t     = of_kernel(_t, value(1));
            const expr_form          one   = number(value(1));
            dj_math_imax             n     = 0;

            if ( (!of.varies) || (_a.kernel == 0) )
            {
                return same;
            }

            // the other function of one angle, squared
            if ( (is_circular(of.kind)) && (_u.products.size() == 1)  &&
                 (!first.exponent) && (first.factors.size() == 1)     &&
                 (first.coefficient == value(1))                      &&
                 (first.factors[0].power == value(1)) && (_a.power.to(n)) )
            {
                const expr_form_kernel& u = kernel(first.factors[0].kernel);
                const expr_form_kind    a = of.kind;
                const expr_form_kind    b = u.kind;
                const bool              wave =
                    ( ( (a == expr_form_kind::sine) &&
                        (b == expr_form_kind::cosine) ) ||
                      ( (a == expr_form_kind::cosine) &&
                        (b == expr_form_kind::sine) ) );
                const bool              flat =
                    ( ( (a == expr_form_kind::sinh) &&
                        (b == expr_form_kind::cosh) ) ||
                      ( (a == expr_form_kind::cosh) &&
                        (b == expr_form_kind::sinh) ) );

                if ( ( (wave) || (flat) ) &&
                     (expr_form_order(of.form, u.form) == 0) )
                {
                    const dj_math_imax odd    = ((n % 2) + 2) % 2;
                    const expr_form    square =
                        ( (wave)
                              ? minus(one, times(t, t))
                              : ( (a == expr_form_kind::sinh)
                                      ? minus(times(t, t), one)
                                      : plus(times(t, t), one) ) );

                    return times(power(square, value((n - odd) / 2)),
                                 of_kernel_power(_a.kernel, odd));
                }
            }

            // a cosine beside its tangent: its square's reciprocal 1 + t^2, or
            // the hyperbolic one's 1 - t^2
            if ( (is_other(of.kind)) && (is_tangent_of(_u, of)) &&
                 (_a.power.to(n)) && (n % 2 == 0) )
            {
                return power(plus(one, scaled(times(t, t), value(
                                 (of.kind == expr_form_kind::cosh) ? -1
                                                                   : 1 ))),
                             value(-n / 2));
            }

            // of a multiple of e's argument, and no function of it
            if ( ( (of.kind == expr_form_kind::sinh) ||
                   (of.kind == expr_form_kind::cosh) )          &&
                 (_u.products.size() == 1) && (first.exponent)  &&
                 (first.factors.empty()) )
            {
                const expr_form up = exponent_in_terms(of.form, _u, _t);

                if ( (!holds(up, 0)) && (up.products.size() == 1) &&
                     ( (!up.products[0].exponent) ||
                       (!varies(*up.products[0].exponent)) ) )
                {
                    const bool odd = (of.kind == expr_form_kind::sinh);

                    return power(
                        scaled(plus(up, scaled(power(up, value(-1)),
                                               value( (odd) ? -1 : 1 ))),
                               value::ratio(1, 2)),
                        _a.power);
                }
            }

            const expr_form form = in_terms(of.form, _u, _t);

            if ( (lost()) || (holds(form, 0)) )
            {
                return same;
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
                    return power(made(static_cast<expr_form_function>(
                                          of.number),
                                      form),
                                 _a.power);
                default:
                    break;
            }

            return ( (is_circular(of.kind))
                         ? power(circular(of.kind, form), _a.power)
                         : same );
        }

        // is_tangent_of
        //   whether _u is the tangent of the angle of the cosine _c, or the
        // hyperbolic one.
        bool
        is_tangent_of(
            const expr_form&        _u,
            const expr_form_kernel& _c
        ) const
        {
            if ( (_u.products.size() != 1) || (_u.products[0].exponent) ||
                 (_u.products[0].factors.size() != 2) )
            {
                return false;
            }

            const std::vector<expr_form_factor>& factors =
                _u.products[0].factors;
            const bool                           first   =
                (is_other(kernel(factors[0].kernel).kind));
            const expr_form_factor&              c       =
                factors[ (first) ? 0 : 1 ];
            const expr_form_factor&              s       =
                factors[ (first) ? 1 : 0 ];

            return ( (kernel(c.kernel).kind == _c.kind)    &&
                     (expr_form_order(kernel(c.kernel).form,
                                      _c.form) == 0)       &&
                     (expr_form_order(kernel(s.kernel).form,
                                      _c.form) == 0)       &&
                     (kernel(s.kernel).kind ==
                          ( (_c.kind == expr_form_kind::cosh)
                                ? expr_form_kind::sinh
                                : expr_form_kind::sine ))  &&
                     (c.power == value(-1)) && (s.power == value(1)) );
        }

        // ---- by parts --------------------------------------------------

        // primitive_rule
        //   a polynomial in a logarithm or an inverse function l, its
        // coefficients anything: from the greatest power of l down, the
        // coefficient's antiderivative s times it, l^n s, whose slope leaves n
        // l^(n - 1) l' s among the lower ones; a multiple c of l in s makes c
        // l^(n + 1) / (n + 1).
        bool
        primitive_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<std::size_t> tried_;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                for (std::size_t j = 0; j < _f.products[i].factors.size();
                     ++j)
                {
                    const std::size_t       l  =
                        _f.products[i].factors[j].kernel;
                    const expr_form_kernel& of = kernel(l);
                    dj_math_imax            n  = 0;
                    bool                    known = false;

                    for (std::size_t k = 0; k < tried_.size(); ++k)
                    {
                        known = ( (known) || (tried_[k] == l) );
                    }

                    if ( (known) || (!of.varies)                   ||
                         ( (of.kind != expr_form_kind::log)   &&
                           (of.kind != expr_form_kind::atan)  &&
                           (of.kind != expr_form_kind::call) )     ||
                         (!_f.products[i].factors[j].power.to(n))  ||
                         (n < 1) )
                    {
                        continue;
                    }

                    tried_.push_back(l);

                    if (by_primitive(_f, l, _out))
                    {
                        return true;
                    }

                    found_again();
                    _out = expr_form();
                }
            }

            return false;
        }

        // by_primitive
        //   primitive_rule's work, l the kernel _l.
        bool
        by_primitive(
            expr_form   _f,
            std::size_t _l,
            expr_form&  _out
        )
        {
            const expr_form slope = kernel_derivative(_l);
            dj_math_imax    most  = 0;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const value  power = power_of(_f.products[i], _l);
                dj_math_imax n     = 0;

                if ( (!power.to(n)) || (n < 0) || (n > 32) )
                {
                    return false;
                }

                most = ( (n > most) ? n : most );
            }

            for (dj_math_imax n = most; n > 0; --n)
            {
                expr_form of;
                expr_form s;
                expr_form c;

                for (std::size_t i = 0; i < _f.products.size(); ++i)
                {
                    if (power_of(_f.products[i], _l) == value(n))
                    {
                        of = plus(of, without(_f.products[i], _l));
                    }
                }

                if (of.empty())
                {
                    continue;
                }

                if (!integral(of, s))
                {
                    return false;
                }

                multiple_of_primitive(s, _l, c);

                const expr_form up   = of_kernel_power(_l, n);
                const expr_form more = scaled(times(c, of_kernel_power(
                                                           _l, n + 1)),
                                              value::ratio(1, n + 1));

                // a power of l in s is none of a polynomial's in l
                for (std::size_t i = 0; i < s.products.size(); ++i)
                {
                    if (power_of(s.products[i], _l) != value(0))
                    {
                        return false;
                    }
                }

                _out = plus(_out, plus(more, times(s, up)));
                _f   = minus(minus(_f, times(of, up)),
                             scaled(times(times(s, slope),
                                          of_kernel_power(_l, n - 1)),
                                    value(n)));
            }

            expr_form rest;

            if ( (lost()) || (nothing(_f)) )
            {
                return !lost();
            }

            const bool found = integral(_f, rest);

            _out = plus(_out, rest);

            return ( (found) && (!lost()) );
        }

        // multiple_of_primitive
        //   the number _c that the kernel _l, or an integral's own of the same
        // slope, has in _s, taken out of it.
        void
        multiple_of_primitive(
            expr_form&  _s,
            std::size_t _l,
            expr_form&  _c
        )
        {
            const expr_form_kernel& l   = kernel(_l);
            const bool             log_ = (l.kind == expr_form_kind::log);
            const bool             atan_ = (l.kind == expr_form_kind::atan);
            expr_form              rest;

            for (std::size_t i = 0; i < _s.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                bool              same = false;

                parted(_s.products[i], constant, varying);

                if ( (!varying.exponent) && (varying.factors.size() == 1) &&
                     (varying.factors[0].power == value(1)) )
                {
                    const std::size_t       at = varying.factors[0].kernel;
                    const expr_form_kernel& of = kernel(at);

                    same = ( (at == _l) ||
                             ( (of.kind == expr_form_kind::call)             &&
                               ( ( (log_) &&
                                   (of.number == static_cast<dj_math_imax>(
                                        expr_form_function::made_log)) ) ||
                                 ( (atan_) &&
                                   (of.number == static_cast<dj_math_imax>(
                                        expr_form_function::made_atan)) ) )  &&
                               (expr_form_order(of.form, l.form) == 0) ) );
                }

                if (same)
                {
                    _c = plus(_c, constant);
                }
                else
                {
                    rest = plus(rest, of_product(_s.products[i]));
                }
            }

            _s = rest;

            return;
        }

        // quotient_rule
        //   by a part d that divides, to a power q of -2 or less: a d^q less
        // the slope of a / ((q + 1) d') d^(q + 1), where d' divides a, has d to
        // a greater one; and so on, till what is left has an antiderivative.
        bool
        quotient_rule(
            const expr_form& _f,
            expr_form&       _out
        ) D_OVERRIDE
        {
            std::vector<std::size_t> kernels;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _f.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    bool known = false;

                    for (std::size_t k = 0; k < kernels.size(); ++k)
                    {
                        known = ( (known) ||
                                  (kernels[k] == factors[j].kernel) );
                    }

                    if ( (!known) && (factors[j].kernel != 0)  &&
                         (kernel(factors[j].kernel).varies)    &&
                         (factors[j].power < value(-1)) )
                    {
                        kernels.push_back(factors[j].kernel);
                    }
                }
            }

            for (std::size_t i = 0; i < kernels.size(); ++i)
            {
                if (by_quotient(_f, kernels[i], _out))
                {
                    return true;
                }

                found_again();
                _out = expr_form();
            }

            return false;
        }

        // by_quotient
        //   quotient_rule's work, d the kernel _d.
        bool
        by_quotient(
            expr_form   _f,
            std::size_t _d,
            expr_form&  _out
        )
        {
            const expr_form   slope = kernel_derivative(_d);
            const std::size_t most  = 64 + (4 * weight(_f));
            value             was(0);
            expr_form         rest;

            for (int round = 0; ( (!lost()) && (round < 16) ); ++round)
            {
                value     q(0);
                expr_form a;
                expr_form p;

                _f = lowered(_f, _d);

                for (std::size_t i = 0; i < _f.products.size(); ++i)
                {
                    const value power_ = power_of(_f.products[i], _d);

                    q = ( (power_ < q) ? power_ : q );
                }

                if (q >= value(-1))
                {
                    break;
                }

                // no greater a power than the round before left
                if ( (round > 0) && (q <= was) )
                {
                    return false;
                }

                was = q;

                for (std::size_t i = 0; i < _f.products.size(); ++i)
                {
                    if (power_of(_f.products[i], _d) == q)
                    {
                        a = plus(a, without(_f.products[i], _d));
                    }
                }

                if (shared_out(a, slope, p))
                {
                    p = times(scaled(p, value(1) / (q + value(1))),
                              of_kernel(_d, q + value(1)));
                }
                else if (!by_other(a, _d, q, p))
                {
                    return false;
                }

                _out = plus(_out, p);
                _f   = minus(_f, derivative(p));

                // no simpler for it
                if (weight(_f) > most)
                {
                    return false;
                }
            }

            if ( (lost()) || (nothing(_f)) )
            {
                return !lost();
            }

            const bool found = integral(_f, rest);

            _out = plus(_out, rest);

            return ( (found) && (!lost()) );
        }

        // lowered
        //   _f with the squares of the sine beside a power below 0 of its
        // cosine _d as 1 less _d's square, or the hyperbolic one's as that less
        // 1: _d's powers beneath in one form.
        expr_form
        lowered(
            const expr_form& _f,
            std::size_t      _d
        )
        {
            const expr_form_kernel& d = kernel(_d);

            if (!is_other(d.kind))
            {
                return _f;
            }

            const bool        flat = (d.kind == expr_form_kind::cosh);
            const expr_form   s    = circular(
                (flat) ? expr_form_kind::sinh : expr_form_kind::sine, d.form);
            const std::size_t at   = s.products[0].factors[0].kernel;
            const value       sign = s.products[0].coefficient;
            expr_form         made;

            for (std::size_t i = 0; ( (!lost()) &&
                                      (i < _f.products.size()) ); ++i)
            {
                expr_form    one = of_product(_f.products[i]);
                dj_math_imax n   = 0;

                if ( (sign == value(1))                         &&
                     (power_of(_f.products[i], _d) < value(0))  &&
                     (power_of(_f.products[i], at).to(n)) && (n > 1) )
                {
                    // s^2 d^q is d^q - d^(q + 2), or d^(q + 2) - d^q
                    const expr_form less = times_kernel(one, at, value(-2));
                    const expr_form more = times_kernel(less, _d, value(2));

                    one = lowered( (flat) ? minus(more, less)
                                          : minus(less, more), _d);
                }

                made = plus(made, one);
            }

            return made;
        }

        // by_other
        //   for a sine or a cosine d, or a hyperbolic one, the kernel _d, to
        // the power _q of -2 or less: whether the slope of its angle divides
        // _a; and the other function of that angle over d^(-_q - 1) times what
        // has _a d^_q in its slope, and greater powers of d alone, to _out.
        bool
        by_other(
            const expr_form& _a,
            std::size_t      _d,
            const value&     _q,
            expr_form&       _out
        )
        {
            const expr_form_kernel& d = kernel(_d);
            const bool             up = ( (d.kind == expr_form_kind::cosine) ||
                                          (d.kind == expr_form_kind::cosh) );
            expr_form              p;

            if ( (!is_circular(d.kind)) ||
                 (!shared_out(_a, derivative(d.form), p)) )
            {
                return false;
            }

            const expr_form other = circular(
                (d.kind == expr_form_kind::cosine)
                    ? expr_form_kind::sine
                    : ( (d.kind == expr_form_kind::sine)
                            ? expr_form_kind::cosine
                            : ( (up) ? expr_form_kind::sinh
                                     : expr_form_kind::cosh ) ),
                d.form);

            _out = times(times(scaled(p, value( (up) ? -1 : 1 ) /
                                             (_q + value(1))),
                               other),
                         of_kernel(_d, _q + value(1)));

            return !lost();
        }

        // shared_out
        //   whether _b, a slope, divides _a and leaves nothing that varies
        // beneath that was not there: a number, one product whose kernels each
        // product of _a has, or a sum _a is a multiple of. _a over _b, to _out.
        bool
        shared_out(
            const expr_form& _a,
            const expr_form& _b,
            expr_form&       _out
        )
        {
            if (_b.empty())
            {
                return false;
            }

            if (!varies(_b))
            {
                _out = times(_a, under(_b));

                return !lost();
            }

            // a sum: its common part, and what is left of both one by another
            if (_b.products.size() > 1)
            {
                expr_form_product up(value(1));
                expr_form_product down(value(1));
                const expr_form   a = apart(_a, true, up);
                const expr_form   b = apart(_b, true, down);
                expr_form         by;
                expr_form         rest;

                if ( (!exact_over(a, b, by)) ||
                     (!shared_out(of_product(up), of_product(down), rest)) )
                {
                    return false;
                }

                _out = times(rest, by);

                return !lost();
            }

            const std::vector<expr_form_factor>& factors =
                _b.products[0].factors;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const value have = power_of(_a.products[i],
                                                factors[j].kernel);

                    if ( (kernel(factors[j].kernel).varies)  &&
                         (factors[j].power > value(0))       &&
                         (have < factors[j].power) )
                    {
                        return false;
                    }
                }
            }

            _out = over_product(_a, _b.products[0]);

            return !lost();
        }

        // apart_rule
        //   the parts of _f that vary alike, but for the variable's whole
        // powers, each by itself.
        bool
        apart_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<expr_form_product> keys;
            std::vector<expr_form>         parts;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                dj_math_imax      n = 0;
                std::size_t       j = 0;

                parted(_f.products[i], constant, varying);

                if (power_of(varying, 0).to(n))
                {
                    varying = without(varying, 0).products[0];
                }

                while ( (j < keys.size()) &&
                        (expr_form_order(keys[j], varying, false) != 0) )
                {
                    ++j;
                }

                if (j == keys.size())
                {
                    keys.push_back(varying);
                    parts.push_back(expr_form());
                }

                parts[j] = plus(parts[j], of_product(_f.products[i]));
            }

            if (parts.size() < 2)
            {
                return false;
            }

            for (std::size_t j = 0; j < parts.size(); ++j)
            {
                expr_form one;

                if (!integral(parts[j], one))
                {
                    return false;
                }

                _out = plus(_out, one);
            }

            return !lost();
        }

        // constant_rule
        //   what has no slope, a number between its jumps: it times x.
        bool
        constant_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            if (!nothing(derivative(_f)))
            {
                return false;
            }

            _out = times(_f, variable());

            return !lost();
        }

        // polynomial_rule
        //   a polynomial p in the variable times one part t that varies: p s
        // less the antiderivative of p' s, s that of t.
        bool
        polynomial_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            expr_form_product key(value(1));
            polynomial        p;
            expr_form         s;
            expr_form         rest;
            expr_form         all;

            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                expr_form         constant;
                expr_form_product varying(value(1));
                dj_math_imax      n = 0;

                parted(_f.products[i], constant, varying);

                if ( (!power_of(varying, 0).to(n)) || (n < 0) )
                {
                    return false;
                }

                const expr_form left = without(varying, 0);

                if (i == 0)
                {
                    key = left.products[0];
                }

                if (expr_form_order(left.products[0], key, false) != 0)
                {
                    return false;
                }

                all = plus(all, times(constant, of_kernel_power(0, n)));
            }

            if ( (!polynomial_of(all, p)) || (p.size() < 2)  ||
                 (!integral(of_product(key), s))             ||
                 (!integral(times(form_of(slope_of(p)), s), rest)) )
            {
                return false;
            }

            _out = minus(times(all, s), rest);

            return !lost();
        }

        // sign_rule
        //   a function of the sign of a real u, or of its magnitude: the sign a
        // number whose square is 1; and where u is a x + b the antiderivative
        // less its value where that is 0, so that the whole is continuous
        // there. Of another u it may jump where u is 0.
        bool
        sign_rule(
            const expr_form& _f,
            expr_form&       _out
        )
        {
            std::vector<bool> seen;
            const std::size_t at = sign_in(_f, seen);
            polynomial        line;
            expr_form         sum;

            if (at == 0)
            {
                return false;
            }

            const bool straight = ( (polynomial_of(kernel(at).form, line)) &&
                                    (line.size() == 2) );

            // the sign, one of 1 and -1
            expr_form_kernel made(expr_form_kind::sign);

            made.number = static_cast<dj_math_imax>(at);
            made.open   = true;

            const std::size_t way = place(made);

            if (!integral(instead_of(_f, at, of_kernel(way, value(1))), sum))
            {
                return false;
            }

            // its value where the line is 0, where it has one there
            const expr_form less =
                ( (straight)
                      ? composed(sum, scaled(times(line[0], under(line[1])),
                                             value(-1)))
                      : expr_form() );

            if (lost())
            {
                found_again();
            }
            else if (!varies(less))
            {
                sum = minus(sum, less);
            }

            _out = instead_of(sum, way, of_kernel(at, value(1)));

            return !lost();
        }

        // sign_in
        //   the first kernel in _a that is the sign of what varies, or 0.
        std::size_t
        sign_in(
            const expr_form&   _a,
            std::vector<bool>& _seen
        ) const
        {
            std::size_t at = 0;

            for (std::size_t i = 0; ( (at == 0) && (i < _a.products.size()) );
                 ++i)
            {
                const expr_form_product& product = _a.products[i];

                at = ( ( (product.exponent) &&
                         (new_to(_seen, *product.exponent)) )
                           ? sign_in(*product.exponent, _seen)
                           : 0 );

                for (std::size_t j = 0; ( (at == 0) &&
                                          (j < product.factors.size()) ); ++j)
                {
                    const std::size_t       no = product.factors[j].kernel;
                    const expr_form_kernel& of = kernel(no);

                    at = ( ( (of.kind == expr_form_kind::sign) &&
                             (of.varies) )
                               ? no
                               : ( (new_to(_seen, no))
                                       ? sign_in(of.form, _seen)
                                       : 0 ) );
                }
            }

            return at;
        }

        // ---- found -----------------------------------------------------

        // settled
        //   _a with each logarithm and arctangent an integral made as the
        // language's function: the logarithm of a magnitude where it is to be.
        expr_form
        settled(
            expr_form _a
        )
        {
            for (std::size_t i = 0; ( (!lost()) && (i < m_kernels.size()) );
                 ++i)
            {
                const expr_form_kernel& of = kernel(i);

                if ( (of.kind != expr_form_kind::call) || (!of.varies) ||
                     (!holds(_a, i)) )
                {
                    continue;
                }

                const expr_form_function which =
                    static_cast<expr_form_function>(of.number);
                const bool               size  = is_absolute(of.form);

                if (which == expr_form_function::made_atan)
                {
                    _a = instead_of(_a, i, arctangent(of.form));
                }
                else if ( (which == expr_form_function::made_log) &&
                          ( (!size) || (is_real(of.form)) ) )
                {
                    _a = instead_of(_a, i, kernel_of(
                        expr_form_kind::log,
                        (size) ? times(of.form, signed_of(of.form)) : of.form,
                        0));
                }
            }

            return _a;
        }

        // proved
        //   whether _a is 0 by the rules: as it is, or with each function of an
        // angle's multiples by that angle's sine and cosine, and each
        // hyperbolic one beside exponentials by those.
        bool
        proved(
            const expr_form& _a
        )
        {
            if (nothing(_a))
            {
                return true;
            }

            found_again();

            expr_form              made = _a;
            std::vector<expr_form> angles;

            for (std::size_t i = 0; i < m_kernels.size(); ++i)
            {
                const expr_form_kernel& of = kernel(i);
                std::size_t            j  = 0;

                if ( (!of.varies) || (!is_circular(of.kind)) ||
                     (!holds(_a, i)) )
                {
                    continue;
                }

                while ( (j < angles.size()) &&
                        (!angle_shared(of.form, angles[j])) )
                {
                    ++j;
                }

                if (j == angles.size())
                {
                    angles.push_back(of.form);
                }
            }

            for (std::size_t i = 0; ( (!lost()) && (i < m_kernels.size()) );
                 ++i)
            {
                const expr_form_kernel& of  = kernel(i);
                const bool             flat =
                    ( (of.kind == expr_form_kind::sinh) ||
                      (of.kind == expr_form_kind::cosh) );
                const bool             even =
                    ( (of.kind == expr_form_kind::cosine) ||
                      (of.kind == expr_form_kind::cosh) );

                if ( (!of.varies) || (!is_circular(of.kind)) ||
                     (!holds(made, i)) )
                {
                    continue;
                }

                // by exponentials, or by its angle's own functions
                if (flat)
                {
                    const expr_form up   = exponential(of.form);
                    const expr_form down = exponential(scaled(of.form,
                                                              value(-1)));

                    made = instead_of(made, i, scaled(
                        plus(up, scaled(down, value( (even) ? 1 : -1 ))),
                        value::ratio(1, 2)));

                    continue;
                }

                for (std::size_t j = 0; j < angles.size(); ++j)
                {
                    dj_math_imax k = 0;

                    if ( (!(of.form.products[0].coefficient /
                            angles[j].products[0].coefficient).to(k)) ||
                         (expr_form_order(of.form,
                                          scaled(angles[j], value(k))) != 0) )
                    {
                        continue;
                    }

                    if ( (k > 1) && (k <= 12) )
                    {
                        const angle_pair pair = pair_of(k, even, false);
                        const expr_form  s    = circular(
                            expr_form_kind::sine, angles[j]);
                        const expr_form  c    = circular(
                            expr_form_kind::cosine, angles[j]);

                        made = instead_of(made, i,
                                          plus(value_at(pair.a, s),
                                               times(c, value_at(pair.b,
                                                                 s))));
                    }

                    break;
                }
            }

            const bool gone = ( (!lost()) && (nothing(made)) );

            found_again();

            return gone;
        }

        // is_near
        //   whether _a, a slope less what it should be, is 0 as near as long
        // double computes it, at numbers for the variable and for each part
        // given: of 12 points at 3 or more, and at none another number. A point
        // where it is another counts for nothing where it is 0 to one side: a
        // function's branch cut, whose sides sqrt(1 - x^2) and cos(asin(x))
        // tell apart.
        bool
        is_near(
            const expr_form& _a
        ) const
        {
            static const long double sides[] = { 0.0L, 1.0e-9L, -1.0e-9L };
            int                      good    = 0;

            for (int i = 0; i < 12; ++i)
            {
                bool told = false;
                bool same = false;

                for (int j = 0; ( (!same) && ( (j == 0) || (told) ) &&
                                  (j < 3) ); ++j)
                {
                    long double       size = 0.0L;
                    const long double gap  = std::abs(
                        value_near(_a, i, sides[j], size));
                    const bool        known =
                        ( (gap < 1.0e300L) && (size < 1.0e30L) );

                    told = ( (told) || (known) );
                    same = ( (known) && (gap <= 1.0e-9L * (1.0L + size)) );
                    good += ( ( (same) && (j == 0) ) ? 1 : 0 );
                }

                if ( (told) && (!same) )
                {
                    return false;
                }
            }

            return (good >= 3);
        }

        // value_near
        //   the value of _a at the _i-th point, the variable _side to the side
        // of it, and to _size the greatest magnitude of a product in it.
        std::complex<long double>
        value_near(
            const expr_form& _a,
            int              _i,
            long double      _side,
            long double&     _size
        ) const
        {
            typedef std::complex<long double> number_;

            number_ sum(0.0L, 0.0L);

            for (std::size_t j = 0; j < _a.products.size(); ++j)
            {
                const expr_form_product& product = _a.products[j];
                long double              x       = 0.0L;
                long double              part    = 0.0L;

                static_cast<void>(product.coefficient.to(x));

                number_ of(x, 0.0L);

                if (product.exponent)
                {
                    of = of * std::exp(value_near(*product.exponent, _i,
                                                  _side, part));
                }

                for (std::size_t k = 0; k < product.factors.size(); ++k)
                {
                    long double    power = 0.0L;
                    dj_math_imax   n     = 0;
                    const value&   q     = product.factors[k].power;
                    const number_  base  =
                        kernel_near(product.factors[k].kernel, _i, _side);

                    static_cast<void>(q.to(power));

                    of = of * ( ( (q.to(n)) && (n < 64) && (n > -64) )
                                    ? std::pow(base, static_cast<int>(n))
                                    : std::exp(power * std::log(base)) );
                }

                sum   = sum + of;
                _size = ( (std::abs(of) > _size) ? std::abs(of) : _size );
            }

            return sum;
        }

        // kernel_near
        //   the value of the kernel _j at the _i-th point: of one that is
        // given, or the variable, a number of its kind, some way from the
        // others', and the variable _side to the side of that. All of them that
        // may be are below 0 at each fourth point, on one side of the cut there
        // but at the last, so that sqrt(a) sqrt(b) is not sqrt(a b).
        std::complex<long double>
        kernel_near(
            std::size_t _j,
            int         _i,
            long double _side
        ) const
        {
            typedef std::complex<long double> number_;

            const expr_form_kernel& of   = kernel(_j);
            long double             size = 0.0L;
            const number_           one(1.0L, 0.0L);

            // a number for each part and each point
            if ( (of.kind == expr_form_kind::variable) ||
                 (of.kind == expr_form_kind::given) )
            {
                const long double turn = static_cast<long double>(
                    ((_j * 37u) + (static_cast<std::size_t>(_i) * 53u) + 11u) %
                    97u) / 97.0L;
                const long double x    = 0.3L + (2.2L * turn);
                const bool        neg  = ( (!of.positive) &&
                                           ((_i % 4) == 1) );
                const long double y    = ( (of.kind == expr_form_kind::given)
                                               ? 0.0L
                                               : _side );
                const long double off  =
                    ( (_i == 1) ? 0.1L + (0.3L * turn)
                                : ( (_i == 5) ? -0.1L - (0.3L * turn)
                                              : 0.4L * (turn - 0.6L) ) );

                return number_( (neg) ? -x : x,
                                ( (of.real) || ((_i % 2) == 0) ) ? y
                                                                 : y + off );
            }

            if (of.kind == expr_form_kind::prime)
            {
                return number_(static_cast<long double>(of.number), 0.0L);
            }

            if (of.kind == expr_form_kind::pi)
            {
                return number_(std::acos(-1.0L), 0.0L);
            }

            if (of.kind == expr_form_kind::unit)
            {
                return number_(0.0L, 1.0L);
            }

            const number_ x = value_near(of.form, _i, _side, size);

            // by the function
            switch (of.kind)
            {
                case expr_form_kind::sum:
                    return x;
                case expr_form_kind::log:
                    return std::log(x);
                case expr_form_kind::sine:
                    return std::sin(x);
                case expr_form_kind::cosine:
                    return std::cos(x);
                case expr_form_kind::sinh:
                    return std::sinh(x);
                case expr_form_kind::cosh:
                    return std::cosh(x);
                case expr_form_kind::atan:
                    return std::atan(x);
                case expr_form_kind::sign:
                    return ( (x.real() < 0.0L) ? -one : one );
                case expr_form_kind::call:
                    break;
                default:
                    return number_(std::numeric_limits<
                                       long double>::infinity(), 0.0L);
            }

            switch (static_cast<expr_form_function>(of.number))
            {
                case expr_form_function::asin:
                    return std::asin(x);
                case expr_form_function::acos:
                    return std::acos(x);
                case expr_form_function::asinh:
                    return std::asinh(x);
                case expr_form_function::acosh:
                    return std::log(x + (std::sqrt(x + one) *
                                         std::sqrt(x - one)));
                case expr_form_function::atanh:
                    return (0.5L * std::log((one + x) / (one - x)));
                case expr_form_function::made_atan:
                    return std::atan(x);
                case expr_form_function::made_log:
                default:
                    break;
            }

            return std::log(x);
        }

        // the integrands under way, and the variables they are in
        std::vector<expr_form>   m_open;
        std::vector<std::size_t> m_scopes;
        // whether an inverse function is the variable (inverse_rule)
        bool                     m_inverted;
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_RULE 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RULE_HPP
