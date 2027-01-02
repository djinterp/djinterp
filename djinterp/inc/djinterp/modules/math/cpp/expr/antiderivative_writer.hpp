/*******************************************************************************
* djinterp [math]                                      antiderivative_writer.hpp
*
* A form of an antiderivative's (antiderivative_form.hpp) written back as a
* term: its products by what of them varies, over the polynomial in the variable
* that multiplies each such part, those above 0 first.
*   AS A READER WOULD HAVE IT. What together is a multiple of a sum beside a
* root of it is that root's power, x sqrt(x + 1) + sqrt(x + 1) as (x + 1) ^
* (3/2); a sine over its cosine is a tangent; an odd power of a cosine is
* written by its own powers where they are no more than its sine's; a sign
* beside what it is the sign of is its magnitude; what a number divides by
* stands beneath; a sum that is a power of another is written as that; and
* fractions, or logarithms, that cancel over one denominator do (recombined).
*   CUBE ROOTS are written as the integrand has them, cbrt(x) or x ^ (1/3):
* beside cbrt(x), x ^ (5/6) is cbrt(x) * sqrt(x), and x ^ (1/6) is sqrt(x) /
* cbrt(x).
*   LOGARITHMS. One an integral makes is log(u), or of a real u not known above
* 0 log(abs(u)), as the options have it (is_absolute). A quadratic of numbers
* in a real variable that has no real zero, x ^ 2 + x + 1, is above 0
* everywhere, and so needs no magnitude.
*   STEPS. Step 28 (4d) made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: antiderivative_rule.hpp's solver is of this class.
*
* OPTIONS
* -------
*   expr_antiderivative_options' logarithm (antiderivative_options.hpp): how a
* logarithm an integral makes is written.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_writer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A FORM WRITTEN
    --------------
    1.  expr_form_writer
    2.  expr_quotient_writer
    3.  expr_one_quotient
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WRITER_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WRITER_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>      // std::acos
#include <complex>    // std::complex, std::exp, std::log, ...
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <limits>     // std::numeric_limits
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax, dj_rational
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./antiderivative_form.hpp"      // expr_form_function, ...
#include "./antiderivative_options.hpp"   // expr_antiderivative_options, ...
#include "./antiderivative_wave.hpp"      // expr_wave_calculus
#include "./domain.hpp"                   // expr_declarations
#include "./operator.hpp"                 // expr_op, expr_op_kind
#include "./term.hpp"                     // expr_term


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  A FORM WRITTEN
//==============================================================================

    // 1.1
    // expr_form_writer
    //   class: the calculus of an integrand's forms with what writes one as a
    // term (the banner's).
    class expr_form_writer
        : public expr_wave_calculus
    {
    public:
        expr_form_writer(
            const expr_antiderivative_options& _options,
            const std::string&                 _variable,
            const expr_declarations&           _declared
        )
            : expr_wave_calculus(_options, _variable, _declared)
        {}

        // ---- a form written --------------------------------------------

        // written
        //   _a as a term: its products by what of them varies, over the
        // polynomial in the variable that multiplies each such part; those
        // above 0 first.
        expr_term
        written(
            const expr_form& _a
        )
        {
            std::vector<written_group> groups;
            std::vector<expr_term>     sides[2];

            if (!varies(_a))
            {
                return term_of(_a);
            }

            const std::vector<expr_form_product> products = gathered(_a);

            for (std::size_t i = 0; i < products.size(); ++i)
            {
                group_product(products[i], groups);
            }

            for (std::size_t i = 0; i < groups.size(); ++i)
            {
                reduce_group(groups[i]);
            }

            // a polynomial alone, or among the others, its number last
            std::vector<expr_term> numbers[2];

            for (std::size_t i = 0; i < groups.size(); ++i)
            {
                if ( (groups[i].key.factors.empty()) &&
                     (!groups[i].key.exponent) )
                {
                    write_monomials(groups[i], (groups.size() == 1), sides,
                                    numbers);
                }
                else
                {
                    write_group(groups[i], sides);
                }
            }

            for (int side = 0; side < 2; ++side)
            {
                sides[side].insert(sides[side].end(), numbers[side].begin(),
                                   numbers[side].end());
            }

            // below 0 alone: a minus before each
            expr_term sum;

            for (int below = 0; below < 2; ++below)
            {
                for (std::size_t i = 0; i < sides[below].size(); ++i)
                {
                    sum = ( (sum.empty())
                                ? ( (below == 1)
                                        ? opposite_of(sides[below][i])
                                        : sides[below][i] )
                                : expr_application(
                                      expr_op( (below == 1)
                                                   ? expr_op_kind::sub
                                                   : expr_op_kind::add ),
                                      sum, sides[below][i]) );
                }
            }

            return ( (sum.empty()) ? expr_number(value(0)) : sum );
        }

        // one_quotient
        //   whether _a has a kernel beneath, and is then written as one
        // quotient, to _out: beneath it each such kernel to the greatest power
        // a product has it there, and the least whole number that leaves whole
        // ones above; and above it what is left, multiplied out.
        bool
        one_quotient(
            const expr_form& _a,
            expr_term&       _out
        )
        {
            std::vector<expr_form_factor> beneath;
            std::vector<expr_term>        parts[2];
            expr_form                     over   = _a;
            dj_rational                   common = { 1, 1 };

            // each kernel's least power below 0, in the kernels' order
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    std::size_t at = 0;

                    if (!(factors[j].power < value(0)))
                    {
                        continue;
                    }

                    while ( (at < beneath.size()) &&
                            (beneath[at].kernel < factors[j].kernel) )
                    {
                        ++at;
                    }

                    if ( (at == beneath.size()) ||
                         (beneath[at].kernel != factors[j].kernel) )
                    {
                        beneath.insert(beneath.begin() +
                                           static_cast<std::ptrdiff_t>(at),
                                       factors[j]);
                    }
                    else if (factors[j].power < beneath[at].power)
                    {
                        beneath[at].power = factors[j].power;
                    }
                }
            }

            if (beneath.empty())
            {
                return false;
            }

            for (std::size_t i = 0; i < beneath.size(); ++i)
            {
                over = times_kernel(over, beneath[i].kernel,
                                    -beneath[i].power);
            }

            // whole numbers above
            for (std::size_t i = 0; i < over.products.size(); ++i)
            {
                dj_rational q = { 0, 1 };

                if (over.products[i].coefficient.to(q))
                {
                    common.den = (common.den /
                                  expr_gcd(common.den, q.den)) * q.den;
                }

                // more than such numbers hold
                if (common.den > 1000000000)
                {
                    return false;
                }
            }

            parts[0].push_back(written(scaled(over, value(common.den))));

            // the variable, the first kernel, and the others
            if (beneath[0].kernel == 0)
            {
                static_cast<void>(powers_written(expr_form_product(value(1)),
                                                 beneath[0].power, parts));
                beneath.erase(beneath.begin());
            }

            kernels_written(beneath, parts);

            if (lost())
            {
                return false;
            }

            _out = quotient_of(common, parts);

            return true;
        }

        // recombined
        //   _a with the fractions beside each other part that varies over one
        // denominator, where a divisor of theirs then cancels and they are
        // fewer: what two rules leave of one function may be 0, as 1 / (4 (4 x
        // - 1) (x + 1)) + 1 / (20 (x + 1)) - 1 / (5 (4 x - 1)) is. And its
        // logarithms with those of the same lines (logarithms_apart).
        expr_form
        recombined(
            const expr_form& _a
        )
        {
            std::vector<expr_form_product> keys;
            std::vector<expr_form>         fractions;
            expr_form                      sum;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form_product key(value(1));
                expr_form_product rest(value(1));
                std::size_t       j = 0;

                if (!fraction_parted(_a.products[i], key, rest))
                {
                    sum = plus(sum, of_product(_a.products[i]));

                    continue;
                }

                while ( (j < keys.size()) &&
                        (expr_form_order(keys[j], key, false) != 0) )
                {
                    ++j;
                }

                if (j == keys.size())
                {
                    keys.push_back(key);
                    fractions.push_back(expr_form());
                }

                fractions[j] = plus(fractions[j], of_product(rest));
            }

            for (std::size_t j = 0; j < keys.size(); ++j)
            {
                sum = plus(sum, times(one_fraction(fractions[j]),
                                      of_product(keys[j])));
            }

            return ( (lost()) ? _a : logarithms_apart(sum) );
        }

    protected:
        // logarithms_apart
        //   _a with a logarithm of a quadratic that an integral made as those
        // of its two lines, where _a is of fewer products so: log(x^2 - 1)
        // beside log(x - 1) and log(x + 1).
        expr_form
        logarithms_apart(
            const expr_form& _a
        )
        {
            expr_form best = _a;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const std::size_t at = factors[j].kernel;
                    expr_form         lines;
                    expr_form         made;

                    if ( (factors[j].power != value(1)) ||
                         (!logarithm_of_lines(at, lines)) )
                    {
                        continue;
                    }

                    for (std::size_t k = 0; k < best.products.size(); ++k)
                    {
                        expr_form_product rest = best.products[k];
                        const bool        has_ = (power_of(rest, at) ==
                                                      value(1));

                        if (has_)
                        {
                            drop_kernel(rest, at);
                        }

                        made = plus(made, (has_)
                                              ? times(of_product(rest), lines)
                                              : of_product(rest));
                    }

                    if ( (!lost()) &&
                         (made.products.size() < best.products.size()) )
                    {
                        best = made;
                    }
                }
            }

            return ( (lost()) ? _a : best );
        }

        // logarithm_of_lines
        //   whether the kernel _i is the logarithm an integral made of a
        // quadratic with two zeros that are no roots; and those of its lines,
        // added, to _out.
        bool
        logarithm_of_lines(
            std::size_t _i,
            expr_form&  _out
        )
        {
            const expr_form_kernel         of = kernel(_i);
            polynomial                     p;
            std::vector<expr_form_divisor> lines;

            if ( (of.kind != expr_form_kind::call)                 ||
                 (of.number != static_cast<dj_math_imax>(
                                   expr_form_function::made_log))  ||
                 (!polynomial_of(of.form, p)) || (p.size() != 3)   ||
                 (!factors_of(p, lines)) )
            {
                return false;
            }

            if ( (lines.size() == 1) && (lines[0].of.size() == 3) )
            {
                lines.clear();
                static_cast<void>(lines_of(p, lines));
            }

            for (std::size_t i = 0; i < lines.size(); ++i)
            {
                _out = plus(_out, scaled(
                    made_logarithm(form_of(lines[i].of)),
                    value(static_cast<dj_math_imax>(lines[i].times))));
            }

            return ( (lines.size() == 2) && (!lost()) );
        }

        // fraction_parted
        //   whether the product _a has a sum in the variable beneath, to a
        // whole power; and what of it is a rational function, to _rest, times
        // what else of it varies, to _key, of the coefficient 1.
        bool
        fraction_parted(
            const expr_form_product& _a,
            expr_form_product&       _key,
            expr_form_product&       _rest
        )
        {
            bool found = false;

            _rest.coefficient = _a.coefficient;

            if (_a.exponent)
            {
                ( (varies(*_a.exponent)) ? _key : _rest ).exponent =
                    _a.exponent;
            }

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                const expr_form_factor& factor = _a.factors[i];
                const expr_form_kernel  of     = kernel(factor.kernel);
                dj_math_imax            n      = 0;
                polynomial              p;
                const bool              whole  = factor.power.to(n);
                const bool              under_ =
                    ( (whole) && (n < 0) && (of.varies)  &&
                      (of.kind == expr_form_kind::sum)   &&
                      (polynomial_of(of.form, p)) );
                const bool              here   =
                    ( (!of.varies) || (under_) ||
                      ( (whole) && (factor.kernel == 0) ) );

                found = ( (found) || (under_) );
                ( (here) ? _rest : _key ).factors.push_back(factor);
            }

            return ( (found) && (!lost()) );
        }

        // one_fraction
        //   the rational function _a over one denominator, where one of its
        // divisors cancels and it is of fewer products so; _a itself where not.
        expr_form
        one_fraction(
            const expr_form& _a
        )
        {
            expr_form_fraction fraction;
            bool               less = false;

            if ( (_a.products.size() < 2) || (!fraction_of(_a, fraction)) ||
                 (fraction.under.size() < 2) )
            {
                return _a;
            }

            expr_form made;

            for (std::size_t i = 0; i < fraction.under.size(); ++i)
            {
                expr_form_divisor& under_ = fraction.under[i];

                while ( (!fraction.over.empty()) && (under_.times > 0) )
                {
                    polynomial       rest;
                    const polynomial quotient = divided(fraction.over,
                                                        under_.of, rest);

                    if ( (lost()) || (!rest.empty()) )
                    {
                        break;
                    }

                    fraction.over = quotient;
                    less          = true;
                    --under_.times;
                }
            }

            made = form_of(fraction.over);

            for (std::size_t i = 0; i < fraction.under.size(); ++i)
            {
                made = times(made, power(
                    form_of(fraction.under[i].of),
                    value(-static_cast<dj_math_imax>(
                              fraction.under[i].times))));
            }

            return ( ( (!lost()) && ( (less) || (made.empty()) ) &&
                       (made.products.size() < _a.products.size()) )
                         ? made
                         : _a );
        }

        // ---- writing ---------------------------------------------------

        // written_group
        //   struct: a part that varies, a product of the coefficient 1 with no
        // whole power of the variable; and the polynomial over it, its powers
        // and their coefficients.
        struct written_group
        {
            expr_form_product         key;
            std::vector<dj_math_imax> powers;
            std::vector<expr_form>    coefficients;

            written_group()
                : key(value(1)),
                  powers(),
                  coefficients()
            {}
        };

        // group_product
        //   the product _a into its group, a new one where none is.
        void
        group_product(
            const expr_form_product&    _a,
            std::vector<written_group>& _groups
        )
        {
            written_group made;
            expr_form     constant;
            dj_math_imax  n = 0;
            std::size_t   i = 0;
            std::size_t   j = 0;

            parted(_a, constant, made.key);

            if ( (power_of(made.key, 0).to(n)) && (n != 0) )
            {
                made.key.factors.erase(made.key.factors.begin());
            }

            while ( (i < _groups.size()) &&
                    (expr_form_order(_groups[i].key, made.key, false) != 0) )
            {
                ++i;
            }

            if (i == _groups.size())
            {
                _groups.push_back(made);
            }

            written_group& group = _groups[i];

            // the powers falling
            while ( (j < group.powers.size()) && (group.powers[j] > n) )
            {
                ++j;
            }

            if ( (j == group.powers.size()) || (group.powers[j] != n) )
            {
                group.powers.insert(group.powers.begin() +
                                        static_cast<std::ptrdiff_t>(j), n);
                group.coefficients.insert(group.coefficients.begin() +
                                              static_cast<std::ptrdiff_t>(j),
                                          expr_form());
            }

            group.coefficients[j] = plus(group.coefficients[j], constant);

            return;
        }

        // reduce_group
        //   each coefficient of _group with what its products have beneath
        // cancelled (reduced), and those then 0 left out.
        void
        reduce_group(
            written_group& _group
        )
        {
            for (std::size_t i = _group.powers.size(); i > 0; --i)
            {
                const std::ptrdiff_t at = static_cast<std::ptrdiff_t>(i) - 1;
                expr_form&           of = _group.coefficients[i - 1];

                of = reduced(of);

                if ( (of.empty()) && (_group.powers.size() > 1) )
                {
                    _group.powers.erase(_group.powers.begin() + at);
                    _group.coefficients.erase(_group.coefficients.begin() +
                                              at);
                }
            }

            return;
        }

        // gathered
        //   _a's products as they are written: those of one root of a sum, or
        // of one power of it, that together are a multiple of the sum, as one
        // power the greater, and those of a sign that are one of what it is the
        // sign of by its magnitude; and those of an odd power of a cosine by
        // its powers, where they are no more so than by the sine's. They are
        // not in the one form any more.
        std::vector<expr_form_product>
        gathered(
            const expr_form& _a
        )
        {
            std::vector<expr_form_product> left_ = _a.products;
            std::vector<expr_form_product> made;

            while (!left_.empty())
            {
                const expr_form_product first = left_[0];
                std::size_t             at    = m_kernels.size();
                bool                    power_ = false;

                // the sign, or else the root, the power or the cosine it has
                for (std::size_t j = 0; ( (at == m_kernels.size()) &&
                                          (j < 2 * first.factors.size()) );
                     ++j)
                {
                    const expr_form_factor& factor =
                        first.factors[j % first.factors.size()];
                    const expr_form_kernel& of     = kernel(factor.kernel);
                    const bool              one    = (factor.power ==
                                                      value(1));
                    dj_math_imax            n      = 0;
                    const bool              has    =
                        ( (j < first.factors.size())
                              ? ( (of.kind == expr_form_kind::sign) && (one) )
                              : ( ( (of.kind == expr_form_kind::sum) &&
                                    (!factor.power.to(n)) )  ||
                                  ( (is_other(of.kind)) && (one) ) ) );

                    at = ( ( (of.varies) && (has) ) ? factor.kernel : at );
                }

                if ( (at == m_kernels.size()) && (first.exponent) )
                {
                    std::vector<std::size_t> logs;

                    powers_in(first, logs);
                    power_ = !logs.empty();
                    at     = ( (power_) ? logs[0] : at );
                }

                if (at == m_kernels.size())
                {
                    made.push_back(first);
                    left_.erase(left_.begin());

                    continue;
                }

                // all that have it so, without it
                expr_form all;
                const value power = power_of(first, at);

                for (std::size_t i = 0; i < left_.size(); )
                {
                    const bool same =
                        ( (power_)
                              ? ( (left_[i].exponent) &&
                                  (expr_form_order(*left_[i].exponent,
                                                   *first.exponent) == 0) )
                              : (power_of(left_[i], at) == power) );

                    if (!same)
                    {
                        ++i;

                        continue;
                    }

                    expr_form_product rest = left_[i];

                    if (power_)
                    {
                        rest.exponent.reset();
                    }
                    else
                    {
                        drop_kernel(rest, at);
                    }

                    all = plus(all, of_product(rest));
                    left_.erase(left_.begin() +
                                static_cast<std::ptrdiff_t>(i));
                }

                if (is_other(kernel(at).kind))
                {
                    by_own_powers(all, at, made);

                    continue;
                }

                // each time it is a multiple of the sum; of a sign once, a
                // magnitude then, which is written of its power 2
                const bool sign = (kernel(at).kind == expr_form_kind::sign);
                value      more(0);
                expr_form  by;

                while ( ( (!sign) || (more == value(0)) ) &&
                        ( (kernel(at).form.products.size() == 1)
                              ? (exact_over_product(all, kernel(at).form, by))
                              : (exact_over(all, kernel(at).form, by)) ) )
                {
                    all  = by;
                    more = more + value(1);
                }

                for (std::size_t i = 0; i < all.products.size(); ++i)
                {
                    expr_form_product product = all.products[i];

                    if (power_)
                    {
                        product.exponent = argument(
                            plus(*first.exponent,
                                 scaled(of_kernel(at, value(1)), more)));
                    }
                    else
                    {
                        add_kernel(product, at, power + more);
                    }

                    made.push_back(product);
                }
            }

            return made;
        }

        static bool
        is_other(
            expr_form_kind _kind
        )
        {
            return ( (_kind == expr_form_kind::cosine) ||
                     (_kind == expr_form_kind::cosh) );
        }

        // powers_in
        //   the logarithms of sums that vary among the factors of e's argument
        // in the product _a, each to the first power: what is raised.
        void
        powers_in(
            const expr_form_product&  _a,
            std::vector<std::size_t>& _logs
        ) const
        {
            for (std::size_t i = 0; i < _a.exponent->products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.exponent->products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    const expr_form_kernel& of = kernel(factors[j].kernel);

                    if ( (of.kind == expr_form_kind::log) && (of.varies)  &&
                         (of.form.products.size() > 1)                    &&
                         (factors[j].power == value(1)) )
                    {
                        _logs.push_back(factors[j].kernel);
                    }
                }
            }

            return;
        }

        // add_kernel
        //   the product _a with the kernel _i to the power _q, of which it has
        // none, in the kernels' order and not in the one form.
        static void
        add_kernel(
            expr_form_product& _a,
            std::size_t        _i,
            const value&       _q
        )
        {
            const expr_form_factor factor = { _i, _q };
            std::size_t            j      = 0;

            while ( (j < _a.factors.size()) && (_a.factors[j].kernel < _i) )
            {
                ++j;
            }

            _a.factors.insert(_a.factors.begin() +
                                  static_cast<std::ptrdiff_t>(j), factor);

            return;
        }

        // exact_over
        //   whether _a is a multiple of the sum _b, a polynomial's or one
        // product's, and what that is, to _by.
        bool
        exact_over(
            const expr_form& _a,
            const expr_form& _b,
            expr_form&       _by
        )
        {
            polynomial a;
            polynomial b;
            polynomial rest;

            if ( (_a.empty()) || (_b.products.size() < 2) )
            {
                return false;
            }

            if ( (polynomial_of(_a, a)) && (polynomial_of(_b, b)) )
            {
                if (a.size() < b.size())
                {
                    return false;
                }

                _by = form_of(divided(a, b, rest));

                return ( (rest.empty()) && (!lost()) );
            }

            // a product: their first ones', over one another
            const std::size_t i = leading(_a);
            const std::size_t j = leading(_b);

            if (_a.products.size() != _b.products.size())
            {
                return false;
            }

            _by = over_product(of_product(_a.products[i]), _b.products[j]);

            return ( (!lost()) && (minus(_a, times(_by, _b)).empty()) );
        }

        // by_own_powers
        //   _a times the cosine _c, or the hyperbolic one, to _made: the even
        // powers of its sine in _a as they are, or 1 less its square, or that
        // less 1, for each square, where they are no more so.
        void
        by_own_powers(
            const expr_form&                _a,
            std::size_t                     _c,
            std::vector<expr_form_product>& _made
        )
        {
            const bool               flat = (kernel(_c).kind ==
                                             expr_form_kind::cosh);
            const expr_form          s    = kernel_of(
                (flat) ? expr_form_kind::sinh : expr_form_kind::sine,
                kernel(_c).form, 0);
            const std::size_t        at   = s.products[0].factors[0].kernel;
            const std::size_t        c    = _c;
            std::vector<expr_form_product> keys;
            std::vector<polynomial>        parts;
            std::vector<expr_form_product> plain;
            std::vector<expr_form_product> own;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                expr_form_product product = _a.products[i];
                dj_math_imax      n       = 0;
                std::size_t       j       = 0;

                plain.push_back(product);
                add_kernel(plain.back(), c, value(1));

                if ( (!power_of(product, at).to(n)) || (n < 0) ||
                     (n % 2 != 0) || (n > 32) )
                {
                    n = -1;
                }

                const expr_form by = number(product.coefficient);

                product.coefficient = value(1);

                if (n >= 0)
                {
                    drop_kernel(product, at);
                }

                n = ( (n < 0) ? 0 : n / 2 );

                while ( (j < keys.size()) &&
                        (expr_form_order(keys[j], product, false) != 0) )
                {
                    ++j;
                }

                if (j == keys.size())
                {
                    keys.push_back(product);
                    parts.push_back(polynomial());
                }

                parts[j] = sum_of(parts[j],
                                  monomial(by, static_cast<std::size_t>(n)),
                                  number(value(1)));
            }

            // each y^k of y = s^2 by 1 - z, or z - 1, of z = c^2
            for (std::size_t j = 0; j < keys.size(); ++j)
            {
                polynomial line(2);
                polynomial sum;
                polynomial power_ = monomial(number(value(1)), 0);

                line[0] = number(value( (flat) ? -1 : 1 ));
                line[1] = number(value( (flat) ? 1 : -1 ));

                for (std::size_t k = 0; k < parts[j].size(); ++k)
                {
                    sum    = sum_of(sum, power_, parts[j][k]);
                    power_ = product_of(power_, line);
                }

                for (std::size_t k = 0; k < sum.size(); ++k)
                {
                    value x(0);

                    if (sum[k].empty())
                    {
                        continue;
                    }

                    static_cast<void>(rational(sum[k], x));

                    expr_form_product product = keys[j];

                    product.coefficient = x;
                    add_kernel(product, c,
                               value((2 * static_cast<dj_math_imax>(k)) + 1));
                    own.push_back(product);
                }
            }

            const std::vector<expr_form_product>& best =
                ( (own.size() <= plain.size()) ? own : plain );

            _made.insert(_made.end(), best.begin(), best.end());

            return;
        }

        // opposite_of
        //   the term _a with a minus: before the first factor of a product or
        // of a quotient's numerator, -x / a and not -(x / a).
        static expr_term
        opposite_of(
            const expr_term& _a
        )
        {
            if (expr_is_application(_a))
            {
                const expr_op                 op       = expr_op_of(_a);
                const std::vector<expr_term>& operands = expr_operands_of(_a);

                if ( (operands.size() == 2) &&
                     ( (op.kind == expr_op_kind::mul) ||
                       (op.kind == expr_op_kind::div) ) )
                {
                    return expr_application(op, opposite_of(operands[0]),
                                            operands[1]);
                }
            }

            return expr_application(expr_op(expr_op_kind::neg), _a);
        }

        // written_part
        //   struct: a term of a sum, and whether it is taken from it.
        struct written_part
        {
            expr_term term;
            bool      below;
        };

        // write_monomials
        //   the polynomial _group's terms, each a term of its own on its side,
        // below 0 or not, its number on _numbers' side; or, where it is _alone
        // and its first is not below 0, all of them as one, in their order.
        void
        write_monomials(
            const written_group&    _group,
            bool                    _alone,
            std::vector<expr_term>* _sides,
            std::vector<expr_term>* _numbers
        )
        {
            const bool in_order = ( (_alone) &&
                                    (!is_below(_group.coefficients[0])) );
            expr_term  sum;

            for (std::size_t i = 0; i < _group.powers.size(); ++i)
            {
                std::vector<written_part> parts;

                monomial_parts(_group.coefficients[i], _group.powers[i],
                               parts);

                for (std::size_t j = 0; j < parts.size(); ++j)
                {
                    const expr_term& term  = parts[j].term;
                    const bool       below = parts[j].below;

                    if (!in_order)
                    {
                        ( (_group.powers[i] == 0)
                              ? _numbers
                              : _sides )[ (below) ? 1 : 0 ].push_back(term);

                        continue;
                    }

                    if (sum.empty())
                    {
                        sum = ( (below) ? opposite_of(term) : term );

                        continue;
                    }

                    sum = expr_application(
                        expr_op( (below) ? expr_op_kind::sub
                                         : expr_op_kind::add ),
                        sum, term);
                }
            }

            if (!sum.empty())
            {
                _sides[0].push_back(sum);
            }

            return;
        }

        // monomial_parts
        //   _size times the variable to the power _n as terms, to _parts: one,
        // a power of a sum in _size as that; or of the power 0 each product of
        // _size, those above 0 first.
        void
        monomial_parts(
            const expr_form&           _size,
            dj_math_imax               _n,
            std::vector<written_part>& _parts
        )
        {
            expr_form_product power(value(1));
            expr_form_product common(value(1));
            bool              opposite = false;
            expr_term         sum;

            if (_n != 0)
            {
                const expr_form_factor factor = { 0, value(_n) };

                power.factors.push_back(factor);
            }

            // its number and its common part out, a power of a sum
            if (_size.products.size() > 2)
            {
                sum = power_of_sum(apart(_size, true, common), opposite);
            }

            if (!sum.empty())
            {
                const bool below = (common.coefficient < value(0));

                common.coefficient = ( (below) ? -common.coefficient
                                               : common.coefficient );

                const written_part made = {
                    weighted_part(of_product(common), power, sum),
                    (below != opposite)
                };

                _parts.push_back(made);

                return;
            }

            // each product by itself
            for (int side = 0; ( (_n == 0) && (side < 2) ); ++side)
            {
                for (std::size_t i = 0; i < _size.products.size(); ++i)
                {
                    expr_form_product product = _size.products[i];
                    const bool        below   =
                        (product.coefficient < value(0));

                    if (below != (side == 1))
                    {
                        continue;
                    }

                    product.coefficient = ( (below) ? -product.coefficient
                                                    : product.coefficient );

                    const written_part made = {
                        weighted_part(of_product(product), power,
                                      expr_term()),
                        below
                    };

                    _parts.push_back(made);
                }
            }

            if (_n != 0)
            {
                const bool         below = is_below(_size);
                const written_part made  = {
                    weighted_part(scaled(_size, value( (below) ? -1 : 1 )),
                                  power, expr_term()),
                    below
                };

                _parts.push_back(made);
            }

            return;
        }

        // write_group
        //   _group on its side: what its polynomial's terms have in common, the
        // rest of it, and its part that varies.
        void
        write_group(
            written_group&          _group,
            std::vector<expr_term>* _sides
        )
        {
            expr_form whole;

            for (std::size_t i = 0; i < _group.powers.size(); ++i)
            {
                whole = plus(whole,
                             times(_group.coefficients[i],
                                   of_kernel_power(0, _group.powers[i])));
            }

            // 0, its coefficients gathered
            if (whole.empty())
            {
                return;
            }

            // one product, or a sum: its common part, and the rest
            expr_form_product common(value(1));
            expr_form         rest   = apart(whole, true, common);
            bool              below  = (common.coefficient < value(0));
            expr_term         by;

            if (!is_one(rest))
            {
                std::vector<written_group> parts;

                for (std::size_t i = 0; i < rest.products.size(); ++i)
                {
                    group_product(rest.products[i], parts);
                }

                // 0 after all, its common part out; or the steps spent
                if (parts.empty())
                {
                    return;
                }

                bool opposite = false;

                by    = power_of_sum(rest, opposite);
                below = (below != opposite);

                // the first of it, its greatest power, above 0
                if ( (by.empty()) && (is_below(parts[0].coefficients[0])) )
                {
                    rest  = scaled(rest, value(-1));
                    below = !below;
                }

                by = ( (by.empty()) ? written(rest) : by );
            }

            common.coefficient = ( (common.coefficient < value(0))
                                       ? -common.coefficient
                                       : common.coefficient );
            _sides[ (below) ? 1 : 0 ].push_back(
                weighted_part(of_product(common), _group.key, by));

            return;
        }

        // power_of_sum
        //   the sum _a, or with _below then its opposite, as the power of
        // another it is (base_of_power), that one's first part above 0; no term
        // where it is none.
        expr_term
        power_of_sum(
            const expr_form& _a,
            bool&            _below
        )
        {
            expr_form          base;
            const dj_math_imax n = base_of_power(_a, base, _below);

            if (n < 2)
            {
                _below = false;

                return expr_term();
            }

            if (is_below(base))
            {
                base   = scaled(base, value(-1));
                _below = ( (n % 2 == 0) ? _below : !_below );
            }

            return power_term(written(base), value(n));
        }

        // exact_over_product
        //   whether each product of _a has the kernels of _b, one product, to
        // their powers there or more, of those above 0; and _a over _b, to _by.
        bool
        exact_over_product(
            const expr_form& _a,
            const expr_form& _b,
            expr_form&       _by
        )
        {
            const std::vector<expr_form_factor>& factors =
                _b.products[0].factors;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    if ( (factors[j].power < value(0)) ||
                         (power_of(_a.products[i], factors[j].kernel) <
                              factors[j].power) )
                    {
                        return false;
                    }
                }
            }

            _by = over_product(_a, _b.products[0]);

            return ( (!_a.empty()) && (!factors.empty()) && (!lost()) );
        }

        // weighted_part
        //   _constant, which does not vary but for the variable's powers, times
        // _by, a term or none, times the part _key: the numbers first, and what
        // is to a power below 0 beneath.
        expr_term
        weighted_part(
            const expr_form&         _constant,
            const expr_form_product& _key,
            const expr_term&         _by
        )
        {
            std::vector<expr_term> parts[2];
            expr_form_product      first(value(1));
            expr_form_product      key = _key;
            dj_rational            q   = { 1, 1 };

            // a sum of numbers is one part of it
            if (_constant.products.size() == 1)
            {
                first = _constant.products[0];
            }
            else if (!is_one(_constant))
            {
                parts[0].push_back(term_of(_constant));
            }

            static_cast<void>(first.coefficient.to(q));

            // a prime's root over the prime: 1 over what is left of it
            for (std::size_t i = 0; i < first.factors.size(); ++i)
            {
                const expr_form_kernel& of = kernel(first.factors[i].kernel);

                if ( (of.kind == expr_form_kind::prime) &&
                     (q.den % of.number == 0) )
                {
                    q.den                  /= of.number;
                    first.factors[i].power  = first.factors[i].power -
                                              value(1);
                }
            }

            // the variable's own power with the part's
            const value power = power_of(first, 0) + power_of(key, 0);

            drop_variable(first);
            drop_variable(key);

            if ( (first.exponent) && (!key.exponent) )
            {
                key.exponent = first.exponent;
            }
            else if (first.exponent)
            {
                key.exponent = argument(
                    plus(*first.exponent, *key.exponent));
            }

            factor_terms(first.factors, parts);

            const expr_term more = powers_written(key, power, parts);

            if (!_by.empty())
            {
                parts[0].push_back(_by);
            }

            if (!more.empty())
            {
                parts[0].push_back(more);
            }

            kernels_written(key.factors, parts);

            return quotient_of(q, parts);
        }

        // quotient_of
        //   the number _q, not below 0, times _parts[0], each, over _parts[1].
        static expr_term
        quotient_of(
            const dj_rational&            _q,
            const std::vector<expr_term>* _parts
        )
        {
            expr_term sides[2];

            for (int side = 0; side < 2; ++side)
            {
                const dj_math_imax of = ( (side == 0) ? _q.num : _q.den );

                if (of != 1)
                {
                    sides[side] = expr_number(value(of));
                }

                for (std::size_t i = 0; i < _parts[side].size(); ++i)
                {
                    sides[side] =
                        ( (sides[side].empty())
                              ? _parts[side][i]
                              : expr_application(expr_op(expr_op_kind::mul),
                                                 sides[side],
                                                 _parts[side][i]) );
                }
            }

            sides[0] = ( (sides[0].empty()) ? expr_number(value(1))
                                            : sides[0] );

            return ( (sides[1].empty())
                         ? sides[0]
                         : expr_application(expr_op(expr_op_kind::div),
                                            sides[0], sides[1]) );
        }

        // drop_variable
        //   _a without the variable's power.
        static void
        drop_variable(
            expr_form_product& _a
        )
        {
            if ( (!_a.factors.empty()) && (_a.factors[0].kernel == 0) )
            {
                _a.factors.erase(_a.factors.begin());
            }

            return;
        }

        // powers_written
        //   the variable to the power _power, with the powers e's argument in
        // _key holds, a ^ b of a part of it b log(a), to _parts; and what is
        // left of e, or none.
        expr_term
        powers_written(
            const expr_form_product& _key,
            const value&             _power,
            std::vector<expr_term>*  _parts
        )
        {
            dj_math_imax             n = 0;
            std::vector<std::size_t> bases(1, 0);
            std::vector<expr_form>   powers(1, number(_power));
            expr_form                rest;
            // a real cube root of the variable goes into no power of it
            const std::size_t        first =
                ( ( (has(m_cubed, 0)) && (!kernel(0).positive) &&
                    (!_power.to(n)) ) ? 1 : 0 );

            for (std::size_t i = 0;
                 ( (_key.exponent) && (i < _key.exponent->products.size()) );
                 ++i)
            {
                expr_form_product product = _key.exponent->products[i];
                std::size_t       at      = 0;

                // its first logarithm, to the first power
                while ( (at < product.factors.size()) &&
                        ( (kernel(product.factors[at].kernel).kind !=
                               expr_form_kind::log) ||
                          (product.factors[at].power != value(1)) ) )
                {
                    ++at;
                }

                if (at == product.factors.size())
                {
                    rest = plus(rest, of_product(product));

                    continue;
                }

                const std::size_t base = base_of(product.factors[at].kernel);
                std::size_t       j    = first;

                product.factors.erase(product.factors.begin() +
                                      static_cast<std::ptrdiff_t>(at));

                while ( (j < bases.size()) && (bases[j] != base) )
                {
                    ++j;
                }

                if (j == bases.size())
                {
                    bases.push_back(base);
                    powers.push_back(expr_form());
                }

                powers[j] = plus(powers[j], of_product(product));
            }

            for (std::size_t j = 0; j < bases.size(); ++j)
            {
                bool below = true;

                // each part of it below 0
                for (std::size_t i = 0; i < powers[j].products.size(); ++i)
                {
                    below = ( (below) && (powers[j].products[i].coefficient <
                                              value(0)) );
                }

                if (powers[j].empty())
                {
                    continue;
                }

                powers[j] = scaled(powers[j], value( (below) ? -1 : 1 ));

                value           q(0);
                const expr_term base =
                    ( (bases[j] == 0) ? kernel(0).term
                                      : written(kernel(bases[j]).form) );

                if (rational(powers[j], q))
                {
                    power_written(base, q, ( (j == 0) && (by_cube(0, q)) ),
                                  below, _parts);
                }
                else
                {
                    _parts[ (below) ? 1 : 0 ].push_back(
                        expr_application(expr_op(expr_op_kind::pow), base,
                                         written(powers[j])));
                }
            }

            return ( (rest.empty())
                         ? expr_term()
                         : ( (is_one(rest))
                                 ? expr_constant("e")
                                 : expr_call("exp",
                                             std::vector<expr_term>(
                                                 1, written(rest))) ) );
        }

        // base_of
        //   the kernel _log, a logarithm, or 0 for the variable's.
        std::size_t
        base_of(
            std::size_t _log
        ) const
        {
            const expr_form& form = kernel(_log).form;

            return ( ( (form.products.size() == 1)                 &&
                       (form.products[0].coefficient == value(1))  &&
                       (!form.products[0].exponent)                &&
                       (form.products[0].factors.size() == 1)      &&
                       (form.products[0].factors[0].kernel == 0)   &&
                       (form.products[0].factors[0].power == value(1)) )
                         ? 0
                         : _log );
        }

        // by_cube
        //   whether _kernel to the power _q has thirds that cbrt writes: where
        // the integrand takes its real cube root; or has cbrt, and takes no
        // principal cube root this may be of a number below 0.
        bool
        by_cube(
            std::size_t  _kernel,
            const value& _q
        )
        {
            const bool  above = kernel(_kernel).positive;
            dj_rational q     = { 0, 1 };

            if ( (!m_cubes) || (!_q.to(q)) || (q.den % 3 != 0) ||
                 (q.den % 9 == 0) || ( (above) && (q.den != 3) ) )
            {
                return false;
            }

            if ( (above) || (has(m_cubed, _kernel)) )
            {
                return true;
            }

            // one the rules made: whose it is, is not known
            if ( (!m_rooted.empty()) && (!has(m_rooted, _kernel)) )
            {
                static_cast<void>(lose());
            }

            return (m_rooted.empty());
        }

        // power_written
        //   _x to the power _q above 0 to _parts, above or, with _below,
        // beneath; with _cube its thirds by cbrt, the rest a power, so that
        // x ^ (5/6) is cbrt(x) * sqrt(x) and x ^ (1/6) sqrt(x) / cbrt(x).
        void
        power_written(
            const expr_term&        _x,
            const value&            _q,
            bool                    _cube,
            bool                    _below,
            std::vector<expr_term>* _parts
        ) const
        {
            dj_rational q      = { 0, 1 };
            value       rest   = _q;
            int         thirds = 0;

            // the thirds that leave a power with none
            while ( (_cube) && (thirds < 2) && (rest.to(q)) &&
                    (q.den % 3 == 0) )
            {
                ++thirds;
                rest = _q - value::ratio(thirds, 3);
            }

            // less one third, and not two and a power beneath
            if ( (thirds == 2) && (rest < value(0)) )
            {
                thirds = -1;
                rest   = rest + value(1);
            }

            const int side  = ( (_below) ? 1 : 0 );
            const int other = 1 - side;

            if (rest != value(0))
            {
                const bool under = (rest < value(0));

                _parts[ (under) ? other : side ].push_back(
                    power_term(_x, ( (under) ? -rest : rest )));
            }

            if (thirds != 0)
            {
                _parts[ (thirds < 0) ? other : side ].push_back(power_term(
                    expr_call("cbrt", std::vector<expr_term>(1, _x)),
                    value( (thirds < 0) ? -thirds : thirds )));
            }

            return;
        }

        // kernels_written
        //   the factors _factors, which vary, to _parts: a sine over its cosine
        // a tangent, and a hyperbolic one likewise.
        void
        kernels_written(
            std::vector<expr_form_factor> _factors,
            std::vector<expr_term>*       _parts
        )
        {
            for (std::size_t i = 0; i < _factors.size(); ++i)
            {
                const expr_form_kernel& of  = kernel(_factors[i].kernel);
                const bool             flat =
                    (of.kind == expr_form_kind::sinh);
                dj_math_imax           up   = 0;

                // the cosine beneath
                for (std::size_t j = 0;
                     ( ( (flat) || (of.kind == expr_form_kind::sine) )  &&
                       (_factors[i].power.to(up))                       &&
                       (up > 0) && (j < _factors.size()) ); ++j)
                {
                    const expr_form_kernel& other =
                        kernel(_factors[j].kernel);
                    dj_math_imax            down  = 0;

                    if ( (other.kind != ( (flat) ? expr_form_kind::cosh
                                                 : expr_form_kind::cosine ))  ||
                         (expr_form_order(other.form, of.form) != 0)          ||
                         (!_factors[j].power.to(down))                        ||
                         (down >= 0) )
                    {
                        continue;
                    }

                    const dj_math_imax both = ( (up < -down) ? up : -down );

                    _parts[0].push_back(power_term(
                        expr_call( (flat) ? "tanh" : "tan",
                                   std::vector<expr_term>(
                                       1, written(of.form))),
                        value(both)));
                    _factors[i].power = value(up - both);
                    _factors[j].power = value(down + both);

                    break;
                }
            }

            for (std::size_t i = 0; i < _factors.size(); ++i)
            {
                const value power = _factors[i].power;
                const bool  below = (power < value(0));
                const bool  cube  = by_cube(_factors[i].kernel, power);
                const bool  size  = is_magnitude(_factors[i]);

                if (power == value(0))
                {
                    continue;
                }

                power_written(kernel_written(_factors[i]),
                              ( (below) ? -power
                                        : ( (size) ? value(1) : power ) ),
                              cube, below, _parts);
            }

            return;
        }

        // is_magnitude
        //   whether _a is a sign to the power 2, as gathered leaves one beside
        // what it is the sign of: the magnitude of that.
        bool
        is_magnitude(
            const expr_form_factor& _a
        ) const
        {
            return ( (kernel(_a.kernel).kind == expr_form_kind::sign) &&
                     (_a.power == value(2)) );
        }

        // kernel_written
        //   the kernel of _a, which varies, as a term; a sign squared by
        // gathered the magnitude of what it is the sign of.
        expr_term
        kernel_written(
            const expr_form_factor& _a
        )
        {
            const expr_form_kernel& of  = kernel(_a.kernel);
            const char*            name = "";

            // by kind
            switch (of.kind)
            {
                case expr_form_kind::sum:
                    return written(of.form);
                case expr_form_kind::log:
                    name = "log";
                    break;
                case expr_form_kind::sine:
                    name = "sin";
                    break;
                case expr_form_kind::cosine:
                    name = "cos";
                    break;
                case expr_form_kind::atan:
                    name = "atan";
                    break;
                case expr_form_kind::sinh:
                    name = "sinh";
                    break;
                case expr_form_kind::cosh:
                    name = "cosh";
                    break;
                case expr_form_kind::sign:
                    name = ( (is_magnitude(_a)) ? "abs" : "sign" );
                    break;
                default:
                    name = function_name(of.number);
                    break;
            }

            expr_term argument = argument_written(
                of.form, ( (of.kind == expr_form_kind::call) ||
                           (of.kind == expr_form_kind::atan) ));

            // a logarithm an integral made, of a real number of either sign
            if ( (of.kind == expr_form_kind::call)                 &&
                 (of.number == static_cast<dj_math_imax>(
                                   expr_form_function::made_log))  &&
                 (is_absolute(of.form)) )
            {
                argument = expr_call("abs",
                                     std::vector<expr_term>(1, argument));
            }

            return expr_call(name, std::vector<expr_term>(1, argument));
        }

        // argument_written
        //   a function's argument _a, and where _apart its numbers that are no
        // rational ones, or no whole ones, apart from the sum they multiply.
        expr_term
        argument_written(
            const expr_form& _a,
            bool             _apart
        )
        {
            expr_form_product common(value(1));

            if ( (!_apart) || (_a.products.size() < 2) )
            {
                return written(_a);
            }

            const expr_form rest = apart(_a, true, common);

            if ( (lost()) || (common.coefficient < value(0)) ||
                 (varies(of_product(common))) )
            {
                found_again();

                return written(_a);
            }

            return ( (is_one(of_product(common)))
                         ? written(_a)
                         : weighted_part(of_product(common),
                                         expr_form_product(value(1)),
                                         written(rest)) );
        }

        // is_absolute
        //   whether the logarithm of _a an integral makes is of its magnitude:
        // by the option; or of a real number not known above 0, and of which
        // the integrand has no logarithm.
        bool
        is_absolute(
            const expr_form& _a
        )
        {
            if ( (m_options.logarithm != expr_logarithm::declared) ||
                 (!is_real(_a)) || (above(_a)) || (is_all_above(_a)) )
            {
                return (m_options.logarithm == expr_logarithm::magnitude);
            }

            for (std::size_t i = 0; i < m_kernels.size(); ++i)
            {
                if ( (m_kernels[i].kind == expr_form_kind::log) &&
                     (expr_form_order(m_kernels[i].form, _a) == 0) )
                {
                    return false;
                }
            }

            return true;
        }

        // is_all_above
        //   whether _a, of a real variable, is a quadratic that is above 0 at
        // each number: of numbers alone, by its first and its discriminant.
        bool
        is_all_above(
            const expr_form& _a
        )
        {
            polynomial p;

            if ( (!polynomial_of(_a, p)) || (p.size() != 3) )
            {
                return false;
            }

            const expr_form ends = scaled(times(p[0], p[2]), value(4));
            const expr_form gap  = minus(ends, times(p[1], p[1]));

            if (lost())
            {
                found_again();

                return false;
            }

            return ( (!open(gap))               &&
                     (!open(p[2]))              &&
                     (sign_of_number(gap) > 0)  &&
                     (sign_of_number(p[2]) > 0) );
        }

        // ---- a form at numbers -----------------------------------------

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
    };

    // 1.2
    // expr_quotient_writer
    //   class: the forms and their writer alone, which know no antiderivative.
    class expr_quotient_writer
        : public expr_form_writer
    {
    public:
        expr_quotient_writer(
            const std::string&       _variable,
            const expr_declarations& _declared
        )
            : expr_form_writer(expr_antiderivative_options(), _variable,
                               _declared)
        {}

        // integral, by_part, quotient_rule
        //   none.
        bool
        integral(
            const expr_form&,
            expr_form&
        ) D_OVERRIDE
        {
            return false;
        }

        bool
        by_part(
            const expr_form&,
            const expr_form&,
            expr_form&,
            bool
        ) D_OVERRIDE
        {
            return false;
        }

        bool
        quotient_rule(
            const expr_form&,
            expr_form&
        ) D_OVERRIDE
        {
            return false;
        }
    };

    // 1.3
    // expr_one_quotient
    //   function: _term as one quotient, what is above it multiplied out; or
    // _term itself, where the forms do not read it, where it has nothing
    // beneath, or where that would take more steps than an antiderivative may.
    D_MATH_EXPR_FN expr_term
    expr_one_quotient(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_declarations& _declared
    )
    {
        expr_quotient_writer forms(_variable, _declared);
        expr_form            read;
        expr_term            made;

        return ( ( (forms.understood(_term, read)) &&
                   (forms.one_quotient(read, made)) )
                     ? made
                     : _term );
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_WRITER 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WRITER_HPP
