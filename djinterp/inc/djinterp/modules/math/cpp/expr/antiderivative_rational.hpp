/*******************************************************************************
* djinterp [math]                                    antiderivative_rational.hpp
*
* Rational functions in the forms of an antiderivative
* (antiderivative_form.hpp): one as a polynomial over a product, that product's
* factors, the parts over each, and the antiderivative of each part.
*   THE FACTORS of a polynomial of rational numbers are found: its rational
* zeros; quadratics of whole numbers, guessed from its zeros computed in long
* double and proved by division; how often each divides it; and of what is left
* a cubic x^3 + b by a cube root, and a quartic by its resolvent, or as a
* quadratic in x^2, by square roots. Real zeros of a quadratic are square roots
* too, where it divides once: of one that does more often the fraction needs
* none, and its logarithms alone have them. A polynomial with other numbers
* among its coefficients is its own factor where its degree is 1 or 2, as a x^2
* + b x + c is, or its two lines, where they have no root, as x^2 - a^2 has; and
* one of a higher degree that is of numbers in x / s, x^3 + a^3 in x / a, has
* that one's.
*   THE PARTS are those of the partial fractions, over each power of each
* factor, found by remainders in the field of the forms that do not vary, one
* other factor after another, and what they hold in common cancelled (reduced),
* so that of 1 / ((x + a) (x + b)) they are over a - b. Each has its
* antiderivative: of one over a line a logarithm or a power, of one over a
* quadratic a logarithm, an arctangent and a fraction (inverse_quadratic).
*   STEPS. Step 28 (4d) made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: antiderivative_rule.hpp's rules are of this class.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What a rule took not to
* be 0 it keeps (taken), and antiderivative_case.hpp does with it as
* expr_antiderivative_options ask.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_rational.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACTORS OF WHOLE NUMBERS
    ------------------------
    1.  Polynomials of exact numbers
         1.  expr_polynomial_divided
             expr_polynomial_slope
             expr_polynomial_exact
             expr_polynomial_primitive
             expr_polynomial_common
         2.  expr_polynomial_factor
             expr_polynomial_zeros
             expr_polynomial_quadratic
         3.  expr_polynomial_factors
2.  RATIONAL FUNCTIONS
    ------------------
    1.  expr_rational_calculus
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RATIONAL_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RATIONAL_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::floor, std::fabs
#include <complex>  // std::complex
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./antiderivative_form.hpp"      // expr_calculus
#include "./antiderivative_options.hpp"   // expr_antiderivative_options
#include "./domain.hpp"                   // expr_declarations
#include "./series_exact.hpp"             // expr_polynomial, ...


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  FACTORS OF WHOLE NUMBERS
//==============================================================================

// 1.1    Polynomials of exact numbers
//------------------------------------------------------------------------------
    // 1.1.1
    // expr_polynomial_divided
    //   function: _a over _b, not 0: the quotient, and what is left to _rest.
    inline expr_polynomial
    expr_polynomial_divided(
        const expr_polynomial& _a,
        const expr_polynomial& _b,
        expr_polynomial&       _rest
    )
    {
        expr_polynomial quotient;

        _rest = expr_polynomial_trimmed(_a);

        if (_rest.size() >= _b.size())
        {
            quotient.assign(_rest.size() - _b.size() + 1, value(0));
        }

        while (_rest.size() >= _b.size())
        {
            const std::size_t at   = _rest.size() - _b.size();
            const value       part = _rest.back() / _b.back();

            quotient[at] = part;

            for (std::size_t i = 0; i + 1 < _b.size(); ++i)
            {
                _rest[at + i] = _rest[at + i] - (_b[i] * part);
            }

            _rest.pop_back();
            _rest = expr_polynomial_trimmed(_rest);
        }

        return quotient;
    }

    // expr_polynomial_slope
    //   function: the derivative of _a.
    inline expr_polynomial
    expr_polynomial_slope(
        const expr_polynomial& _a
    )
    {
        expr_polynomial slope;

        for (std::size_t i = 1; i < _a.size(); ++i)
        {
            slope.push_back(_a[i] * value(static_cast<dj_math_imax>(i)));
        }

        return slope;
    }

    // expr_polynomial_exact
    //   function: whether every coefficient of _a is exact.
    inline bool
    expr_polynomial_exact(
        const expr_polynomial& _a
    )
    {
        bool exact = true;

        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            exact = ( (exact) && (_a[i].is_exact()) );
        }

        return exact;
    }

    // expr_polynomial_primitive
    //   function: _a over the number that leaves its coefficients whole
    // numbers of no common factor, the last above 0; _a itself where a word
    // holds no such ones.
    inline expr_polynomial
    expr_polynomial_primitive(
        const expr_polynomial& _a
    )
    {
        std::vector<dj_math_imax> whole;
        expr_polynomial           made;
        dj_math_imax              common = 0;

        if ( (_a.empty()) || (!expr_polynomial_whole(_a, whole)) )
        {
            return _a;
        }

        for (std::size_t i = 0; i < whole.size(); ++i)
        {
            common = expr_gcd(common, (whole[i] < 0) ? -whole[i] : whole[i]);
        }

        common = ( (whole.back() < 0) ? -common : common );

        for (std::size_t i = 0; i < whole.size(); ++i)
        {
            made.push_back(value(whole[i] / common));
        }

        return made;
    }

    // expr_polynomial_common
    //   function: the greatest common divisor of _a and _b, neither 0, by
    // Euclid's algorithm; 1 where a coefficient passes the exact numbers.
    inline expr_polynomial
    expr_polynomial_common(
        expr_polynomial _a,
        expr_polynomial _b
    )
    {
        while (!_b.empty())
        {
            expr_polynomial rest;

            static_cast<void>(expr_polynomial_divided(_a, _b, rest));

            if (!expr_polynomial_exact(rest))
            {
                return expr_polynomial(1, value(1));
            }

            _a = _b;
            _b = expr_polynomial_primitive(rest);
        }

        return expr_polynomial_primitive(_a);
    }

    // 1.1.2
    // expr_polynomial_factor
    //   struct: a factor of a polynomial, its coefficients whole numbers, and
    // how often it divides it.
    struct expr_polynomial_factor
    {
        expr_polynomial of;
        std::size_t     times;
    };

    // expr_polynomial_zeros
    //   function: the complex zeros of _p, whole numbers its coefficients, by
    // Durand and Kerner's iteration in long double: as near as that is, for
    // what is then proved exactly.
    inline std::vector<std::complex<long double> >
    expr_polynomial_zeros(
        const std::vector<dj_math_imax>& _p
    )
    {
        typedef std::complex<long double> number;

        const std::size_t   n    = _p.size() - 1;
        const long double   last = static_cast<long double>(_p[n]);
        long double         size = 0.0L;
        std::vector<number> z;
        number              at(1.0L, 0.0L);

        // a bound of them all
        for (std::size_t i = 0; i < n; ++i)
        {
            const long double x =
                std::fabs(static_cast<long double>(_p[i]) / last);

            size = ( (x > size) ? x : size );
        }

        size = 1.0L + size;
        size = ( (size > 4.0L) ? 4.0L : size );

        for (std::size_t i = 0; i < n; ++i)
        {
            at = at * number(0.4L, 0.9L);
            z.push_back(at * size);
        }

        for (int round = 0; round < 500; ++round)
        {
            long double moved = 0.0L;

            for (std::size_t i = 0; i < n; ++i)
            {
                number up(0.0L, 0.0L);
                number down(1.0L, 0.0L);

                for (std::size_t j = n + 1; j > 0; --j)
                {
                    up = (up * z[i]) +
                         (static_cast<long double>(_p[j - 1]) / last);
                }

                for (std::size_t j = 0; j < n; ++j)
                {
                    down = ( (j == i) ? down : down * (z[i] - z[j]) );
                }

                const number step = up / down;

                z[i]  = z[i] - step;
                moved = ( (std::abs(step) > moved) ? std::abs(step)
                                                   : moved );
            }

            if (!(moved > 1.0e-17L))
            {
                break;
            }
        }

        return z;
    }

    // expr_polynomial_quadratic
    //   function: whether a quadratic of whole numbers divides _p, of whole
    // numbers and no rational zero; and it, to _out: a pair of its zeros whose
    // sum and product are near rational numbers a divisor of its last
    // coefficient is beneath, proved by division.
    inline bool
    expr_polynomial_quadratic(
        const expr_polynomial& _p,
        expr_polynomial&       _out
    )
    {
        typedef std::complex<long double> number;

        std::vector<dj_math_imax> whole;

        if (!expr_polynomial_whole(_p, whole))
        {
            return false;
        }

        const std::vector<number> z    = expr_polynomial_zeros(whole);
        const long double         last =
            static_cast<long double>(whole.back());

        for (std::size_t i = 0; i < z.size(); ++i)
        {
            for (std::size_t j = i + 1; j < z.size(); ++j)
            {
                const number      sum     = -(z[i] + z[j]) * last;
                const number      product = z[i] * z[j] * last;
                const long double b       = std::floor(sum.real() + 0.5L);
                const long double c       = std::floor(product.real() + 0.5L);
                const long double near_   = 1.0e-6L;

                if ( (std::abs(sum - b) > near_)      ||
                     (std::abs(product - c) > near_)  ||
                     (std::fabs(b) > 1.0e12L)         ||
                     (std::fabs(c) > 1.0e12L) )
                {
                    continue;
                }

                expr_polynomial by;
                expr_polynomial rest;

                by.push_back(value(static_cast<dj_math_imax>(c)));
                by.push_back(value(static_cast<dj_math_imax>(b)));
                by.push_back(value(whole.back()));
                by = expr_polynomial_primitive(by);
                static_cast<void>(expr_polynomial_divided(_p, by, rest));

                if (rest.empty())
                {
                    _out = by;

                    return true;
                }
            }
        }

        return false;
    }

    // 1.1.3
    // expr_polynomial_factors
    //   function: the factors of _p, not a number, over the whole numbers, as
    // far as rational zeros and quadratics take it apart, to _out; what is
    // left, of a degree of 3 or more, is one of them. False where a coefficient
    // passes the exact numbers.
    inline bool
    expr_polynomial_factors(
        const expr_polynomial&               _p,
        std::vector<expr_polynomial_factor>& _out
    )
    {
        expr_polynomial left = expr_polynomial_primitive(_p);
        expr_polynomial rest;
        value           root(0);

        if (!expr_polynomial_exact(left))
        {
            return false;
        }

        // the rational zeros
        while ( (left.size() > 1) && (expr_polynomial_root(left, root)) )
        {
            expr_polynomial by(2, value(1));

            by[0] = -root;
            by    = expr_polynomial_primitive(by);
            left  = expr_polynomial_divided(left, by, rest);

            if (!expr_polynomial_exact(left))
            {
                return false;
            }

            std::size_t i = 0;

            while ( (i < _out.size()) && (_out[i].of != by) )
            {
                ++i;
            }

            if (i == _out.size())
            {
                const expr_polynomial_factor made = { by, 0 };

                _out.push_back(made);
            }

            ++_out[i].times;
        }

        // each of the others once, then as often as it divides
        expr_polynomial once = left;

        if (left.size() > 3)
        {
            const expr_polynomial common =
                expr_polynomial_common(left, expr_polynomial_slope(left));

            once = expr_polynomial_primitive(
                expr_polynomial_divided(left, common, rest));
        }

        while (once.size() > 1)
        {
            expr_polynomial_factor made = { once, 0 };

            if (once.size() > 4)
            {
                static_cast<void>(expr_polynomial_quadratic(once, made.of));
            }

            once = expr_polynomial_primitive(
                expr_polynomial_divided(once, made.of, rest));

            for (;;)
            {
                const expr_polynomial next =
                    expr_polynomial_divided(left, made.of, rest);

                if ( (!rest.empty()) || (left.size() < made.of.size()) )
                {
                    break;
                }

                left = next;
                ++made.times;
            }

            if ( (made.times == 0) || (!expr_polynomial_exact(left)) )
            {
                return false;
            }

            _out.push_back(made);
        }

        return true;
    }


//==============================================================================
// 2.  RATIONAL FUNCTIONS
//==============================================================================

    // 2.1
    // expr_rational_calculus
    //   class: the calculus of an integrand's forms with that of the rational
    // functions among them.
    class expr_rational_calculus
        : public expr_calculus
    {
    public:
        expr_rational_calculus(
            const expr_antiderivative_options& _options,
            const std::string&                 _variable,
            const expr_declarations&           _declared
        )
            : expr_calculus(_options, _variable, _declared),
              m_assumed()
        {}

        // is_rational
        //   whether the product _a is a rational function of the variable:
        // whole powers of it, and polynomials in it beneath.
        bool
        is_rational(
            const expr_form_product& _a
        )
        {
            if ( (_a.exponent) && (varies(*_a.exponent)) )
            {
                return false;
            }

            for (std::size_t i = 0; i < _a.factors.size(); ++i)
            {
                const expr_form_kernel& of = kernel(_a.factors[i].kernel);
                dj_math_imax            n  = 0;
                polynomial              p;

                if ( (of.varies) &&
                     ( (!_a.factors[i].power.to(n))  ||
                       ( (_a.factors[i].kernel != 0) &&
                         ( (of.kind != expr_form_kind::sum) ||
                           (!polynomial_of(of.form, p)) ) ) ) )
                {
                    return false;
                }
            }

            return true;
        }

        // taken
        //   whether _a, which does not vary, is not the number 0: where it may
        // be 0 it is taken not to be, one of what the answer takes so
        // (m_assumed), which the options then report, have a case for, or
        // refuse the answer for (antiderivative_case.hpp).
        bool
        taken(
            const expr_form& _a
        )
        {
            if ( (!_a.empty())  &&
                 (open(_a))     &&
                 (!above(_a))   &&
                 (!above(scaled(_a, value(-1)))) )
            {
                m_assumed.push_back(_a);
            }

            return !_a.empty();
        }

        // under
        //   1 over _a, which does not vary: lost where it is 0, and one of what
        // is taken not to be where it may be (taken).
        expr_form
        under(
            const expr_form& _a
        )
        {
            return ( (taken(_a)) ? power(_a, value(-1)) : lose() );
        }

        // fraction_of
        //   _f, rational, as one polynomial over a product of others, to _out.
        bool
        fraction_of(
            const expr_form&    _f,
            expr_form_fraction& _out
        )
        {
            std::vector<std::size_t>  kernels;
            std::vector<dj_math_imax> times_of;

            _out.over.clear();
            _out.under.clear();

            // what divides, each to its greatest power
            for (std::size_t i = 0; i < _f.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _f.products[i].factors;

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    dj_math_imax n  = 0;
                    std::size_t  at = 0;

                    if ( (!kernel(factors[j].kernel).varies) ||
                         (!(-factors[j].power).to(n)) || (n <= 0) )
                    {
                        continue;
                    }

                    while ( (at < kernels.size()) &&
                            (kernels[at] != factors[j].kernel) )
                    {
                        ++at;
                    }

                    if (at == kernels.size())
                    {
                        kernels.push_back(factors[j].kernel);
                        times_of.push_back(0);
                    }

                    times_of[at] = ( (n > times_of[at]) ? n : times_of[at] );
                }
            }

            // every product over all of them
            expr_form over_ = _f;

            for (std::size_t i = 0; i < kernels.size(); ++i)
            {
                expr_form_divisor divisor;

                divisor.times = static_cast<std::size_t>(times_of[i]);

                if ( (divisor.times > 64) ||
                     (!polynomial_of(of_kernel(kernels[i], value(1)),
                                     divisor.of)) )
                {
                    return false;
                }

                over_ = times_kernel(over_, kernels[i], value(times_of[i]));

                _out.under.push_back(divisor);
            }

            return ( (polynomial_of(over_, _out.over)) && (!lost()) );
        }

        // factored
        //   _a's divisors taken apart into ones of the first and the second
        // degree, a number of theirs into its polynomial above, and what both
        // hold cancelled; false where one is not.
        bool
        factored(
            expr_form_fraction& _a
        )
        {
            std::vector<expr_form_divisor> found;
            std::vector<expr_form_divisor> parts;
            expr_form                      by = number(value(1));

            for (std::size_t i = 0; i < _a.under.size(); ++i)
            {
                std::vector<expr_form_divisor> made;

                if (!factors_of(_a.under[i].of, made))
                {
                    return false;
                }

                by = times(by, last_over(_a.under[i], made, found));
            }

            by = times(by, lines_apart(found));

            // each once, however many of _a's divisors have it: its roots
            for (std::size_t i = 0; i < found.size(); ++i)
            {
                std::vector<expr_form_divisor> made;

                if (!roots_of(found[i], made))
                {
                    return false;
                }

                by = times(by, last_over(found[i], made, parts));
            }

            _a.over  = scaled_by(_a.over, power(by, value(-1)));
            _a.under.clear();

            // what divides both
            for (std::size_t i = 0; ( (!lost()) && (i < parts.size()) ); ++i)
            {
                while (parts[i].times > 0)
                {
                    polynomial       rest;
                    const polynomial quotient = divided(_a.over, parts[i].of,
                                                        rest);

                    if (!rest.empty())
                    {
                        break;
                    }

                    _a.over = quotient;
                    --parts[i].times;
                }

                if (parts[i].times > 0)
                {
                    _a.under.push_back(parts[i]);
                }
            }

            return !lost();
        }

        // lines_apart
        //   each quadratic of _found with other numbers than rational ones
        // among its coefficients taken apart into its lines (lines_of), where
        // it divides once, or one of them is another's too; and what the last
        // coefficients then lack.
        expr_form
        lines_apart(
            std::vector<expr_form_divisor>& _found
        )
        {
            std::vector<std::vector<expr_form_divisor> > lines(_found.size());
            std::vector<expr_form_divisor>               parts;
            expr_form                                    by =
                number(value(1));

            for (std::size_t i = 0; i < _found.size(); ++i)
            {
                static_cast<void>(lines_of(_found[i].of, lines[i]));
            }

            for (std::size_t i = 0; ( (!lost()) && (i < _found.size()) ); ++i)
            {
                bool shared = (_found[i].times == 1);

                for (std::size_t j = 0; j < _found.size(); ++j)
                {
                    for (std::size_t k = 0; ( (j != i) &&
                                              (k < lines[i].size()) ); ++k)
                    {
                        shared = ( (shared)                            ||
                                   (is_alike(lines[i][k], _found[j]))  ||
                                   (is_among(lines[i][k], lines[j])) );
                    }
                }

                if ( (lines[i].empty()) || (!shared) )
                {
                    add_divisor(_found[i], parts);
                }
                else
                {
                    by = times(by, last_over(_found[i], lines[i], parts));
                }
            }

            _found = parts;

            return by;
        }

        // lines_of
        //   whether the quadratic _p, not of rational numbers alone, is the
        // product of two lines with no root in them, 4 a c - b^2 the opposite
        // of a square; and those, or one of them twice, to _out.
        bool
        lines_of(
            const polynomial&               _p,
            std::vector<expr_form_divisor>& _out
        )
        {
            expr_polynomial   numbers;
            expr_form_product common(value(1));
            expr_form         s;

            if ( (_p.size() != 3) || (numbers_of(_p, numbers)) )
            {
                return false;
            }

            const expr_form gap = gap_of(_p);

            if ( (!gap.empty()) &&
                 (!square_root(scaled(gap, value(-1)), s)) )
            {
                return false;
            }

            // 2 a x + b +- s, what its two parts have in common out
            for (int way = 1; way >= ( (gap.empty()) ? 1 : -1 ); way -= 2)
            {
                const expr_form line =
                    apart(plus(plus(scaled(times(_p[2], variable()),
                                           value(2)),
                                    _p[1]),
                               scaled(s, value(way))),
                          true, common);
                expr_form_divisor made;

                made.times = ( (gap.empty()) ? 2 : 1 );

                if ( (!polynomial_of(line, made.of)) || (made.of.size() != 2) )
                {
                    _out.clear();

                    return false;
                }

                _out.push_back(made);
            }

            return !lost();
        }

        // square_root
        //   whether _a, which does not vary, is a square with no root in it:
        // its number one, each kernel's power even, and what is left 1 or an
        // even power of a sum; and what of, to _out.
        bool
        square_root(
            const expr_form& _a,
            expr_form&       _out
        )
        {
            expr_form_product common(value(1));
            expr_form         base;
            bool              below = false;
            value             x(0);
            const expr_form   rest  = apart(_a, true, common);
            const bool        one   = is_one(rest);
            const dj_math_imax n    =
                ( (one) ? 2 : base_of_power(rest, base, below) );

            if ( (common.exponent) || (n % 2 != 0) ||
                 (below != (common.coefficient < value(0))) )
            {
                return false;
            }

            common.coefficient = ( (below) ? -common.coefficient
                                           : common.coefficient );

            if (!rational(number_power(common.coefficient,
                                       value::ratio(1, 2)), x))
            {
                return false;
            }

            common.coefficient = x;

            for (std::size_t i = 0; i < common.factors.size(); ++i)
            {
                if (!is_even(common.factors[i].power))
                {
                    return false;
                }

                common.factors[i].power = common.factors[i].power *
                                          value::ratio(1, 2);
            }

            _out = ( (one) ? of_product(common)
                           : times(of_product(common),
                                   whole_power(base, n / 2)) );

            return !lost();
        }

        // is_alike, is_among
        //   whether _a and _b are the same polynomial; and whether one of _of
        // is _a's.
        static bool
        is_alike(
            const expr_form_divisor& _a,
            const expr_form_divisor& _b
        )
        {
            bool same = (_a.of.size() == _b.of.size());

            for (std::size_t i = 0; ( (same) && (i < _a.of.size()) ); ++i)
            {
                same = (expr_form_order(_a.of[i], _b.of[i]) == 0);
            }

            return same;
        }

        static bool
        is_among(
            const expr_form_divisor&              _a,
            const std::vector<expr_form_divisor>& _of
        )
        {
            for (std::size_t i = 0; i < _of.size(); ++i)
            {
                if (is_alike(_a, _of[i]))
                {
                    return true;
                }
            }

            return false;
        }

        // last_over
        //   the last coefficient of _a over those of its factors _made, to the
        // power _a divides to; and the factors, that often each, to _parts.
        expr_form
        last_over(
            const expr_form_divisor&        _a,
            std::vector<expr_form_divisor>& _made,
            std::vector<expr_form_divisor>& _parts
        )
        {
            expr_form last = _a.of.back();
            expr_form by   = number(value(1));

            for (std::size_t j = 0; j < _made.size(); ++j)
            {
                for (std::size_t k = 0; k < _made[j].times; ++k)
                {
                    last = over(last, _made[j].of.back());
                }

                _made[j].times *= _a.times;
                add_divisor(_made[j], _parts);
            }

            for (std::size_t j = 0; j < _a.times; ++j)
            {
                by = times(by, last);
            }

            return by;
        }

        // add_divisor
        //   _a among _parts, with one like it there already or of its own.
        static void
        add_divisor(
            const expr_form_divisor&        _a,
            std::vector<expr_form_divisor>& _parts
        )
        {
            for (std::size_t i = 0; i < _parts.size(); ++i)
            {
                if (is_alike(_parts[i], _a))
                {
                    _parts[i].times += _a.times;

                    return;
                }
            }

            _parts.push_back(_a);

            return;
        }

        // factors_of
        //   the factors of the polynomial _p, to _out: of numbers, those over
        // the rational ones; with others among its coefficients itself alone,
        // where it is of the first or the second degree, or by the scale of its
        // variable (by_scale).
        bool
        factors_of(
            const polynomial&               _p,
            std::vector<expr_form_divisor>& _out
        )
        {
            expr_polynomial                     p;
            std::vector<expr_polynomial_factor> factors;

            if (!numbers_of(_p, p))
            {
                if (_p.size() > 3)
                {
                    return by_scale(_p, _out);
                }

                const expr_form_divisor made = { _p, 1 };

                _out.push_back(made);

                return true;
            }

            if (!expr_polynomial_factors(p, factors))
            {
                return false;
            }

            for (std::size_t i = 0; i < factors.size(); ++i)
            {
                const expr_form_divisor made = { forms_of(factors[i].of),
                                                 factors[i].times };

                _out.push_back(made);
            }

            return !lost();
        }

        // roots_of
        //   the factors of _a, one of factors_of's, by roots of numbers, to
        // _out: a quadratic's that divides once, since a fraction over one that
        // does more often has no root; and those of a higher degree.
        bool
        roots_of(
            const expr_form_divisor&        _a,
            std::vector<expr_form_divisor>& _out
        )
        {
            expr_polynomial         p;
            std::vector<polynomial> parts;

            if ( (!numbers_of(_a.of, p)) ||
                 ( (p.size() == 3) && (_a.times > 1) ) )
            {
                parts.push_back(_a.of);
            }
            else if (!rooted(p, parts))
            {
                return false;
            }

            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                const expr_form_divisor made = { parts[i], 1 };

                _out.push_back(made);
            }

            return !lost();
        }

        // by_scale
        //   factors_of the polynomial _p of the degree n where it is one of
        // numbers in x / s, but for s ^ n and its last coefficient, as x^3 +
        // a^3 is in x / a: s ^ n is what its first coefficient has over its
        // last but for a number, one product, and so s one of the kernels'
        // powers over n.
        bool
        by_scale(
            const polynomial&               _p,
            std::vector<expr_form_divisor>& _out
        )
        {
            const std::size_t n    = _p.size() - 1;
            const value       part =
                value::ratio(1, static_cast<dj_math_imax>(n));
            const expr_form   size = ( (_p[0].empty()) ? _p[0]
                                                       : over(_p[0], _p[n]) );
            polynomial        numbers(n + 1);

            if ( (lost()) || (size.products.size() != 1) )
            {
                return false;
            }

            expr_form s = number(value(1));

            if (size.products[0].exponent)
            {
                s = of_exponential(scaled(*size.products[0].exponent, part));
            }

            for (std::size_t i = 0; i < size.products[0].factors.size(); ++i)
            {
                const expr_form_factor& factor = size.products[0].factors[i];

                s = times(s, of_kernel(factor.kernel, factor.power * part));
            }

            // its coefficients, each a number
            for (std::size_t k = 0; k <= n; ++k)
            {
                value x(0);

                numbers[k] = ( (_p[k].empty())
                                   ? _p[k]
                                   : over(_p[k],
                                          times(_p[n], whole_power(
                                              s, static_cast<dj_math_imax>(
                                                     n - k)))) );

                if ( (lost()) || (!rational(numbers[k], x)) )
                {
                    return false;
                }
            }

            std::vector<expr_form_divisor> found;
            std::vector<expr_form_divisor> parts;

            if (!factors_of(numbers, found))
            {
                return false;
            }

            // the roots while it is of numbers yet
            for (std::size_t i = 0; i < found.size(); ++i)
            {
                std::vector<expr_form_divisor> made;

                if (!roots_of(found[i], made))
                {
                    return false;
                }

                static_cast<void>(last_over(found[i], made, parts));
            }

            // each in x again
            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                polynomial& of = parts[i].of;

                for (std::size_t k = 0; k < of.size(); ++k)
                {
                    of[k] = times(of[k],
                                  whole_power(s, static_cast<dj_math_imax>(
                                                     of.size() - 1 - k)));
                }

                _out.push_back(parts[i]);
            }

            return !lost();
        }

        // numbers_of, forms_of
        //   whether the coefficients of _p are rational numbers, and those, to
        // _out; and a polynomial of such as one of forms.
        bool
        numbers_of(
            const polynomial& _p,
            expr_polynomial&  _out
        ) const
        {
            _out.assign(_p.size(), value(0));

            for (std::size_t i = 0; i < _p.size(); ++i)
            {
                if (!rational(_p[i], _out[i]))
                {
                    return false;
                }
            }

            return true;
        }

        polynomial
        forms_of(
            const expr_polynomial& _p
        )
        {
            polynomial made;

            for (std::size_t i = 0; i < _p.size(); ++i)
            {
                made.push_back(number(_p[i]));
            }

            return made;
        }

        // rooted
        //   the factor _p, which no rational number takes further apart, as
        // polynomials of the first and the second degree, those of the second
        // of no real zero, by square roots and cube roots of numbers.
        bool
        rooted(
            const expr_polynomial&   _p,
            std::vector<polynomial>& _parts
        )
        {
            if (_p.size() <= 3)
            {
                return halved(forms_of(_p), _parts);
            }

            // a x^3 + b: the cube root of a number
            if ( (_p.size() == 4) && (_p[1] == value(0)) &&
                 (_p[2] == value(0)) )
            {
                const value     q     = -_p[0] / _p[3];
                const bool      below = (q < value(0));
                const expr_form r     = scaled(
                    number_power( (below) ? -q : q, value::ratio(1, 3)),
                    value( (below) ? -1 : 1 ));
                polynomial      line(2);
                polynomial      rest(3);

                line[0] = scaled(r, value(-1));
                line[1] = number(value(1));
                rest[0] = times(r, r);
                rest[1] = r;
                rest[2] = number(value(1));
                _parts.push_back(line);
                _parts.push_back(rest);

                return !lost();
            }

            return ( (_p.size() == 5) && (quartered(_p, _parts)) );
        }

        // halved
        //   a polynomial of the first degree or the second: itself, or where it
        // is of the second, of numbers, and has real zeros, its two factors.
        bool
        halved(
            const polynomial&        _p,
            std::vector<polynomial>& _parts
        )
        {
            if (_p.size() < 3)
            {
                _parts.push_back(_p);

                return true;
            }

            const expr_form gap = gap_of(_p);

            if ( (open(gap)) || (sign_of_number(gap) >= 0) )
            {
                _parts.push_back(_p);

                return true;
            }

            const expr_form s  = root(scaled(gap, value(-1)));
            const expr_form by = power(scaled(_p[2], value(2)), value(-1));

            // x - (-b +- s) / (2 a)
            for (int way = -1; way <= 1; way += 2)
            {
                polynomial line(2);

                line[0] = times(plus(_p[1], scaled(s, value(way))), by);
                line[1] = number(value(1));
                _parts.push_back(line);
            }

            return !lost();
        }

        // gap_of
        //   4 a c - b^2 of _p, a x^2 + b x + c.
        expr_form
        gap_of(
            const polynomial& _p
        )
        {
            return minus(scaled(times(_p[2], _p[0]), value(4)),
                         times(_p[1], _p[1]));
        }

        // quartered
        //   the quartic _p, of no rational factor, as two quadratics: with y =
        // x + a / 4 it is y^4 + p y^2 + q y + r, (y^2 + s y + ...) (y^2 - s y +
        // ...), s^2 a rational zero of its resolvent, or without q as well a
        // quadratic's in y^2.
        bool
        quartered(
            const expr_polynomial&   _p,
            std::vector<polynomial>& _parts
        )
        {
            const value a = _p[3] / _p[4];
            const value b = _p[2] / _p[4];
            const value c = _p[1] / _p[4];
            const value d = _p[0] / _p[4];
            const value p = b - ((a * a) * value::ratio(3, 8));
            const value q = (c - ((a * b) * value::ratio(1, 2))) +
                            ((a * a * a) * value::ratio(1, 8));
            const value r = ((d - ((a * c) * value::ratio(1, 4))) +
                             ((a * a * b) * value::ratio(1, 16))) -
                            ((a * a * a * a) * value::ratio(3, 256));
            expr_polynomial resolvent;
            expr_form       s;
            expr_form       t[2];

            resolvent.push_back(-(q * q));
            resolvent.push_back((p * p) - (r * value(4)));
            resolvent.push_back(p * value(2));
            resolvent.push_back(value(1));

            if (!expr_polynomial_exact(resolvent))
            {
                return false;
            }

            value       z(0);
            const value gap  = resolvent[1];
            bool        real = false;

            // its zeros but 0, the first of them above 0
            for (expr_polynomial left = resolvent;
                 ( (!real) && (left.size() > 1) &&
                   (expr_polynomial_root(left, z)) ); )
            {
                expr_polynomial by(2, value(1));
                expr_polynomial rest;

                real  = (z > value(0));
                by[0] = -z;
                left  = expr_polynomial_divided(left, by, rest);
            }

            if (real)
            {
                const expr_form over_ = scaled(number_power(
                    z, value::ratio(-1, 2)), q * value::ratio(1, 2));

                s    = number_power(z, value::ratio(1, 2));
                t[0] = minus(number((p + z) * value::ratio(1, 2)), over_);
                t[1] = plus(number((p + z) * value::ratio(1, 2)), over_);
            }
            else if ( (q == value(0)) && (gap > value(0)) )
            {
                // y^2 = (-p +- sqrt(p^2 - 4 r)) / 2
                const expr_form half = scaled(
                    number_power(gap, value::ratio(1, 2)),
                    value::ratio(1, 2));

                t[0] = plus(number(p * value::ratio(1, 2)), half);
                t[1] = minus(number(p * value::ratio(1, 2)), half);
            }
            else if ( (q == value(0)) && (r > value(0)) )
            {
                // (y^2 + sqrt(r))^2 - (2 sqrt(r) - p) y^2
                t[0] = number_power(r, value::ratio(1, 2));
                t[1] = t[0];
                s    = root(minus(scaled(t[0], value(2)), number(p)));
            }
            else
            {
                return false;
            }

            // y^2 +- s y + t with y = x + a / 4
            for (int i = 0; i < 2; ++i)
            {
                const expr_form move = number(a * value::ratio(1, 4));
                const expr_form line = scaled(s, value( (i == 0) ? 1 : -1 ));
                polynomial      part(3);

                part[2] = number(value(1));
                part[1] = plus(scaled(move, value(2)), line);
                part[0] = plus(plus(times(move, move), times(line, move)),
                               t[i]);

                if (!halved(part, _parts))
                {
                    return false;
                }
            }

            return !lost();
        }

        // fraction_integral
        //   the antiderivative of _a, its divisors of the first and the second
        // degree: its polynomial's, and each divisor's part's to each power.
        bool
        fraction_integral(
            const expr_form_fraction& _a,
            expr_form&                _out
        )
        {
            polynomial                            whole;
            std::vector<std::vector<polynomial> > parts;

            parts_of(_a, whole, parts);

            for (std::size_t i = 0; i < whole.size(); ++i)
            {
                const dj_math_imax n = static_cast<dj_math_imax>(i) + 1;

                _out = plus(_out, scaled(times(whole[i],
                                               of_kernel(0, value(n))),
                                         value::ratio(1, n)));
            }

            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                for (std::size_t k = parts[i].size(); ( (!lost()) &&
                                                        (k > 0) ); --k)
                {
                    _out = plus(_out, part_integral(parts[i][k - 1],
                                                    _a.under[i].of, k));
                }
            }

            return !lost();
        }

        // slope_integral
        //   the antiderivative of _a where what is above is the slope of a
        // polynomial u, and what is beneath a polynomial in u, of the second
        // degree or more: that of 1 over it, in u. So atan(x^2 + 5 x) is found
        // of its derivative, whose quartic has no zero but by roots of roots.
        bool
        slope_integral(
            const expr_form_fraction& _a,
            expr_form&                _out
        )
        {
            polynomial         u(1);
            polynomial         left = monomial(number(value(1)), 0);
            polynomial         in_u;
            expr_form_fraction made;
            expr_form          found;

            // u, its last coefficient 1, and what that was
            for (std::size_t i = 0; i < _a.over.size(); ++i)
            {
                u.push_back(scaled(_a.over[i], value::ratio(
                    1, static_cast<dj_math_imax>(i) + 1)));
            }

            const expr_form size = u.back();

            for (std::size_t i = 1; ( (!size.empty()) && (i < u.size()) ); ++i)
            {
                u[i] = over(u[i], size);
            }

            for (std::size_t i = 0; i < _a.under.size(); ++i)
            {
                left = product_of(left,
                                  power_of_polynomial(_a.under[i].of,
                                                      _a.under[i].times));
            }

            if ( (lost()) || (_a.over.size() < 2) || (left.empty())  ||
                 (left.size() < (2 * u.size()) - 1)                  ||
                 ((left.size() - 1) % (u.size() - 1) != 0) )
            {
                return false;
            }

            // its digits to the base u, each free of the variable
            while (!left.empty())
            {
                polynomial       rest;
                const polynomial quotient = divided(left, u, rest);

                if ( (lost()) || (rest.size() > 1) )
                {
                    return false;
                }

                in_u.push_back((rest.empty()) ? expr_form() : rest[0]);
                left = quotient;
            }

            const expr_form_divisor under_ = { in_u, 1 };

            made.over = monomial(size, 0);
            made.under.push_back(under_);

            if ( (!factored(made)) || (!fraction_integral(made, found)) )
            {
                return false;
            }

            _out = composed(found, form_of(u));

            return !lost();
        }

        // parts_of
        //   _a, its divisors of the first and the second degree, as a
        // polynomial and the parts over each power of each: _parts[i][k - 1]
        // over the i-th to the power k, of a degree below its.
        void
        parts_of(
            const expr_form_fraction&              _a,
            polynomial&                            _whole,
            std::vector<std::vector<polynomial> >& _parts
        )
        {
            polynomial all = monomial(number(value(1)), 0);
            polynomial left;

            for (std::size_t i = 0; i < _a.under.size(); ++i)
            {
                all = product_of(all, power_of_polynomial(_a.under[i].of,
                                                          _a.under[i].times));
            }

            _whole = divided(_a.over, all, left);

            for (std::size_t i = 0; ( (!lost()) && (i < _a.under.size()) );
                 ++i)
            {
                const polynomial& by    = _a.under[i].of;
                polynomial        other = monomial(number(value(1)), 0);

                _parts.push_back(std::vector<polynomial>(
                                     _a.under[i].times));

                for (std::size_t j = i + 1; j < _a.under.size(); ++j)
                {
                    other = product_of(
                        other, power_of_polynomial(_a.under[j].of,
                                                   _a.under[j].times));
                }

                // the part over by^k, and what is left over by^(k - 1)
                for (std::size_t k = _a.under[i].times; ( (!lost()) &&
                                                          (k > 0) ); --k)
                {
                    polynomial rest;
                    polynomial part = residue(left, _a.under, i);

                    for (std::size_t j = 0; j < part.size(); ++j)
                    {
                        part[j] = reduced(part[j]);
                    }

                    _parts[i][k - 1] = part;
                    left             = divided(
                        sum_of(left, product_of(part, other),
                               number(value(-1))),
                        by, rest);
                }
            }

            return;
        }

        // residue
        //   the polynomial _a over those of _under past the _i-th, each of no
        // factor in common with that, by the rules of the remainders over it:
        // one after another, so that its coefficients keep their factors.
        polynomial
        residue(
            const polynomial&                     _a,
            const std::vector<expr_form_divisor>& _under,
            std::size_t                           _i
        )
        {
            const polynomial& by = _under[_i].of;
            polynomial        part;

            static_cast<void>(divided(_a, by, part));

            for (std::size_t j = _i + 1; ( (!lost()) && (j < _under.size()) );
                 ++j)
            {
                const dj_math_imax times_ =
                    static_cast<dj_math_imax>(_under[j].times);
                polynomial         other;

                static_cast<void>(divided(_under[j].of, by, other));

                // a factor in common after all, or the steps spent
                if ( (lost()) || (other.empty()) )
                {
                    static_cast<void>(lose());

                    break;
                }

                // a number there
                if (other.size() == 1)
                {
                    part = scaled_by(part, power(other[0], value(-times_)));

                    continue;
                }

                const polynomial one = inverse(other, by);

                for (dj_math_imax k = 0; ( (!lost()) && (k < times_) ); ++k)
                {
                    polynomial rest;

                    static_cast<void>(divided(product_of(part, one), by,
                                              rest));
                    part = rest;
                }
            }

            return part;
        }

        // inverse
        //   1 over the line _b by the rules of the remainders over the
        // quadratic _by: the line whose product with it is 1 there.
        polynomial
        inverse(
            const polynomial& _b,
            const polynomial& _by
        )
        {
            const expr_form size = plus(
                minus(times(_by[2], times(_b[0], _b[0])),
                      times(_by[1], times(_b[0], _b[1]))),
                times(_by[0], times(_b[1], _b[1])));
            const expr_form one  = ( (nothing(size)) ? lose()
                                                     : power(size, value(-1)) );
            polynomial      line(2);

            line[1] = scaled(times(times(_by[2], _b[1]), one), value(-1));
            line[0] = times(minus(times(_by[2], _b[0]),
                                  times(_by[1], _b[1])),
                            one);
            trim(line);

            return line;
        }

        // part_integral
        //   the antiderivative of _a over _by ^ _k, _a of a degree below
        // _by's.
        expr_form
        part_integral(
            const polynomial& _a,
            const polynomial& _by,
            std::size_t       _k
        )
        {
            const expr_form    by   = form_of(_by);
            const dj_math_imax k    = static_cast<dj_math_imax>(_k);
            polynomial         a    = _a;
            expr_form          sum;

            if (_a.empty())
            {
                return sum;
            }

            a.resize(2);

            // over a line: a logarithm, or a power
            if (_by.size() == 2)
            {
                const expr_form of = times(a[0], under(_by[1]));

                return ( (_k == 1)
                             ? times(of, made_logarithm(by))
                             : scaled(times(of, power(by, value(1 - k))),
                                      value::ratio(-1, k - 1)) );
            }

            // the multiple of the slope of _by in it, and the number left
            const expr_form of   = scaled(times(a[1], under(_by[2])),
                                          value::ratio(1, 2));
            const expr_form left = minus(a[0], times(of, _by[1]));

            if (!nothing(of))
            {
                sum = ( (_k == 1)
                            ? times(of, made_logarithm(by))
                            : scaled(times(of, power(by, value(1 - k))),
                                     value::ratio(-1, k - 1)) );
            }

            return ( (nothing(left))
                         ? sum
                         : plus(sum, times(left,
                                           inverse_quadratic(_by, _k))) );
        }

        // inverse_quadratic
        //   the antiderivative of 1 over (a x^2 + b x + c) ^ _k: for _k 1 an
        // arctangent, or where its zeros are known to be real, or written so,
        // two logarithms; for a greater one a fraction and the one before.
        expr_form
        inverse_quadratic(
            const polynomial& _p,
            std::size_t       _k
        )
        {
            const expr_form gap   = gap_of(_p);
            const expr_form slope = plus(scaled(times(_p[2], variable()),
                                                value(2)),
                                         _p[1]);

            // a square: 1 over it, by its slope
            if (nothing(gap))
            {
                const dj_math_imax k    = static_cast<dj_math_imax>(_k);
                const dj_math_imax n    = (2 * k) - 1;
                const expr_form    up   = power(scaled(_p[2], value(4)),
                                                value(k));
                const expr_form    down = under(scaled(_p[2], value(2)));

                // (4 a)^k / (2 a x + b)^(2 k)
                return times(scaled(times(up, down), value::ratio(-1, n)),
                             power(slope, value(-n)));
            }

            if (_k > 1)
            {
                const dj_math_imax n    = static_cast<dj_math_imax>(_k) - 1;
                const expr_form    by   = scaled(under(gap),
                                                 value::ratio(1, n));
                const expr_form    more = scaled(times(_p[2], by),
                                                 value((4 * n) - 2));

                const expr_form    first =
                    times(times(slope, by), power(form_of(_p), value(-n)));

                return plus(first,
                            times(more, inverse_quadratic(_p, _k - 1)));
            }

            if (is_line_of_logarithms(gap))
            {
                const expr_form s    = root(scaled(gap, value(-1)));
                const expr_form w    = under(s);
                const expr_form less = made_logarithm(minus(slope, s));

                return times(w, minus(less, made_logarithm(plus(slope, s))));
            }

            const expr_form s = root(gap);
            const expr_form w = under(s);

            return scaled(times(w, made_arctangent(times(slope, w))),
                          value(2));
        }

        // is_line_of_logarithms
        //   whether the gap _a, 4 a c - b^2, is below 0: by its value, by what
        // its parts are known to be, or where it is one product, or a sum of
        // even powers, or an even power of one, by its sign, as it is of real
        // numbers.
        bool
        is_line_of_logarithms(
            const expr_form& _a
        )
        {
            if (!open(_a))
            {
                return (sign_of_number(_a) < 0);
            }

            expr_form other    = _a;
            bool      even     = true;
            bool      negative = true;

            for (std::size_t i = 0; i < other.products.size(); ++i)
            {
                const std::vector<expr_form_factor>& factors =
                    _a.products[i].factors;

                negative = ( (negative) &&
                             (_a.products[i].coefficient < value(0)) );

                for (std::size_t j = 0; j < factors.size(); ++j)
                {
                    even = ( (even) &&
                             ( (kernel(factors[j].kernel).positive) ||
                               (is_even(factors[j].power)) ) );
                }

                other.products[i].coefficient =
                    -other.products[i].coefficient;
            }

            if ( (above(other)) ||
                 ( (negative) && ( (even) || (_a.products.size() == 1) ) ) )
            {
                return true;
            }

            // its number and its common part out
            expr_form_product common(value(1));
            expr_form         base;
            bool              below = false;
            const expr_form   rest  = apart(_a, true, common);

            return ( (base_of_power(rest, base, below) % 2 == 0) &&
                     (below != (common.coefficient < value(0))) );
        }

    protected:
        // what was taken not to be 0, as it was met
        std::vector<expr_form> m_assumed;
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_RATIONAL 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RATIONAL_HPP
