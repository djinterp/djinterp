/*******************************************************************************
* djinterp [math]                                               series_exact.hpp
*
* The infinite series whose sums are rational numbers, summed exactly: what
* series(1 / 2^k, k, 0), 2, is as a value and simplifies to (chunk 103).
*   WHAT IT READS. A body made of its index k, exact rational numbers, the
* variables a fold's bindings give them to, + - * /, whole powers, and a
* number to the power of a k + b, a and b whole: a sum of terms r^k P(k) /
* Q(k), P and Q polynomials.
*   WHAT IT SUMS. A geometric term, Q a number and |r| below 1: the sum of
* n^j r^n from the sums of its lower powers. A rational one, r 1, whose parts
* 1 / (k - a)^s cancel over the roots a a whole number apart, as 1 / (k (k +
* 1))'s do: what is left of each telescope, a finite sum. Their sum is that of
* the body.
*   WHAT IT DOES NOT. Any other body, one whose sum is irrational, as 1 /
* k^2's is, one with a pole among its terms, or one of numbers past the value
* layer's exact ones: the caller sums those numerically (series_method.hpp).
*   STEPS. Step 27 (4c), its third part, by the owner's ruling of 2026.12.22
* on S732, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: the fold of a value and simplification ask it.
*
* OPTIONS
* -------
*   expr_series_options' exact (summation_options.hpp), which the fold reads:
* whether a series is asked of it at all.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_SUM_FOLD_TERMS (cfg_expr.h): the most terms of a telescope
* left, as of a finite sum simplified. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/series_exact.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BODY
    --------
    1.  Polynomials
         1.  expr_polynomial
             expr_polynomial_sum
             expr_polynomial_product
             expr_polynomial_at
             expr_polynomial_moved
         2.  expr_polynomial_roots
    2.  Terms
         1.  expr_series_piece
         2.  expr_pieces_sum
             expr_pieces_product
             expr_pieces_over
             expr_pieces_power
         3.  expr_exact_real
             expr_series_power
             expr_series_pieces
2.  THE SUM
    -------
    1.  Of one term
         1.  expr_geometric_sum
         2.  expr_telescope_sum
    2.  Of the body
         1.  expr_series_exact
*/

#ifndef DJINTERP_MATH_EXPR_SERIES_EXACT_HPP
#define DJINTERP_MATH_EXPR_SERIES_EXACT_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED,
                                             // D_CFG_MATH_EXPR_SUM_FOLD_TERMS

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./arithmetic.hpp"               // expr_whole_power, expr_gcd
#include "./binder.hpp"                   // expr_holds_variable
#include "./complex_kind.hpp"             // expr_complex_real_number
#include "./evaluate.hpp"                 // expr_evaluate
#include "./expr_common.hpp"              // expr_result, expr_context
#include "./operator.hpp"                 // expr_op, expr_op_kind
#include "./term.hpp"                     // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE BODY
//==============================================================================

// 1.1    Polynomials
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_polynomial, expr_polynomial_sum, expr_polynomial_product,
    // expr_polynomial_at, expr_polynomial_moved
    //   type and functions: a polynomial in k, its coefficients exact, from
    // that of k^0 up, the last not 0, none for 0; two added, two multiplied;
    // its value at a number; and itself in t, k = _by + t.
    typedef std::vector<value> expr_polynomial;

    inline expr_polynomial
    expr_polynomial_trimmed(
        expr_polynomial _p
    )
    {
        while ( (!_p.empty()) && (_p.back() == value(0)) )
        {
            _p.pop_back();
        }

        return _p;
    }

    inline expr_polynomial
    expr_polynomial_sum(
        const expr_polynomial& _a,
        const expr_polynomial& _b
    )
    {
        expr_polynomial sum( (_a.size() > _b.size()) ? _a.size() : _b.size(),
                             value(0));

        for (std::size_t i = 0; i < sum.size(); ++i)
        {
            sum[i] = ( (i < _a.size()) ? _a[i] : value(0) ) +
                     ( (i < _b.size()) ? _b[i] : value(0) );
        }

        return expr_polynomial_trimmed(sum);
    }

    inline expr_polynomial
    expr_polynomial_product(
        const expr_polynomial& _a,
        const expr_polynomial& _b
    )
    {
        if ( (_a.empty()) || (_b.empty()) )
        {
            return expr_polynomial();
        }

        expr_polynomial product(_a.size() + _b.size() - 1, value(0));

        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            for (std::size_t j = 0; j < _b.size(); ++j)
            {
                product[i + j] = product[i + j] + (_a[i] * _b[j]);
            }
        }

        return expr_polynomial_trimmed(product);
    }

    inline value
    expr_polynomial_at(
        const expr_polynomial& _p,
        const value&           _x
    )
    {
        value sum(0);

        // Horner's rule
        for (std::size_t i = _p.size(); i > 0; --i)
        {
            sum = (sum * _x) + _p[i - 1];
        }

        return sum;
    }

    inline expr_polynomial
    expr_polynomial_moved(
        const expr_polynomial& _p,
        const value&           _by
    )
    {
        expr_polynomial factor(2, value(1));
        expr_polynomial moved;

        factor[0] = _by;

        for (std::size_t i = _p.size(); i > 0; --i)
        {
            moved = expr_polynomial_sum(
                expr_polynomial_product(moved, factor),
                expr_polynomial(1, _p[i - 1]));
        }

        return expr_polynomial_trimmed(moved);
    }

    // expr_polynomial_whole
    //   function: _p times a number, its coefficients then whole numbers
    // below 2^40, written to _whole; false where there is none of a word.
    inline bool
    expr_polynomial_whole(
        const expr_polynomial&     _p,
        std::vector<dj_math_imax>& _whole
    )
    {
        const dj_math_imax most  = static_cast<dj_math_imax>(1) << 40;
        dj_math_imax       scale = 1;

        _whole.clear();

        // the least common denominator
        for (std::size_t i = 0; i < _p.size(); ++i)
        {
            dj_rational q = { 0, 1 };

            if ( (!_p[i].to(q)) ||
                 (q.den > most) )
            {
                return false;
            }

            scale *= q.den / expr_gcd(scale, q.den);

            if (scale > most)
            {
                return false;
            }
        }

        for (std::size_t i = 0; i < _p.size(); ++i)
        {
            dj_math_imax n = 0;

            if ( (!(_p[i] * value(scale)).to(n))  ||
                 (n > most)                       ||
                 (n < -most) )
            {
                return false;
            }

            _whole.push_back(n);
        }

        return true;
    }

    // 1.1.2
    // expr_polynomial_root
    //   function: a rational root of _p, of degree 1 or more, written to
    // _root: 0, or p / q, p a divisor of its first coefficient and q of its
    // last, each to 2,048.
    inline bool
    expr_polynomial_root(
        const expr_polynomial& _p,
        value&                 _root
    )
    {
        std::vector<dj_math_imax> whole;

        // the root 0, or a line's
        if ( (_p[0] == value(0)) ||
             (_p.size() == 2) )
        {
            _root = -(_p[0] / _p[1]);
            _root = ( (_p[0] == value(0)) ? value(0) : _root );

            return true;
        }

        if (!expr_polynomial_whole(_p, whole))
        {
            return false;
        }

        const dj_math_imax most = 2048;

        for (dj_math_imax q = 1; q <= most; ++q)
        {
            if (whole.back() % q != 0)
            {
                continue;
            }

            for (dj_math_imax p = 1; p <= most; ++p)
            {
                if (whole.front() % p != 0)
                {
                    continue;
                }

                for (int s = -1; s <= 1; s += 2)
                {
                    const value x = value::ratio(s * p, q);

                    if (expr_polynomial_at(_p, x) == value(0))
                    {
                        _root = x;

                        return true;
                    }
                }
            }
        }

        return false;
    }

    // expr_polynomial_roots
    //   function: the roots of _p, each as often as it is one, written to
    // _roots; false where one is not rational, or none is found.
    inline bool
    expr_polynomial_roots(
        expr_polynomial     _p,
        std::vector<value>& _roots
    )
    {
        _roots.clear();

        while (_p.size() > 1)
        {
            value root(0);

            if (!expr_polynomial_root(_p, root))
            {
                return false;
            }

            _roots.push_back(root);

            // _p over k - root, by synthetic division
            for (std::size_t i = _p.size() - 1; i > 0; --i)
            {
                _p[i - 1] = _p[i - 1] + (_p[i] * root);
            }

            _p.erase(_p.begin());
        }

        return true;
    }

NS_END  // internal

// 1.2    Terms
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_series_piece
    //   struct: a term ratio^k over(k) / under(k), under's factors kept as
    // they were written, so that a pole they have is one.
    struct expr_series_piece
    {
        value           ratio;
        expr_polynomial over;
        expr_polynomial under;
    };

    typedef std::vector<expr_series_piece> expr_series_sum;

    // 1.2.2
    // expr_pieces_of, expr_pieces_sum, expr_pieces_product, expr_pieces_over,
    // expr_pieces_power
    //   functions: a polynomial as such a sum; two sums added, those of one
    // ratio together; multiplied; 1 over one of one term; and a whole power,
    // to the 32nd. False, or an empty sum, for what is not one, or is of more
    // than 16 terms or of a degree past 32.
    inline expr_series_sum
    expr_pieces_of(
        const value&           _ratio,
        const expr_polynomial& _over
    )
    {
        const expr_series_piece piece = { _ratio, _over,
                                          expr_polynomial(1, value(1)) };

        return expr_series_sum(1, piece);
    }

    inline void
    expr_pieces_add(
        expr_series_sum&         _sum,
        const expr_series_piece& _piece
    )
    {
        for (std::size_t i = 0; i < _sum.size(); ++i)
        {
            if (_sum[i].ratio == _piece.ratio)
            {
                _sum[i].over  = expr_polynomial_sum(
                    expr_polynomial_product(_sum[i].over, _piece.under),
                    expr_polynomial_product(_piece.over, _sum[i].under));
                _sum[i].under = expr_polynomial_product(_sum[i].under,
                                                        _piece.under);

                return;
            }
        }

        _sum.push_back(_piece);

        return;
    }

    inline expr_series_sum
    expr_pieces_sum(
        expr_series_sum        _a,
        const expr_series_sum& _b
    )
    {
        for (std::size_t i = 0; i < _b.size(); ++i)
        {
            expr_pieces_add(_a, _b[i]);
        }

        return _a;
    }

    inline expr_series_sum
    expr_pieces_product(
        const expr_series_sum& _a,
        const expr_series_sum& _b
    )
    {
        expr_series_sum product;

        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            for (std::size_t j = 0; j < _b.size(); ++j)
            {
                const expr_series_piece piece = {
                    _a[i].ratio * _b[j].ratio,
                    expr_polynomial_product(_a[i].over, _b[j].over),
                    expr_polynomial_product(_a[i].under, _b[j].under) };

                expr_pieces_add(product, piece);
            }
        }

        return product;
    }

    inline bool
    expr_pieces_over(
        expr_series_sum& _a
    )
    {
        // of one term, not 0
        if ( (_a.size() != 1)      ||
             (_a[0].over.empty())  ||
             (_a[0].ratio == value(0)) )
        {
            return false;
        }

        _a[0].ratio = value(1) / _a[0].ratio;
        _a[0].over.swap(_a[0].under);

        return true;
    }

    inline bool
    expr_pieces_small(
        const expr_series_sum& _a
    )
    {
        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            if ( (_a[i].over.size() > 33) ||
                 (_a[i].under.size() > 33) )
            {
                return false;
            }
        }

        return (_a.size() <= 16);
    }

    inline bool
    expr_pieces_power(
        expr_series_sum& _a,
        dj_math_imax     _n
    )
    {
        const expr_series_sum base  = _a;
        expr_series_sum       power =
            expr_pieces_of(value(1), expr_polynomial(1, value(1)));

        if ( (_n > 32) || (_n < -32) )
        {
            return false;
        }

        for (dj_math_imax i = 0; i < ( (_n < 0) ? -_n : _n ); ++i)
        {
            power = expr_pieces_product(power, base);

            if (!expr_pieces_small(power))
            {
                return false;
            }
        }

        _a = power;

        return ( (_n >= 0) || (expr_pieces_over(_a)) );
    }

    // 1.2.3
    // expr_exact_real
    //   function: whether _term, which does not read the index, is an exact
    // real number, its variables _bindings', written to _out.
    inline bool
    expr_exact_real(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        value&               _out
    )
    {
        const expr_result<value> found = expr_evaluate(_term,
                                                       _bindings,
                                                       expr_context());

        if ( (found.is_err())             ||
             (!found.value().is_exact())  ||
             (!expr_complex_real_number(found.value())) )
        {
            return false;
        }

        _out = found.value();

        return true;
    }

    inline bool
    expr_series_pieces(
        const expr_term&     _term,
        const std::string&   _index,
        const expr_bindings& _bindings,
        expr_series_sum&     _out
    );

    // expr_series_power
    //   function: _base ^ _exponent, which reads the index, as a sum of terms:
    // a whole power of one, or a number to the power of a k + b, a and b
    // whole.
    inline bool
    expr_series_power(
        const expr_term&     _base,
        const expr_term&     _exponent,
        const std::string&   _index,
        const expr_bindings& _bindings,
        expr_series_sum&     _out
    )
    {
        value           number(0);
        dj_math_imax    whole = 0;
        dj_math_imax    by    = 0;
        expr_series_sum line;

        if (!expr_holds_variable(_exponent, _index))
        {
            return ( (expr_exact_real(_exponent, _bindings, number))       &&
                     (number.to(whole))                                    &&
                     (expr_series_pieces(_base, _index, _bindings, _out))  &&
                     (expr_pieces_power(_out, whole)) );
        }

        if ( (expr_holds_variable(_base, _index))                       ||
             (!expr_exact_real(_base, _bindings, number))               ||
             (number == value(0))                                       ||
             (!expr_series_pieces(_exponent, _index, _bindings, line))  ||
             (line.size() != 1)                                         ||
             (line[0].ratio != value(1))                                ||
             (line[0].under.size() != 1)                                ||
             (line[0].over.size() != 2)                                 ||
             (!(line[0].over[1] / line[0].under[0]).to(by))             ||
             (!(line[0].over[0] / line[0].under[0]).to(whole))          ||
             (by > 1024)                                                ||
             (by < -1024) )
        {
            return false;
        }

        _out = expr_pieces_of(expr_whole_power(number, by),
                              expr_polynomial(1, expr_whole_power(number,
                                                                  whole)));

        return true;
    }

    // expr_series_pieces
    //   function: _term, in which the index is _index and the other variables
    // are _bindings', as a sum of terms, written to _out; false where it is
    // none.
    inline bool
    expr_series_pieces(
        const expr_term&     _term,
        const std::string&   _index,
        const expr_bindings& _bindings,
        expr_series_sum&     _out
    )
    {
        value number(0);

        // of no index: a number
        if (!expr_holds_variable(_term, _index))
        {
            if (!expr_exact_real(_term, _bindings, number))
            {
                return false;
            }

            _out = expr_pieces_of(value(1),
                                  expr_polynomial_trimmed(
                                      expr_polynomial(1, number)));

            return true;
        }

        // the index
        if (!expr_is_application(_term))
        {
            expr_polynomial k(2, value(1));

            k[0] = value(0);
            _out = expr_pieces_of(value(1), k);

            return true;
        }

        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const std::size_t             n        = operands.size();
        expr_series_sum               right;

        // a power
        if ( (kind == expr_op_kind::pow) && (n == 2) )
        {
            return expr_series_power(operands[0], operands[1], _index,
                                     _bindings, _out);
        }

        // an operator of the arithmetic, on one operand or two
        if ( (n < 1)                                                      ||
             (n > 2)                                                      ||
             (!expr_series_pieces(operands[0], _index, _bindings, _out))  ||
             ( (n == 2) &&
               (!expr_series_pieces(operands[1], _index, _bindings,
                                    right)) ) )
        {
            return false;
        }

        const expr_series_sum minus =
            expr_pieces_of(value(1), expr_polynomial(1, value(-1)));

        // by kind
        switch (kind)
        {
            case expr_op_kind::add:
                _out = expr_pieces_sum(_out, right);
                break;

            case expr_op_kind::sub:
                _out = expr_pieces_sum(_out,
                                       expr_pieces_product(right, minus));
                break;

            case expr_op_kind::mul:
                _out = expr_pieces_product(_out, right);
                break;

            case expr_op_kind::div:
                if (!expr_pieces_over(right))
                {
                    return false;
                }

                _out = expr_pieces_product(_out, right);
                break;

            case expr_op_kind::neg:
                _out = expr_pieces_product(_out, minus);
                break;

            case expr_op_kind::pos:
                break;

            default:
                return false;
        }

        return expr_pieces_small(_out);
    }

NS_END  // internal


//==============================================================================
// 2.  THE SUM
//==============================================================================

// 2.1    Of one term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_geometric_sum
    //   function: the sum of _ratio^k _over(k) from _from on, |_ratio| below
    // 1: with k = _from + n, of n^j ratio^n from T(j) (1 - ratio) = [j = 0] +
    // ratio (C(j, 0) T(0) + ... + C(j, j - 1) T(j - 1)).
    inline value
    expr_geometric_sum(
        const value&           _ratio,
        const expr_polynomial& _over,
        dj_math_imax           _from
    )
    {
        const expr_polynomial moved = expr_polynomial_moved(_over,
                                                            value(_from));
        const value           rest  = value(1) - _ratio;
        std::vector<value>    each;
        value                 sum(0);

        for (std::size_t j = 0; j < moved.size(); ++j)
        {
            value part( (j == 0) ? 1 : 0 );
            value binomial(1);

            for (std::size_t i = 0; i < j; ++i)
            {
                part     = part + (_ratio * binomial * each[i]);
                binomial = binomial *
                           value::ratio(static_cast<dj_math_imax>(j - i),
                                        static_cast<dj_math_imax>(i + 1));
            }

            each.push_back(part / rest);
            sum = sum + (moved[j] * each[j]);
        }

        return (sum * expr_whole_power(_ratio, _from));
    }

    // expr_partial_fractions
    //   function: _over / _under at the root _root of _under, of the
    // multiplicity _times: the coefficients of 1 / (k - root)^s, s from 1,
    // written to _parts: the first of the series of over / (under / (k -
    // root)^times) in t = k - root.
    inline void
    expr_partial_fractions(
        const expr_polynomial& _over,
        const expr_polynomial& _under,
        const value&           _root,
        std::size_t            _times,
        std::vector<value>&    _parts
    )
    {
        const expr_polynomial over  = expr_polynomial_moved(_over, _root);
        const expr_polynomial under = expr_polynomial_moved(_under, _root);
        std::vector<value>    series;

        for (std::size_t i = 0; i < _times; ++i)
        {
            value rest = ( (i < over.size()) ? over[i] : value(0) );

            for (std::size_t j = 0; j < i; ++j)
            {
                const std::size_t at = _times + i - j;

                rest = rest - ( series[j] *
                                ( (at < under.size()) ? under[at]
                                                      : value(0) ) );
            }

            series.push_back(rest / under[_times]);
        }

        _parts.assign(series.rbegin(), series.rend());

        return;
    }

    // 2.1.2
    // expr_telescope_sum
    //   function: the sum of _over / _under from _from on, where it is
    // rational: every root of _under rational and none a term's index, the
    // parts of each power cancelling over the roots a whole number apart;
    // written to _sum. With b the greatest of such roots, a part at a = b - d
    // is that at b from d further on: less its first d terms.
    inline bool
    expr_telescope_sum(
        const expr_polynomial& _over,
        const expr_polynomial& _under,
        dj_math_imax           _from,
        value&                 _sum
    )
    {
        std::vector<value> roots;
        dj_math_imax       most = D_CFG_MATH_EXPR_SUM_FOLD_TERMS;

        _sum = value(0);
        most = ( (most == 0) ? 1048576 : most );

        // terms that shrink as 1 / k^2 does or faster
        if ( (_under.size() < _over.size() + 2) ||
             (!expr_polynomial_roots(_under, roots)) )
        {
            return false;
        }

        std::vector<bool> read(roots.size(), false);

        // each class of roots a whole number apart
        for (std::size_t i = 0; i < roots.size(); ++i)
        {
            std::vector<value>        ones;
            std::vector<dj_math_imax> below;
            std::vector<std::size_t>  times;
            dj_math_imax              top   = 0;

            for (std::size_t j = i; j < roots.size(); ++j)
            {
                dj_math_imax d = 0;

                if ( (read[j]) ||
                     (!(roots[j] - roots[i]).to(d)) )
                {
                    continue;
                }

                read[j] = true;

                std::size_t at = 0;

                while ( (at < below.size()) && (below[at] != d) )
                {
                    ++at;
                }

                if (at == below.size())
                {
                    ones.push_back(roots[j]);
                    below.push_back(d);
                    times.push_back(0);
                }

                ++times[at];
                top = ( (d > top) ? d : top );
            }

            std::vector<value> whole;

            for (std::size_t j = 0; j < ones.size(); ++j)
            {
                const dj_math_imax d = top - below[j];
                std::vector<value> parts;

                if (d > most)
                {
                    return false;
                }

                expr_partial_fractions(_over, _under, ones[j], times[j],
                                       parts);

                for (std::size_t s = 0; s < parts.size(); ++s)
                {
                    if (whole.size() <= s)
                    {
                        whole.push_back(value(0));
                    }

                    whole[s] = whole[s] + parts[s];

                    // the first d terms, at the greatest root
                    for (dj_math_imax k = 0; k < d; ++k)
                    {
                        const value gap = value(_from + k) -
                                          (ones[j] + value(d));

                        _sum = _sum - (parts[s] / expr_whole_power(
                            gap, static_cast<dj_math_imax>(s + 1)));
                    }
                }
            }

            // what does not cancel has no rational sum
            for (std::size_t s = 0; s < whole.size(); ++s)
            {
                if (whole[s] != value(0))
                {
                    return false;
                }
            }
        }

        return true;
    }

NS_END  // internal

// 2.2    Of the body
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_poles_from
    //   function: whether _under is 0 at a whole number from _from on, or may
    // be: a root that is not found.
    inline bool
    expr_poles_from(
        const expr_polynomial& _under,
        dj_math_imax           _from
    )
    {
        std::vector<value> roots;

        if (!expr_polynomial_roots(_under, roots))
        {
            return true;
        }

        for (std::size_t i = 0; i < roots.size(); ++i)
        {
            dj_math_imax whole = 0;

            if ( (!roots[i].is_exact()) ||
                 ( (roots[i].to(whole)) && (whole >= _from) ) )
            {
                return true;
            }
        }

        return false;
    }

    // expr_series_exact
    //   function: whether the sum of _body over _index from _from on is a
    // rational number this header finds, its other variables _bindings'; and
    // if so it, in _out.
    inline bool
    expr_series_exact(
        const expr_term&     _body,
        const std::string&   _index,
        dj_math_imax         _from,
        const expr_bindings& _bindings,
        value&               _out
    )
    {
        const dj_math_imax most = static_cast<dj_math_imax>(1) << 32;
        expr_series_sum    pieces;
        value              sum(0);

        if ( (_from > most)   ||
             (_from < -most)  ||
             (!expr_series_pieces(_body, _index, _bindings, pieces)) )
        {
            return false;
        }

        for (std::size_t i = 0; i < pieces.size(); ++i)
        {
            const expr_series_piece& piece = pieces[i];
            const value              size  = abs(piece.ratio);
            value                    part(0);

            // a term with no value
            if ( (piece.under.empty()) ||
                 (expr_poles_from(piece.under, _from)) )
            {
                return false;
            }

            // nothing, a geometric term, or a rational one
            if (piece.over.empty())
            {
                continue;
            }

            if ( (piece.under.size() == 1) &&
                 (size < value(1)) )
            {
                part = expr_geometric_sum(piece.ratio, piece.over, _from) /
                       piece.under[0];
            }
            else if ( (piece.ratio != value(1)) ||
                      (!expr_telescope_sum(piece.over, piece.under, _from,
                                           part)) )
            {
                return false;
            }

            sum = sum + part;
        }

        _out = sum;

        return _out.is_exact();
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_SERIES_EXACT 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_SERIES_EXACT_HPP
