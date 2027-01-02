/*******************************************************************************
* djinterp [math]                                                 limit_form.hpp
*
* The forms a symbolic limit computes in (limit_exact.hpp), and an
* antiderivative is found in (antiderivative_form.hpp): sums of products, each
* with an exact rational coefficient, in one order, so that two equal ones are
* the same and a sum that cancels is nothing.
*   A FORM is a sum of products q exp(a) K1^p1 K2^p2 ...: q a rational number
* not 0; exp(a) the product's one exponential, a a form, so that exp(u)
* exp(-u) is 1; and each K one of the kernels, to a rational power. No product
* is there twice, but for its coefficient.
*   A KERNEL is what no rule takes further: the variable a limit is taken in,
* which grows without bound; a part of the term that does not read it, a
* variable of the caller's or a number that is not exact; a prime number, to a
* power between 0 and 1; pi; the imaginary unit, to the first; a logarithm, a
* sine, a cosine or an arctangent of a form; a sum, to a power that is no
* whole number from 1, its common factors taken out; what x! has beyond x^x
* e^-x sqrt(2 pi x), Stirling's series; and a part that swings without end but
* is bounded, as sin(x) does. An antiderivative's have besides the hyperbolic
* sine and cosine of a form, the sign of one, and an inverse function's call.
*   EACH ONCE. A kernel is kept once, and so is an exponential's argument: two
* that are alike are one, by its place in a list. Where functions stand in one
* another a part may be held twice at each step, as sinh(t) holds t in two
* exponentials, and 60 of them hold it 2^60 times; what is asked of a form goes
* into each kernel and each argument once, and what stays as it is, whether it
* varies, its value, is kept with it (S810).
*   WHAT IS KNOWN. A form of numbers alone has a value, in pairs of doubles
* (pair.hpp) or where they do not hold in long double, and an estimate of its
* error: it is not 0 where the value is well above that. One that is 0 by a
* rule no form knows is neither, and what asks gets no answer rather than a
* wrong one.
*   STEPS. Step 27 (4c), its fourth part, by the owner's rulings of
* 2026.12.22 on S714, made this header; step 28 (4d) had an antiderivative's
* forms share it.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: limit_exact.hpp computes in it, and
* antiderivative_form.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The steps a limit may
* take, which it counts, are expr_limit_options' (summation_options.hpp).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/limit_form.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FORM
    --------
    1.  Its parts
         1.  expr_form
             expr_form_argument
             expr_form_factor
             expr_form_product
         2.  expr_form_order
             expr_form_before
         3.  expr_form_mark
    2.  A kernel
         1.  expr_form_number
         2.  expr_form_kernel
2.  THEIR ARITHMETIC
    ----------------
    1.  expr_forms
*/

#ifndef DJINTERP_MATH_EXPR_LIMIT_FORM_HPP
#define DJINTERP_MATH_EXPR_LIMIT_FORM_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>          // std::exp, std::ldexp, std::log, ...
#include <cstddef>        // std::size_t, std::ptrdiff_t
#include <deque>          // std::deque
#include <memory>         // std::shared_ptr, std::make_shared
#include <unordered_map>  // std::unordered_multimap
#include <utility>        // std::make_pair, std::pair
#include <vector>         // std::vector
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax, dj_rational
#include "../math_common.hpp"          // NS_MATH
#include "../value.hpp"                // value
#include "./arithmetic.hpp"            // expr_whole_power, expr_gcd
#include "./memory_reserve.hpp"        // expr_memory_reserve
#include "./operator.hpp"              // expr_op, expr_op_kind
#include "./pair.hpp"                  // expr_pair, expr_work
#include "./pair_function.hpp"         // expr_pair_exp, ...
#include "./term.hpp"                  // expr_term


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  THE FORM
//==============================================================================

// 1.1    Its parts
//------------------------------------------------------------------------------
    // 1.1.1
    // expr_form, expr_form_argument, expr_form_factor, expr_form_product
    //   structs: a sum of products, in expr_form_order's order, none for 0; an
    // exponential's argument, one of all that are alike (expr_forms), by its
    // place in their list, and what it holds: another, and kernels that vary,
    // are open or swing; a kernel, by its place in expr_forms' list, to a
    // rational power not 0; and a product: its coefficient, not 0; its
    // exponential's argument, null for none; and its factors, by their
    // kernels' places.
    struct expr_form_argument;

    struct expr_form_factor
    {
        std::size_t kernel;
        value       power;
    };

    struct expr_form_product
    {
        value                                     coefficient;
        std::shared_ptr<const expr_form_argument> exponent;
        std::vector<expr_form_factor>             factors;

        // a number.
        explicit expr_form_product(
            const value& _coefficient
        )
            : coefficient(_coefficient),
              exponent(),
              factors()
        {}
    };

    struct expr_form
    {
        std::vector<expr_form_product> products;

        // 0.
        expr_form()
            : products()
        {}

        // whether it is 0
        bool
        empty() const
        {
            return products.empty();
        }
    };

    struct expr_form_argument
        : expr_form
    {
        std::size_t place;
        std::size_t mark;
        bool        nested;
        bool        varies;
        bool        open;
        bool        swings;

        // _form, alone.
        explicit expr_form_argument(
            const expr_form& _form
        )
            : expr_form(_form),
              place(0),
              mark(0),
              nested(false),
              varies(false),
              open(false),
              swings(false)
        {}
    };

    // 1.1.2
    // expr_form_order
    //   function: -1, 0 or 1 as _a comes before _b, is it, or comes after it:
    // of two products, by their factors and their exponentials, and with
    // _whole by their coefficients too; of two forms, by their products. An
    // order to keep forms in, not one of their values.
    inline int
    expr_form_order(
        const expr_form& _a,
        const expr_form& _b
    );

    inline int
    expr_form_order(
        const value& _a,
        const value& _b
    )
    {
        return ( (_a == _b) ? 0 : ( (_a < _b) ? -1 : 1 ) );
    }

    inline int
    expr_form_order(
        const expr_form_product& _a,
        const expr_form_product& _b,
        bool                     _whole
    )
    {
        const std::size_t n = _a.factors.size();
        const std::size_t m = _b.factors.size();

        // the factors, one by one
        for (std::size_t i = 0; ( (i < n) && (i < m) ); ++i)
        {
            const std::size_t a = _a.factors[i].kernel;
            const std::size_t b = _b.factors[i].kernel;

            if (a != b)
            {
                return ( (a < b) ? -1 : 1 );
            }

            const int power = expr_form_order(_a.factors[i].power,
                                              _b.factors[i].power);

            if (power != 0)
            {
                return power;
            }
        }

        if (n != m)
        {
            return ( (n < m) ? -1 : 1 );
        }

        // the exponentials, none before one; one pointer where two are alike
        if ( (!_a.exponent) || (!_b.exponent) )
        {
            if ( (_a.exponent) || (_b.exponent) )
            {
                return ( (_a.exponent) ? 1 : -1 );
            }
        }
        else if (_a.exponent != _b.exponent)
        {
            const int exponent = expr_form_order(*_a.exponent, *_b.exponent);

            if (exponent != 0)
            {
                return exponent;
            }
        }

        return ( (_whole) ? expr_form_order(_a.coefficient, _b.coefficient)
                          : 0 );
    }

    inline int
    expr_form_order(
        const expr_form& _a,
        const expr_form& _b
    )
    {
        const std::size_t n = _a.products.size();
        const std::size_t m = _b.products.size();

        if (n != m)
        {
            return ( (n < m) ? -1 : 1 );
        }

        for (std::size_t i = 0; i < n; ++i)
        {
            const int order = expr_form_order(_a.products[i],
                                              _b.products[i],
                                              true);

            if (order != 0)
            {
                return order;
            }
        }

        return 0;
    }

    // expr_form_before
    //   struct: expr_form_order as a std::map's comparison.
    struct expr_form_before
    {
        bool
        operator()(
            const expr_form& _a,
            const expr_form& _b
        ) const
        {
            return (expr_form_order(_a, _b) < 0);
        }
    };

    // 1.1.3
    // expr_form_mark
    //   functions: _seed with a number mixed into it, a rational one, or a
    // form: alike of those alike, and seldom so of others, so that one is found
    // among many without comparing each.
    inline std::size_t
    expr_form_mark(
        std::size_t  _seed,
        dj_math_umax _x
    )
    {
        // 2^64 over the golden ratio, whose multiples lie far apart
        const dj_math_umax mixed =
            (static_cast<dj_math_umax>(_seed) ^ _x) * 0x9E3779B97F4A7C15u;

        return static_cast<std::size_t>(mixed ^ (mixed >> 29));
    }

    inline std::size_t
    expr_form_mark(
        std::size_t  _seed,
        const value& _x
    )
    {
        dj_rational q = { 0, 1 };

        // one a word does not hold is as any other such
        static_cast<void>(_x.to(q));

        return expr_form_mark(
            expr_form_mark(_seed, static_cast<dj_math_umax>(q.num)),
            static_cast<dj_math_umax>(q.den));
    }

    inline std::size_t
    expr_form_mark(
        std::size_t      _seed,
        const expr_form& _x
    )
    {
        for (std::size_t i = 0; i < _x.products.size(); ++i)
        {
            const expr_form_product& product = _x.products[i];

            _seed = expr_form_mark(_seed, product.coefficient);

            if (product.exponent)
            {
                _seed = expr_form_mark(_seed, static_cast<dj_math_umax>(
                                                  product.exponent->mark));
            }

            for (std::size_t j = 0; j < product.factors.size(); ++j)
            {
                _seed = expr_form_mark(
                    expr_form_mark(_seed, static_cast<dj_math_umax>(
                                              product.factors[j].kernel)),
                    product.factors[j].power);
            }
        }

        return _seed;
    }

// 1.2    A kernel
//------------------------------------------------------------------------------
    // 1.2.1
    // expr_form_number
    //   type and functions: what a form's value is computed in, a pair of
    // doubles, or long double where a pair does not hold; and its functions.
#if D_INTERNAL_MATH_EXPR_PAIRS
    typedef expr_pair expr_form_number;

    inline expr_form_number
    expr_form_exp(
        const expr_form_number& _x
    )
    {
        return expr_pair_exp(_x);
    }

    inline expr_form_number
    expr_form_log(
        const expr_form_number& _x
    )
    {
        return expr_pair_log(_x);
    }

    inline expr_form_number
    expr_form_atan(
        const expr_form_number& _x
    )
    {
        return expr_pair_atan2(_x, expr_pair(1.0));
    }

    inline expr_form_number
    expr_form_circular(
        const expr_form_number& _x,
        bool                    _cosine
    )
    {
        expr_pair sine;
        expr_pair cosine;

        expr_pair_sin_cos(_x, sine, cosine);

        return ( (_cosine) ? cosine : sine );
    }

    inline expr_form_number
    expr_form_power(
        const expr_form_number& _x,
        const expr_form_number& _y
    )
    {
        return expr_pair_pow(_x, _y);
    }

    inline expr_form_number
    expr_form_value(
        const value& _x
    )
    {
        return expr_pair_of_value(_x);
    }

    inline expr_form_number
    expr_form_pi()
    {
        return expr_pair_of(3.141592653589793, 1.2246467991473532e-16);
    }
#else
    typedef long double expr_form_number;

    inline expr_form_number
    expr_form_exp(
        const expr_form_number& _x
    )
    {
        return std::exp(_x);
    }

    inline expr_form_number
    expr_form_log(
        const expr_form_number& _x
    )
    {
        return std::log(_x);
    }

    inline expr_form_number
    expr_form_atan(
        const expr_form_number& _x
    )
    {
        return std::atan(_x);
    }

    inline expr_form_number
    expr_form_circular(
        const expr_form_number& _x,
        bool                    _cosine
    )
    {
        return ( (_cosine) ? std::cos(_x) : std::sin(_x) );
    }

    inline expr_form_number
    expr_form_power(
        const expr_form_number& _x,
        const expr_form_number& _y
    )
    {
        return std::pow(_x, _y);
    }

    inline expr_form_number
    expr_form_value(
        const value& _x
    )
    {
        long double x = 0.0L;

        static_cast<void>(_x.to(x));

        return x;
    }

    inline expr_form_number
    expr_form_pi()
    {
        return 3.14159265358979323846264338327950288L;
    }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

    // 1.2.2
    // expr_form_kind, expr_form_kernel
    //   enum and struct: which kernel one is; and one: its form, a function's
    // argument or a sum; its prime, its place among the parts given, or which
    // function it is; the term it is written as, where no rule writes it;
    // whether it varies with the limit's variable; whether it holds a part
    // whose value is not known; whether it swings, bounded; whether it is a
    // real number, and one above 0, near the limit; which variable it is of;
    // and its value, where it has one. The hyperbolic functions, a sign and a
    // call are an antiderivative's alone (antiderivative_form.hpp).
    enum class expr_form_kind
    {
        variable,  // the limit's own, growing without bound
        given,     // a part that does not read it
        prime,     // a prime number
        pi,        // pi
        unit,      // im
        log,       // log(form)
        sine,      // sin(form)
        cosine,    // cos(form)
        atan,      // atan(form)
        sinh,      // sinh(form)
        cosh,      // cosh(form)
        sign,      // sign(form), of a real number
        call,      // another function of form, by its number
        sum,       // form, of more products than one, or that is no
                   // product of parts above 0
        packed,    // form, a number of many products, taken as one
        stirling,  // log(form!) less its three great terms
        swinging   // bounded, and of no limit
    };

    struct expr_form_kernel
    {
        expr_form_kind   kind;
        expr_form        form;
        dj_math_imax     number;
        expr_term        term;
        bool             varies;
        bool             open;
        bool             swings;
        bool             real;
        bool             positive;
        std::size_t      scope;
        expr_form_number value;
        long double      slack;

        explicit expr_form_kernel(
            expr_form_kind _kind
        )
            : kind(_kind),
              form(),
              number(0),
              term(),
              varies(false),
              open(false),
              swings(false),
              real(true),
              positive(false),
              scope(0),
              value(),
              slack(1.0L)
        {}
    };


//==============================================================================
// 2.  THEIR ARITHMETIC
//==============================================================================

    // 2.1
    // expr_forms
    //   class: the kernels of one limit's forms, and the forms' arithmetic: +
    // - *, whole powers, a rational number's rational power; what a form
    // holds; its value; and itself as a term. A coefficient past the value
    // layer's exact numbers, or more steps than were allowed, refuses the
    // limit: refused() is then true, and an answer to be read no more.
    class expr_forms
    {
    public:
        // _steps, the most products made; 0 for any number.
        explicit expr_forms(
            std::size_t _steps
        )
            : m_kernels(),
              m_places(),
              m_arguments(),
              m_argument_places(),
              m_values(),
              m_sizes(),
              m_most(_steps),
              m_steps(0),
              m_refused(false),
              m_roots(false),
              m_scope(0)
        {
            expr_form_kernel variable(expr_form_kind::variable);
            expr_form_kernel pi(expr_form_kind::pi);

            variable.varies   = true;
            variable.positive = true;
            pi.positive       = true;
            pi.value          = expr_form_pi();
            m_kernels.push_back(variable);
            m_kernels.push_back(pi);

            // im: a number of no sign, whose value is never asked
            expr_form_kernel unit(expr_form_kind::unit);

            unit.open = true;
            unit.real = false;
            m_kernels.push_back(unit);
        }

        // variable_is
        //   the variable as an antiderivative takes it, in place of a limit's,
        // which grows without bound: the term it is written as, and whether
        // it is a real number, and one above 0.
        void
        variable_is(
            const expr_term& _term,
            bool             _real,
            bool             _positive
        )
        {
            m_kernels[0].term     = _term;
            m_kernels[0].real     = _real;
            m_kernels[0].positive = _positive;

            return;
        }

        // refused, refuse, steps
        //   whether no answer is to be had; that it is so; and the products
        // made so far.
        bool
        refused() const
        {
            return m_refused;
        }

        expr_form
        refuse()
        {
            m_refused = true;

            return expr_form();
        }

        std::size_t
        steps() const
        {
            return m_steps;
        }

        const expr_form_kernel&
        kernel(
            std::size_t _i
        ) const
        {
            return m_kernels[_i];
        }

        // ---- made of parts ---------------------------------------------

        // number, ratio, variable, pi, imaginary, of_kernel, of_exponential
        //   a rational number; the limit's variable; pi; im; a kernel to a
        // power; and e to a form, of one product.
        expr_form
        number(
            const value& _x
        )
        {
            expr_form made;

            // past the exact numbers
            if (!_x.is_exact())
            {
                return refuse();
            }

            if (_x != value(0))
            {
                made.products.push_back(expr_form_product(_x));
            }

            return made;
        }

        expr_form
        ratio(
            dj_math_imax _p,
            dj_math_imax _q
        )
        {
            return number(value::ratio(_p, _q));
        }

        expr_form
        variable()
        {
            return of_kernel(0, value(1));
        }

        expr_form
        pi()
        {
            return of_kernel(1, value(1));
        }

        expr_form
        imaginary()
        {
            return of_kernel(2, value(1));
        }

        expr_form
        of_kernel(
            std::size_t  _kernel,
            const value& _power
        )
        {
            const expr_form_factor factor = { _kernel, _power };
            expr_form_product      product(value(1));

            product.factors.push_back(factor);

            return normal(product);
        }

        expr_form
        of_exponential(
            const expr_form& _exponent
        )
        {
            expr_form_product product(value(1));

            if (!_exponent.empty())
            {
                product.exponent = argument(_exponent);
            }

            return of_product(product);
        }

        expr_form
        of_product(
            const expr_form_product& _product
        ) const
        {
            expr_form made;

            made.products.push_back(_product);

            return made;
        }

        // place
        //   the kernel _made's place in the list, one like it there already or
        // itself, added.
        std::size_t
        place(
            const expr_form_kernel& _made
        )
        {
            const std::size_t mark = expr_form_mark(
                expr_form_mark(static_cast<std::size_t>(_made.kind),
                               static_cast<dj_math_umax>(_made.number)),
                _made.form);
            const std::pair<place_of_mark, place_of_mark> alike =
                m_places.equal_range(mark);

            for (place_of_mark at = alike.first; at != alike.second; ++at)
            {
                const std::size_t i    = at->second;
                expr_form_kernel& kept = m_kernels[i];

                if ( (kept.kind == _made.kind)                       &&
                     (kept.number == _made.number)                   &&
                     ( (!_made.varies) || (kept.scope == m_scope) )  &&
                     (expr_form_order(kept.form, _made.form) == 0) )
                {
                    kept.positive = ( (kept.positive) || (_made.positive) );

                    return i;
                }
            }

            m_kernels.push_back(_made);
            m_kernels.back().scope = m_scope;
            m_places.insert(std::make_pair(mark, m_kernels.size() - 1));

            return (m_kernels.size() - 1);
        }

        // argument
        //   _form as the argument of an exponential: one like it there already
        // or itself, added; so that no walk compares two alike, and what is
        // asked of each is worked out once.
        std::shared_ptr<const expr_form_argument>
        argument(
            const expr_form& _form
        )
        {
            const std::size_t mark = expr_form_mark(0, _form);
            const std::pair<place_of_mark, place_of_mark> alike =
                m_argument_places.equal_range(mark);

            for (place_of_mark at = alike.first; at != alike.second; ++at)
            {
                if (expr_form_order(*m_arguments[at->second], _form) == 0)
                {
                    return m_arguments[at->second];
                }
            }

            const std::shared_ptr<expr_form_argument> made =
                std::make_shared<expr_form_argument>(_form);
            long double                               size = 0.0L;

            made->place  = m_arguments.size();
            made->mark   = mark;
            made->varies = varies(_form);
            made->open   = open(_form);
            made->swings = swings(_form);

            for (std::size_t i = 0; i < _form.products.size(); ++i)
            {
                made->nested = ( (made->nested) ||
                                 (_form.products[i].exponent) );
            }

            m_values.push_back(( (made->varies) || (made->open) )
                                   ? expr_form_value(value(0))
                                   : value_of(_form, size));
            m_sizes.push_back(size);
            m_arguments.push_back(made);
            m_argument_places.insert(std::make_pair(mark, made->place));

            return made;
        }

        // prime
        //   the kernel of a prime number, or of a whole number not taken apart.
        std::size_t
        prime(
            dj_math_imax _p
        )
        {
            expr_form_kernel made(expr_form_kind::prime);

            made.number   = _p;
            made.positive = true;
            made.value    = expr_form_value(value(_p));

            return place(made);
        }

        // ---- arithmetic ------------------------------------------------

        // plus, minus, scaled, times
        //   _a + _b, _a - _b, _x _a and _a _b.
        expr_form
        plus(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            expr_form   sum;
            std::size_t i = 0;
            std::size_t j = 0;

            // two lists in one order, merged
            while ( (i < _a.products.size()) || (j < _b.products.size()) )
            {
                const int order =
                    ( (i == _a.products.size())
                          ? 1
                          : ( (j == _b.products.size())
                                  ? -1
                                  : expr_form_order(_a.products[i],
                                                    _b.products[j],
                                                    false) ) );

                if (order != 0)
                {
                    sum.products.push_back( (order < 0) ? _a.products[i++]
                                                        : _b.products[j++] );

                    continue;
                }

                expr_form_product both = _a.products[i++];

                both.coefficient = both.coefficient +
                                   _b.products[j++].coefficient;

                if (!both.coefficient.is_exact())
                {
                    return refuse();
                }

                if (both.coefficient != value(0))
                {
                    sum.products.push_back(both);
                }
            }

            return (count(sum.products.size())) ? sum : refuse();
        }

        expr_form
        scaled(
            const expr_form& _a,
            const value&     _x
        )
        {
            expr_form made = _a;

            if (_x == value(0))
            {
                return expr_form();
            }

            for (std::size_t i = 0; i < made.products.size(); ++i)
            {
                made.products[i].coefficient =
                    made.products[i].coefficient * _x;

                if (!made.products[i].coefficient.is_exact())
                {
                    return refuse();
                }
            }

            return made;
        }

        expr_form
        minus(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            return plus(_a, scaled(_b, value(-1)));
        }

        expr_form
        times(
            const expr_form& _a,
            const expr_form& _b
        )
        {
            expr_form product;

            for (std::size_t i = 0; ( (!m_refused) &&
                                      (i < _a.products.size()) ); ++i)
            {
                for (std::size_t j = 0; ( (!m_refused) &&
                                          (j < _b.products.size()) ); ++j)
                {
                    product = plus(product,
                                   product_of(_a.products[i],
                                              _b.products[j]));
                }
            }

            return product;
        }

        // times_kernel
        //   _a times the kernel _i to the power _q, added to the power each
        // product has of it: a sum beneath is there no more, where one
        // multiplied out would not be known for it.
        expr_form
        times_kernel(
            const expr_form& _a,
            std::size_t      _i,
            const value&     _q
        )
        {
            expr_form made;

            for (std::size_t i = 0; ( (!m_refused) &&
                                      (i < _a.products.size()) ); ++i)
            {
                expr_form_product product = _a.products[i];
                std::size_t       at      = 0;

                while ( (at < product.factors.size()) &&
                        (product.factors[at].kernel < _i) )
                {
                    ++at;
                }

                if ( (at == product.factors.size()) ||
                     (product.factors[at].kernel != _i) )
                {
                    const expr_form_factor factor = { _i, value(0) };

                    product.factors.insert(product.factors.begin() +
                                               static_cast<std::ptrdiff_t>(at),
                                           factor);
                }

                product.factors[at].power = product.factors[at].power + _q;

                if (!product.factors[at].power.is_exact())
                {
                    return refuse();
                }

                made = plus(made, normal(product));
            }

            return made;
        }

        // whole_power
        //   _a to the power _n, 0 or more, multiplied out.
        expr_form
        whole_power(
            const expr_form& _a,
            dj_math_imax     _n
        )
        {
            expr_form power = number(value(1));

            for (dj_math_imax i = 0; ( (!m_refused) && (i < _n) ); ++i)
            {
                power = times(power, _a);
            }

            return power;
        }

        // number_power
        //   _x to the power _q, _x above 0: its primes', each to a power from
        // 0 to 1.
        expr_form
        number_power(
            const value& _x,
            const value& _q
        )
        {
            expr_form_product power(value(1));

            if (!add_primes(_x, _q, power))
            {
                return refuse();
            }

            return normal(power);
        }

        // primes_of
        //   the primes of the whole number _n above 0 and the times each
        // divides it; what is left past 4,096 as one.
        void
        primes_of(
            dj_math_imax               _n,
            std::vector<dj_math_imax>& _primes,
            std::vector<dj_math_imax>& _times
        ) const
        {
            for (dj_math_imax p = 2; ( (p <= 4096) && (p <= _n / p) ); ++p)
            {
                dj_math_imax times = 0;

                while (_n % p == 0)
                {
                    _n /= p;
                    ++times;
                }

                if (times != 0)
                {
                    _primes.push_back(p);
                    _times.push_back(times);
                }
            }

            if (_n > 1)
            {
                _primes.push_back(_n);
                _times.push_back(1);
            }

            return;
        }

        // ---- what a form holds -----------------------------------------

        // rational
        //   whether _a is a rational number, written to _x.
        bool
        rational(
            const expr_form& _a,
            value&           _x
        ) const
        {
            // 0
            if (_a.empty())
            {
                _x = value(0);

                return true;
            }

            if ( (_a.products.size() != 1)  ||
                 (_a.products[0].exponent)  ||
                 (!_a.products[0].factors.empty()) )
            {
                return false;
            }

            _x = _a.products[0].coefficient;

            return true;
        }

        // new_to
        //   whether a walk that keeps _seen has not been to the kernel at
        // _kernel, or to _argument, which it now has. A walk goes into each
        // once: a term of n functions, each of the last one twice, has 2^n ways
        // down, and n of them. An argument that holds no other is not kept: to
        // go there again is as soon done.
        static bool
        new_to(
            std::vector<bool>& _seen,
            std::size_t        _kernel
        )
        {
            return new_at(_seen, 2 * _kernel);
        }

        static bool
        new_to(
            std::vector<bool>&        _seen,
            const expr_form_argument& _argument
        )
        {
            return ( (!_argument.nested) ||
                     (new_at(_seen, (2 * _argument.place) + 1)) );
        }

        static bool
        new_at(
            std::vector<bool>& _seen,
            std::size_t        _at
        )
        {
            if (_at >= _seen.size())
            {
                _seen.resize(_at + 1, false);
            }

            const bool is_new = !_seen[_at];

            _seen[_at] = true;

            return is_new;
        }

        // varies, open, swings, real
        //   whether _a varies with the limit's variable; holds a part whose
        // value is not known; swings; and is a real number.
        bool
        varies(
            const expr_form& _a
        ) const
        {
            return any(_a, &expr_form_kernel::varies,
                       &expr_form_argument::varies);
        }

        bool
        open(
            const expr_form& _a
        ) const
        {
            return any(_a, &expr_form_kernel::open,
                       &expr_form_argument::open);
        }

        bool
        swings(
            const expr_form& _a
        ) const
        {
            return any(_a, &expr_form_kernel::swings,
                       &expr_form_argument::swings);
        }

        bool
        real(
            const expr_form& _a
        ) const
        {
            std::vector<bool> seen;

            return real(_a, seen);
        }

        bool
        real(
            const expr_form&   _a,
            std::vector<bool>& _seen
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent)                  &&
                     (new_to(_seen, *product.exponent))  &&
                     (!real(*product.exponent, _seen)) )
                {
                    return false;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    if (!m_kernels[product.factors[j].kernel].real)
                    {
                        return false;
                    }
                }
            }

            return true;
        }

        // value_of
        //   the value of _a, which neither varies nor is open; and how far
        // off it may be, in _size, in roundings of 1: each product's
        // magnitude times its parts' own slack.
        expr_form_number
        value_of(
            const expr_form& _a,
            long double&     _size
        ) const
        {
            typedef expr_work<expr_form_number> work;

            expr_form_number sum = expr_form_value(value(0));

            _size = 0.0L;

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];
                expr_form_number         x       =
                    expr_form_value(product.coefficient);
                long double              slack   = 1.0L;

                // an error of the argument is the exponential's, relatively
                if (product.exponent)
                {
                    x      = x * expr_form_exp(
                                     m_values[product.exponent->place]);
                    slack += m_sizes[product.exponent->place];
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    const expr_form_kernel& of    =
                        m_kernels[product.factors[j].kernel];
                    const expr_form_number  power =
                        expr_form_value(product.factors[j].power);

                    x      = x * expr_form_power(of.value, power);
                    slack += of.slack * (1.0L + work::size(power));
                }

                sum    = sum + x;
                _size += work::size(x) * slack;
            }

            return sum;
        }

        // sign_of_number
        //   the sign of _a, which neither varies nor is open: -1 or 1 where
        // its value is well above its error; 0 where it is not, which says
        // nothing.
        int
        sign_of_number(
            const expr_form& _a
        ) const
        {
            typedef expr_work<expr_form_number> work;

            long double            size  = 0.0L;
            const expr_form_number x     = value_of(_a, size);
            const long double      least =
                size * std::ldexp(1.0L, -((work::digits * 2) / 3));

            return ( ( (work::finite(x)) && (work::size(x) > least) )
                         ? ( (x < expr_form_value(value(0))) ? -1 : 1 )
                         : 0 );
        }

        // packed
        //   _a, or where it is a number of more than 6 products, and one that
        // is not 0, it as one kernel, so that products of such do not grow.
        expr_form
        packed(
            const expr_form& _a
        )
        {
            typedef expr_work<expr_form_number> work;

            if ( (_a.products.size() <= 6)  ||
                 (varies(_a))               ||
                 (open(_a)) )
            {
                return _a;
            }

            const int way = sign_of_number(_a);

            if (way == 0)
            {
                return _a;
            }

            expr_form_kernel made(expr_form_kind::packed);
            long double      size = 0.0L;

            made.form     = scaled(_a, value(way));
            made.value    = value_of(made.form, size);
            made.slack    = 1.0L + (size / work::size(made.value));
            made.real     = real(_a);
            made.positive = made.real;

            return scaled(of_kernel(place(made), value(1)), value(way));
        }

        // cleared
        //   _a with the sums it divides by multiplied out: 0 where _a is, by
        // the rules of fractions.
        expr_form
        cleared(
            expr_form _a
        )
        {
            const std::size_t most = m_steps + 20000;

            // as many products as a short sum's may need, and no more
            for (int round = 0; ( (!m_refused) && (round < 16) &&
                                  (m_steps < most) ); ++round)
            {
                std::size_t  at = 0;
                dj_math_imax n  = 0;

                // the first sum in a denominator, and its greatest power
                for (std::size_t i = 0; i < _a.products.size(); ++i)
                {
                    const std::vector<expr_form_factor>& factors =
                        _a.products[i].factors;

                    for (std::size_t j = 0; j < factors.size(); ++j)
                    {
                        const expr_form_factor& factor = factors[j];
                        dj_math_imax            power  = 0;

                        if ( (is_sum(m_kernels[factor.kernel]))     &&
                             (factor.power < value(0))              &&
                             ( (n == 0) || (factor.kernel == at) )  &&
                             ((-factor.power).to(power)) )
                        {
                            at = factor.kernel;
                            n  = ( (power > n) ? power : n );
                        }
                    }
                }

                // none: the numbers packed, taken apart
                if (n == 0)
                {
                    const expr_form whole = unpacked(_a);

                    if (expr_form_order(whole, _a) == 0)
                    {
                        break;
                    }

                    _a = whole;

                    continue;
                }

                _a = times_kernel(_a, at, value(n));
            }

            return _a;
        }

        // ---- as a term -------------------------------------------------

        // term_of
        //   _a, which does not vary, as a term of the language.
        expr_term
        term_of(
            const expr_form& _a
        ) const
        {
            expr_term sum;
            expr_form rest;

            if (_a.empty())
            {
                return expr_number(value(0));
            }

            // a sum of whole numbers' logarithms: one logarithm
            if (one_logarithm(_a, sum))
            {
                return sum;
            }

            // the products above 0 first, so that none begins with a minus
            // where one need not; an antiderivative's plain number after the
            // others of its sign
            for (int round = 0; round < 4; ++round)
            {
                const int below = round / 2;

                for (std::size_t i = 0; i < _a.products.size(); ++i)
                {
                    expr_form_product product = _a.products[i];
                    const bool        last    =
                        ( (m_roots) && (product.factors.empty()) &&
                          (!product.exponent) );

                    if ( ( (product.coefficient < value(0)) != (below == 1) ) ||
                         (last != (round % 2 == 1)) )
                    {
                        continue;
                    }

                    if (sum.empty())
                    {
                        sum = term_of(product);

                        continue;
                    }

                    product.coefficient = ( (below == 1)
                                                ? -product.coefficient
                                                : product.coefficient );
                    sum                 = expr_application(
                        expr_op( (below == 1) ? expr_op_kind::sub
                                              : expr_op_kind::add ),
                        sum,
                        term_of(product));
                }
            }

            return sum;
        }

    protected:
        // ---- a function's kernel ---------------------------------------

        // function
        //   the kernel _kind of _a, _number its own number, to the first
        // power; its value where _a has one, and the kernel a rule for it.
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

            function_value(made);

            return of_kernel(place(made), value(1));
        }

        // function_value
        //   the value of the kernel _made, of its form's, and its slack: the
        // argument's error times the function's slope, over its value; none
        // where the form varies or is open, and a call then open too.
        void
        function_value(
            expr_form_kernel& _made
        )
        {
            typedef expr_work<expr_form_number> work;

            if ( (_made.varies) || (_made.open) ||
                 (_made.kind == expr_form_kind::call) )
            {
                _made.open = ( (_made.open) || (!_made.varies) );

                return;
            }

            long double            size = 0.0L;
            const expr_form_number x    = value_of(_made.form, size);
            const expr_form_number half = expr_form_value(value::ratio(1, 2));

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
                case expr_form_kind::sinh:
                    _made.value = (expr_form_exp(x) - expr_form_exp(-x)) *
                                  half;
                    size        = size * (1.0L + work::size(_made.value));
                    break;
                case expr_form_kind::cosh:
                    _made.value = (expr_form_exp(x) + expr_form_exp(-x)) *
                                  half;
                    size        = size * work::size(_made.value);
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

        // inverse_known
        //   whether _a, a number above 0, is the tangent of a multiple of pi
        // over 12 or over 8, or with _sine the sine of one over 12; and that
        // multiple, to _out.
        bool
        inverse_known(
            const expr_form& _a,
            bool             _sine,
            expr_form&       _out
        )
        {
            // the angle over pi, and a root and another, over a number
            static const struct
            {
                bool         sine;
                dj_math_imax num;
                dj_math_imax den;
                dj_math_imax roots[2];
                dj_math_imax times;  // the second's
                dj_math_imax over;
            } known[] = { { false, 1, 12, { 4, 3 }, -1, 1 },
                          { false, 1, 8,  { 2, 1 }, -1, 1 },
                          { false, 1, 6,  { 3, 1 }, 0,  3 },
                          { false, 1, 4,  { 1, 1 }, 0,  1 },
                          { false, 1, 3,  { 3, 1 }, 0,  1 },
                          { false, 3, 8,  { 2, 1 }, 1,  1 },
                          { false, 5, 12, { 4, 3 }, 1,  1 },
                          { true,  1, 12, { 6, 2 }, -1, 4 },
                          { true,  1, 6,  { 1, 1 }, 0,  2 },
                          { true,  1, 4,  { 2, 1 }, 0,  2 },
                          { true,  1, 3,  { 3, 1 }, 0,  2 },
                          { true,  5, 12, { 6, 2 }, 1,  4 },
                          { true,  1, 2,  { 1, 1 }, 0,  1 } };

            if ( (varies(_a)) || (open(_a)) || (_a.products.size() > 4) )
            {
                return false;
            }

            for (std::size_t i = 0; i < sizeof(known) / sizeof(known[0]); ++i)
            {
                if (known[i].sine != _sine)
                {
                    continue;
                }

                const value     half  = value::ratio(1, 2);
                const expr_form first =
                    number_power(value(known[i].roots[0]), half);
                const expr_form gap   = minus(
                    _a,
                    scaled(plus(first,
                                scaled(number_power(value(known[i].roots[1]),
                                                    half),
                                       value(known[i].times))),
                           value::ratio(1, known[i].over)));

                // 0 by its form, or by the rules of fractions
                if ( (gap.empty()) ||
                     ( (sign_of_number(gap) == 0) &&
                       (cleared(gap).empty()) ) )
                {
                    _out = scaled(pi(), value::ratio(known[i].num,
                                                     known[i].den));

                    return !m_refused;
                }
            }

            return false;
        }

        // is_sum, unpacked
        //   whether a kernel is a sum's; and _a with each number packed in it
        // to a whole power from 1 multiplied out.
        static bool
        is_sum(
            const expr_form_kernel& _kernel
        )
        {
            return ( (_kernel.kind == expr_form_kind::sum) ||
                     (_kernel.kind == expr_form_kind::packed) );
        }

        expr_form
        unpacked(
            const expr_form& _a
        )
        {
            expr_form sum;

            for (std::size_t i = 0; ( (!m_refused) &&
                                      (i < _a.products.size()) ); ++i)
            {
                expr_form_product product = _a.products[i];
                expr_form         by      = number(value(1));

                for (std::size_t j = 0; j < product.factors.size(); )
                {
                    const expr_form_kernel& of =
                        m_kernels[product.factors[j].kernel];
                    dj_math_imax            n  = 0;

                    if ( (of.kind == expr_form_kind::packed)  &&
                         (product.factors[j].power.to(n))     &&
                         (n > 0)                              &&
                         (n < 9) )
                    {
                        by = times(by, whole_power(of.form, n));
                        product.factors.erase(
                            product.factors.begin() +
                            static_cast<std::ptrdiff_t>(j));
                    }
                    else
                    {
                        ++j;
                    }
                }

                sum = plus(sum, times(of_product(product), by));
            }

            return sum;
        }

        // count
        //   _n products made: whether as many are allowed, and there is memory
        // for more.
        bool
        count(
            std::size_t _n
        )
        {
            m_steps  += _n + 1;
            m_refused = ( (m_refused)                              ||
                          ( (m_most != 0) && (m_steps > m_most) )  ||
                          (expr_memory_reserve::is_short()) );

            return !m_refused;
        }

        // any
        //   whether a kernel _a holds has _what, which an argument that holds
        // one has as _held.
        bool
        any(
            const expr_form&          _a,
            bool expr_form_kernel::*  _what,
            bool expr_form_argument::*_held
        ) const
        {
            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent) && ((*product.exponent).*_held) )
                {
                    return true;
                }

                for (std::size_t j = 0; j < product.factors.size(); ++j)
                {
                    if (m_kernels[product.factors[j].kernel].*_what)
                    {
                        return true;
                    }
                }
            }

            return false;
        }

        // product_of
        //   _a _b, their factors merged and their exponentials' arguments
        // added.
        expr_form
        product_of(
            const expr_form_product& _a,
            const expr_form_product& _b
        )
        {
            expr_form_product product(_a.coefficient * _b.coefficient);
            std::size_t       i = 0;
            std::size_t       j = 0;

            if (!product.coefficient.is_exact())
            {
                return refuse();
            }

            // the exponentials
            if ( (_a.exponent) && (_b.exponent) )
            {
                const expr_form both = plus(*_a.exponent, *_b.exponent);

                if (!both.empty())
                {
                    product.exponent = argument(both);
                }
            }
            else
            {
                product.exponent = ( (_a.exponent) ? _a.exponent
                                                   : _b.exponent );
            }

            // two lists in one order, merged
            while ( (i < _a.factors.size()) || (j < _b.factors.size()) )
            {
                const bool left  = ( (j == _b.factors.size()) ||
                                     ( (i < _a.factors.size()) &&
                                       (_a.factors[i].kernel <=
                                            _b.factors[j].kernel) ) );
                const bool right = ( (i == _a.factors.size()) ||
                                     ( (j < _b.factors.size()) &&
                                       (_b.factors[j].kernel <=
                                            _a.factors[i].kernel) ) );
                expr_form_factor factor = ( (left) ? _a.factors[i]
                                                   : _b.factors[j] );

                if ( (left) && (right) )
                {
                    factor.power = factor.power + _b.factors[j].power;
                }

                i += ( (left) ? 1 : 0 );
                j += ( (right) ? 1 : 0 );

                if (!factor.power.is_exact())
                {
                    return refuse();
                }

                if (factor.power != value(0))
                {
                    product.factors.push_back(factor);
                }
            }

            return normal(product);
        }

        // normal
        //   _product in the one form: a prime's whole powers in the
        // coefficient, and im's and a sign's but the first; a sum's powers
        // from 1, and a cosine's from 2, multiplied out.
        expr_form
        normal(
            expr_form_product _product
        )
        {
            expr_form by;
            bool      more = false;

            for (std::size_t i = 0; i < _product.factors.size(); ++i)
            {
                expr_form_factor&       factor = _product.factors[i];
                const expr_form_kernel& kernel = m_kernels[factor.kernel];
                const dj_math_imax      whole  = floor_of(factor.power);

                if ( (kernel.kind == expr_form_kind::prime) && (whole != 0) )
                {
                    _product.coefficient =
                        _product.coefficient *
                        expr_whole_power(value(kernel.number), whole);
                    factor.power = factor.power - value(whole);

                    if (!_product.coefficient.is_exact())
                    {
                        return refuse();
                    }
                }
                else if ( (kernel.kind == expr_form_kind::unit) &&
                          ( (whole < 0) || (whole > 1) ) )
                {
                    // im^n by its remainder over 4
                    const dj_math_imax turn = ((whole % 4) + 4) % 4;

                    _product.coefficient =
                        ( (turn > 1) ? -_product.coefficient
                                     : _product.coefficient );
                    factor.power         = value(turn % 2);
                }
                else if ( (kernel.kind == expr_form_kind::sum) &&
                          (whole > 0) )
                {
                    by   = kernel.form;
                    more = true;

                    factor.power = factor.power - value(1);
                }
                else if ( (m_roots)                             &&
                          (kernel.kind == expr_form_kind::sum)  &&
                          (kernel.form.products.size() == 1)    &&
                          (whole < 0) )
                {
                    // one product beneath: its own powers there
                    expr_form_product opposite = kernel.form.products[0];

                    opposite.coefficient = value(1) / opposite.coefficient;

                    if (opposite.exponent)
                    {
                        opposite.exponent = argument(
                            scaled(*opposite.exponent, value(-1)));
                    }

                    for (std::size_t j = 0; j < opposite.factors.size(); ++j)
                    {
                        opposite.factors[j].power =
                            -opposite.factors[j].power;
                    }

                    by           = normal(opposite);
                    factor.power = factor.power + value(1);
                    more         = true;
                }
                else if ( (kernel.kind == expr_form_kind::cosine) &&
                          (whole > 1) )
                {
                    // cos(u)^2 is 1 - sin(u)^2
                    expr_form_kernel sine = kernel;

                    sine.kind     = expr_form_kind::sine;
                    sine.positive = false;
                    function_value(sine);
                    factor.power  = factor.power - value(2);
                    by            = minus(number(value(1)),
                                          of_kernel(place(sine), value(2)));
                    more          = true;
                }

                else if ( (kernel.kind == expr_form_kind::cosh) &&
                          (whole > 1) )
                {
                    // cosh(u)^2 is 1 + sinh(u)^2
                    expr_form_kernel sinh = kernel;

                    sinh.kind     = expr_form_kind::sinh;
                    sinh.positive = false;
                    function_value(sinh);
                    factor.power  = factor.power - value(2);
                    by            = plus(number(value(1)),
                                         of_kernel(place(sinh), value(2)));
                    more          = true;
                }
                else if ( (kernel.kind == expr_form_kind::sign) &&
                          ( (whole < 0) || (whole > 1) ) )
                {
                    // its square is 1, but where form is 0
                    factor.power = value(((whole % 2) + 2) % 2);
                }

                if (_product.factors[i].power == value(0))
                {
                    _product.factors.erase(_product.factors.begin() +
                                           static_cast<std::ptrdiff_t>(i));
                    --i;
                }

                if (more)
                {
                    return times(normal(_product), by);
                }
            }

            return of_product(_product);
        }

        // floor_of
        //   the greatest whole number _x is not below.
        static dj_math_imax
        floor_of(
            const value& _x
        )
        {
            dj_rational q = { 0, 1 };

            static_cast<void>(_x.to(q));

            return ( (q.num / q.den) -
                     ( ( (q.num < 0) && (q.num % q.den != 0) ) ? 1 : 0 ) );
        }

        // add_primes
        //   the primes of _x, above 0, to the power _q, among _product's
        // factors, which come in no order till here.
        bool
        add_primes(
            const value&       _x,
            const value&       _q,
            expr_form_product& _product
        )
        {
            dj_rational x = { 0, 1 };

            if ( (!_x.to(x)) || (x.num <= 0) )
            {
                return false;
            }

            expr_form made = number(value(1));

            for (int under = 0; under < 2; ++under)
            {
                std::vector<dj_math_imax> primes;
                std::vector<dj_math_imax> times_of;

                primes_of( (under == 1) ? x.den : x.num, primes, times_of);

                for (std::size_t i = 0; i < primes.size(); ++i)
                {
                    const value power = _q * value( (under == 1)
                                                        ? -times_of[i]
                                                        : times_of[i] );

                    if (!power.is_exact())
                    {
                        return false;
                    }

                    made = times(made, of_kernel(prime(primes[i]), power));
                }
            }

            if ( (m_refused) || (made.products.size() != 1) )
            {
                return false;
            }

            _product = made.products[0];

            return true;
        }

        // one_logarithm
        //   whether _a is a sum of whole multiples of primes' logarithms, over
        // one number, written to _out as the logarithm of one number, where
        // that is below 2^31.
        bool
        one_logarithm(
            const expr_form& _a,
            expr_term&       _out
        ) const
        {
            const value most(static_cast<dj_math_imax>(1) << 31);
            dj_rational by = { 0, 1 };
            value       of(1);

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];

                if ( (product.exponent)                      ||
                     (product.factors.size() != 1)           ||
                     (product.factors[0].power != value(1))  ||
                     (m_kernels[product.factors[0].kernel].kind !=
                          expr_form_kind::log)               ||
                     (prime_of(m_kernels[product.factors[0].kernel]) ==
                          0) )
                {
                    return false;
                }

                dj_rational q = { 0, 1 };

                static_cast<void>(product.coefficient.to(q));

                const dj_math_imax num = ( (q.num < 0) ? -q.num : q.num );

                by.num = ( (i == 0) ? num : expr_gcd(by.num, num) );
                by.den = ( (i == 0) ? q.den
                                    : (by.den / expr_gcd(by.den, q.den)) *
                                          q.den );
            }

            const value unit = value(by);

            for (std::size_t i = 0; i < _a.products.size(); ++i)
            {
                const expr_form_product& product = _a.products[i];
                dj_math_imax             times_  = 0;

                // a power past the number's bound, or past the exact ones
                if ( (!(product.coefficient / unit).to(times_))  ||
                     (times_ > 31)                               ||
                     (times_ < -31) )
                {
                    return false;
                }

                of = of * expr_whole_power(
                    value(prime_of(m_kernels[product.factors[0].kernel])),
                    times_);

                if ( (!of.is_exact())  ||
                     (of > most)       ||
                     (value(1) / of > most) )
                {
                    return false;
                }
            }

            // log(1/2) as -log(2)
            const bool  over = (of < value(1));
            const value size = ( (over) ? value(1) / of : of );
            const value q    = ( (over) ? -unit : unit );

            _out = weighted(q, expr_call("log",
                                         std::vector<expr_term>(
                                             1, expr_number(size))));

            return true;
        }

        // prime_of
        //   the prime a logarithm is of, or 0.
        dj_math_imax
        prime_of(
            const expr_form_kernel& _log
        ) const
        {
            const expr_form& form = _log.form;

            // a prime to the first power is a coefficient
            value x(0);
            dj_math_imax p = 0;

            return ( ( (rational(form, x)) && (x.to(p)) ) ? p : 0 );
        }

        // weighted
        //   _q _x as a term: _x over a number where _q is 1 over one.
        static expr_term
        weighted(
            const value&     _q,
            const expr_term& _x
        )
        {
            dj_rational q = { 0, 1 };

            static_cast<void>(_q.to(q));

            const bool   below = (q.num < 0);
            const dj_math_imax num = ( (below) ? -q.num : q.num );
            expr_term    made  = _x;

            made = ( (num == 1)
                         ? made
                         : expr_application(expr_op(expr_op_kind::mul),
                                            expr_number(value(num)), made) );
            made = ( (q.den == 1)
                         ? made
                         : expr_application(expr_op(expr_op_kind::div),
                                            made,
                                            expr_number(value(q.den))) );

            return ( (below) ? expr_application(expr_op(expr_op_kind::neg),
                                                made)
                             : made );
        }

        // power_term
        //   _x to the power _q above 0: itself, its square root, or a power.
        static expr_term
        power_term(
            const expr_term& _x,
            const value&     _q
        )
        {
            if (_q == value(1))
            {
                return _x;
            }

            if (_q == value::ratio(1, 2))
            {
                return expr_call("sqrt", std::vector<expr_term>(1, _x));
            }

            return expr_application(expr_op(expr_op_kind::pow), _x,
                                    expr_number(_q));
        }

        // kernel_term
        //   a kernel as a term.
        expr_term
        kernel_term(
            const expr_form_kernel& _kernel
        ) const
        {
            const char* name = "";

            // by kind
            switch (_kernel.kind)
            {
                case expr_form_kind::prime:
                    return expr_number(value(_kernel.number));
                case expr_form_kind::pi:
                    return expr_constant("pi");
                case expr_form_kind::unit:
                    return expr_constant("im");
                case expr_form_kind::sum:
                case expr_form_kind::packed:
                    return term_of(_kernel.form);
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
                    name = "sign";
                    break;
                case expr_form_kind::given:
                case expr_form_kind::call:
                case expr_form_kind::variable:
                case expr_form_kind::stirling:
                case expr_form_kind::swinging:
                default:
                    return _kernel.term;
            }

            return expr_call(name,
                             std::vector<expr_term>(1,
                                                    term_of(_kernel.form)));
        }

        // factor_terms
        //   the factors _factors as terms, those of powers from 0 to _parts[0]
        // and of others, by their opposites, to _parts[1]: those of one power
        // that is not whole under one, as sqrt(2 * pi), a prime number of them
        // in the number, and of those not known above 0 one alone: sqrt(a) *
        // sqrt(b) is not sqrt(a * b) where both are below 0.
        void
        factor_terms(
            const std::vector<expr_form_factor>& _factors,
            std::vector<expr_term>*              _parts
        ) const
        {
            std::vector<expr_form_factor> factors = _factors;

            for (std::size_t i = 0; i < factors.size(); ++i)
            {
                const value  power = factors[i].power;
                const bool   below = (power < value(0));
                dj_math_imax n     = 0;
                const bool   whole = power.to(n);
                value        by(1);
                expr_term    x;
                bool         other = false;

                for (std::size_t j = i; j < factors.size(); )
                {
                    const expr_form_kernel& of   = m_kernels[factors[j].kernel];
                    const value             both =
                        ( (of.kind == expr_form_kind::prime)
                              ? by * value(of.number)
                              : by );

                    if ( ( (j != i) &&
                           ( (whole) || (factors[j].power != power) ||
                             ( (other) && (!of.positive) ) ) )  ||
                         (!both.is_exact()) )
                    {
                        ++j;

                        continue;
                    }

                    other = ( (other) || (!of.positive) );

                    if (of.kind != expr_form_kind::prime)
                    {
                        const expr_term more = kernel_term(of);

                        x = ( (x.empty())
                                  ? more
                                  : expr_application(
                                        expr_op(expr_op_kind::mul), x,
                                        more) );
                    }

                    by = both;

                    // the first is dropped by the loop
                    if (j == i)
                    {
                        ++j;
                    }
                    else
                    {
                        factors.erase(factors.begin() +
                                      static_cast<std::ptrdiff_t>(j));
                    }
                }

                x = ( (x.empty())
                          ? expr_number(by)
                          : ( (by == value(1))
                                  ? x
                                  : expr_application(
                                        expr_op(expr_op_kind::mul),
                                        expr_number(by), x) ) );
                _parts[ (below) ? 1 : 0 ].push_back(
                    power_term(x, ( (below) ? -power : power )));
            }

            return;
        }

        // term_of
        //   a product as a term: its number's numerator, its factors and its
        // exponential above, and those of powers below 0 beneath, the primes
        // of one power together.
        expr_term
        term_of(
            const expr_form_product& _product
        ) const
        {
            std::vector<expr_term> parts[2];
            dj_rational            q = { 0, 1 };

            static_cast<void>(_product.coefficient.to(q));
            factor_terms(_product.factors, parts);

            // the exponential: e, or 1 over it, or a call of exp
            if (_product.exponent)
            {
                value      number(0);
                const bool plain = rational(*_product.exponent, number);
                const bool below = ( (plain) && (number == value(-1)) );

                parts[ (below) ? 1 : 0 ].push_back(
                    ( (below) || ( (plain) && (number == value(1)) ) )
                        ? expr_constant("e")
                        : expr_call("exp",
                                    std::vector<expr_term>(
                                        1,
                                        term_of(*_product.exponent))));
            }

            const dj_math_imax num = ( (q.num < 0) ? -q.num : q.num );
            expr_term          sides[2];

            for (int side = 0; side < 2; ++side)
            {
                const dj_math_imax of = ( (side == 0) ? num : q.den );

                if (of != 1)
                {
                    sides[side] = expr_number(value(of));
                }

                for (std::size_t i = 0; i < parts[side].size(); ++i)
                {
                    sides[side] =
                        ( (sides[side].empty())
                              ? parts[side][i]
                              : expr_application(expr_op(expr_op_kind::mul),
                                                 sides[side],
                                                 parts[side][i]) );
                }
            }

            // a number alone is one number
            if ( (parts[0].empty()) && (parts[1].empty()) )
            {
                return expr_number(_product.coefficient);
            }

            sides[0] = ( (sides[0].empty()) ? expr_number(value(1))
                                            : sides[0] );

            const expr_term whole =
                ( (sides[1].empty())
                      ? sides[0]
                      : expr_application(expr_op(expr_op_kind::div),
                                         sides[0], sides[1]) );

            return ( (q.num < 0)
                         ? expr_application(expr_op(expr_op_kind::neg),
                                            whole)
                         : whole );
        }

        // a list whose places stay where they are as it grows, and each one's
        // place by its mark
        typedef std::unordered_multimap<std::size_t, std::size_t>::iterator
            place_of_mark;

        std::deque<expr_form_kernel>                      m_kernels;
        std::unordered_multimap<std::size_t, std::size_t> m_places;
        // the exponentials' arguments, each one's place by its mark, and the
        // value of each that has one, with how far off it may be
        std::vector<std::shared_ptr<const expr_form_argument> >
                                                          m_arguments;
        std::unordered_multimap<std::size_t, std::size_t> m_argument_places;
        std::vector<expr_form_number>                     m_values;
        std::vector<long double>                          m_sizes;
        std::size_t                                       m_most;
        std::size_t                                       m_steps;
        bool                                              m_refused;
        // whether these are an antiderivative's: a root of one product then to
        // a power from 0 to 1, what is whole of it taken out, and a sum's plain
        // number written last
        bool                                              m_roots;
        // which variable the kernels made now are of, where one takes another's
        // place: a limit has one alone
        std::size_t                                       m_scope;
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_LIMIT_FORM_HPP
