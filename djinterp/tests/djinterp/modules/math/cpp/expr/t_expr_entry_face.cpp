/*******************************************************************************
* djinterp [math]                                          t_expr_entry_face.cpp
*
* Tests for the run-time expression language's entry for C (math/c/expr/expr.h,
* defined by src/djinterp/modules/math/cpp/expr/expr_entry.cpp) and its options
* (math/c/expr/expr_options.h).
*   - the options made by default, C++'s member for member, in every build of
*     the language;
*   - where the entry is defined, D_CFG_MATH_EXPR_ENTRY 1 (cfg_expr.h), linked
*     with its source, and with the language's in the compiled form: a text read
*     by each option of its syntax, its errors by status and place, its
*     variables' names, and its text written back;
*   - an expression simplified and differentiated, and evaluated as a value and
*     in each type, with its variables' values, under each option of the
*     context, a member out of its range refused;
*   - integrated over a finite range and an infinite one, and differentiated at
*     a point, in each type, by each option, and what an integral tells;
*   - its antiderivative, and its integral between two expressions, as
*     expressions, by each option;
*   - a value's text, which reads back as the value;
*   - each call given a null, and a message with no room for all of it;
*   - and memory that runs out at each allocation in turn, which each call says
*     by its status, with nothing thrown and nothing given.
*   Build (from the repo root), at any level from C++98, with expression core
* v2's C units, which the language's parser calls, compiled first as C99, as
* scripts/ci/check_math_tests.sh builds them, its compiled tier with the knob
* and the two sources:
*     cc -std=c99 -D_XOPEN_SOURCE=700 -Iinc -c                                \
*         src/djinterp/modules/parse/c/expr/[a-z]*.c                           \
*         src/djinterp/modules/parse/c/diagnostic.c                            \
*         src/djinterp/modules/parse/c/storage.c
*     c++ -std=c++11 -DD_CFG_MATH_EXPR_COMPILED=1 -Iinc                       \
*         tests/djinterp/modules/math/cpp/expr/t_expr_entry_face.cpp          \
*         src/djinterp/modules/math/cpp/expr/expr_entry.cpp                   \
*         src/djinterp/modules/math/cpp/expr/expr.cpp                         \
*         *.o -o t_entry
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_entry_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/math/c/expr/expr.h"  // the entry
#include "../../../../../../inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h"  // the knob
// std
#include <cstdio>   // std::printf
#include <cstring>  // std::strcmp, std::strlen


namespace
{
    long g_checks   = 0;
    long g_failures = 0;

    //==========================================================================
    // 1.  REPORTING
    //==========================================================================

    // d_tests_expect
    //   one check, reported where it fails.
    void
    d_tests_expect(
        bool        _ok,
        const char* _what,
        int         _line
    )
    {
        ++g_checks;

        // report the first few failures with what was checked, and where
        if (!_ok)
        {
            ++g_failures;

            if (g_failures <= 40)
            {
                std::printf("  FAIL line %d: %s\n", _line, _what);
            }
        }

        return;
    }

    #define D_TESTS_EXPECT(ok, what)                                          \
        d_tests_expect((ok), (what), __LINE__)
}  // namespace

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_options.hpp"  // C++'s
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/derivative_options.hpp"  // C++'s
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr_common_options.hpp"  // C++'s

namespace m = djinterp::math;

namespace
{
    //==========================================================================
    // 2.  THE OPTIONS
    //==========================================================================

    // d_tests_defaults
    //   the syntax and the context made by default, in C and in C++.
    void
    d_tests_defaults()
    {
        const struct dj_math_expr_syntax  syntax  =
            d_math_expr_syntax_default();
        const struct dj_math_expr_context context =
            d_math_expr_context_default();
        const m::expr_syntax              read;
        const m::expr_context             under;

        D_TESTS_EXPECT( (syntax.implied_multiplication ==
                             read.implied_multiplication)             &&
                        (syntax.absolute_bars == read.absolute_bars)  &&
                        (syntax.declarations == read.declarations)    &&
                        (std::strcmp(syntax.declaration_word,
                                     read.declaration_word) == 0)     &&
                        (syntax.redeclaration ==
                             static_cast<int>(read.redeclaration)),
                        "the syntax made by default, C++'s");
        D_TESTS_EXPECT( (static_cast<unsigned>(m::expr_declare_after) ==
                             D_MATH_EXPR_DECLARE_AFTER)   &&
                        (static_cast<unsigned>(m::expr_declare_where) ==
                             D_MATH_EXPR_DECLARE_WHERE)   &&
                        (static_cast<unsigned>(m::expr_declare_before) ==
                             D_MATH_EXPR_DECLARE_BEFORE)  &&
                        (static_cast<unsigned>(m::expr_declare_inline) ==
                             D_MATH_EXPR_DECLARE_INLINE)  &&
                        (static_cast<unsigned>(m::expr_declare_every) ==
                             D_MATH_EXPR_DECLARE_EVERY),
                        "the places a text declares in, C++'s by number");
        D_TESTS_EXPECT( (context.real_results == under.real_results)  &&
                        (context.precision ==
                             static_cast<int>(under.precision))       &&
                        (context.precision_units ==
                             under.precision_units)                   &&
                        (context.summation ==
                             static_cast<int>(under.sums.summation))  &&
                        (context.most_terms == under.most_terms)      &&
                        (context.failures ==
                             static_cast<int>(under.failures)),
                        "the context made by default, C++'s");
        D_TESTS_EXPECT( (context.series.method ==
                             static_cast<int>(under.series.method))       &&
                        (context.series.terms == under.series.terms)      &&
                        (context.series.tolerance ==
                             under.series.tolerance)                      &&
                        (context.series.epsilons ==
                             under.series.epsilons)                       &&
                        (context.series.relative_to ==
                             static_cast<int>(under.series.relative_to))  &&
                        (context.series.precision ==
                             static_cast<int>(under.series.precision))    &&
                        (context.series.exact == under.series.exact),
                        "its series', C++'s");
        D_TESTS_EXPECT( (context.limits.side ==
                             static_cast<int>(under.limits.side))       &&
                        (context.limits.method ==
                             static_cast<int>(under.limits.method))     &&
                        (context.limits.precision ==
                             static_cast<int>(under.limits.precision))  &&
                        (context.limits.step == under.limits.step)      &&
                        (context.limits.tolerance ==
                             under.limits.tolerance)                    &&
                        (context.limits.epsilons ==
                             under.limits.epsilons)                     &&
                        (context.limits.steps == under.limits.steps)    &&
                        (context.limits.generic == under.limits.generic),
                        "its limits', C++'s");

        const struct dj_math_expr_quadrature_options integral   =
            d_math_expr_quadrature_options_default();
        const struct dj_math_expr_difference_options difference =
            d_math_expr_difference_options_default();
        const m::expr_quadrature_options             rule;
        const m::expr_difference_options             step;

        D_TESTS_EXPECT( (integral.rule == static_cast<int>(rule.rule))  &&
                        (integral.subintervals == rule.subintervals)    &&
                        (integral.levels == rule.levels)                &&
                        (integral.tolerance == rule.tolerance)          &&
                        (integral.pieces == rule.pieces)                &&
                        (integral.points == rule.points)                &&
                        (integral.epsilons == rule.epsilons)            &&
                        (integral.relative_to ==
                             static_cast<int>(rule.relative_to))        &&
                        (integral.precision ==
                             static_cast<int>(rule.precision))          &&
                        (integral.exact == rule.exact)                  &&
                        (integral.exact_steps == rule.exact_steps)      &&
                        (context.integrals.exact == integral.exact)     &&
                        (context.integrals.rule == integral.rule)       &&
                        (context.integrals.points == integral.points)   &&
                        (context.integrals.precision ==
                             integral.precision)                        &&
                        (difference.method ==
                             static_cast<int>(step.method))             &&
                        (difference.step == step.step),
                        "an integral's, the context's too, and a derivative at "
                        "a point's, C++'s");

        const struct dj_math_expr_antiderivative_options found =
            d_math_expr_antiderivative_options_default();
        const m::expr_antiderivative_options             rules;

        D_TESTS_EXPECT( (d_math_expr_derivative_options_default().form ==
                             static_cast<int>(
                                 m::expr_derivative_options().form)),
                        "a derivative's, C++'s");
        D_TESTS_EXPECT( (found.logarithm ==
                             static_cast<int>(rules.logarithm))  &&
                        (found.generic ==
                             static_cast<int>(rules.generic))    &&
                        (found.proved == rules.proved)           &&
                        (found.steps == rules.steps),
                        "an antiderivative's, C++'s");

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_CFG_MATH_EXPR_ENTRY) )

// std
#include <cmath>    // std::fabs
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::free, std::malloc, std::strtod
#include <limits>   // std::numeric_limits
#include <new>      // std::bad_alloc, std::nothrow_t
#include <string>   // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/math/c/core/math_common.h"  // D_MATH_DBL_EVAL_WIDE
// re_std
#include "../../../../../../inc/re_std/config.hpp"  // RE_STD_HAS_EXCEPTIONS

namespace
{
    // g_allocations, g_failing
    //   how many allocations operator new made since the count was last set,
    // and which of them, from 1, is to fail; none where it is 0.
    std::size_t g_allocations = 0u;
    std::size_t g_failing     = 0u;

    // d_tests_allocated
    //   an allocation, counted; null where it is the one to fail, or where
    // there is no memory for it.
    void*
    d_tests_allocated(
        std::size_t _size
    )
    {
        ++g_allocations;

        return ( (g_allocations == g_failing)
                     ? D_NULLPTR
                     : std::malloc( (_size > 0u) ? _size : 1u ) );
    }
}  // namespace

#if RE_STD_HAS_EXCEPTIONS

// operator new, operator delete
//   the program's own, so that a test may have memory run out: the one that
// throws, and the one that gives a null, which the values' boxes are made by.
void*
operator new(
    std::size_t _size
)
{
    void* const block = d_tests_allocated(_size);

    if (block == D_NULLPTR)
    {
        throw std::bad_alloc();
    }

    return block;
}

void*
operator new(
    std::size_t           _size,
    const std::nothrow_t& _nothrow
) noexcept
{
    static_cast<void>(_nothrow);

    return d_tests_allocated(_size);
}

void
operator delete(
    void* _block
) noexcept
{
    std::free(_block);

    return;
}

void
operator delete(
    void*       _block,
    std::size_t _size
) noexcept
{
    static_cast<void>(_size);
    std::free(_block);

    return;
}

void
operator delete(
    void*                 _block,
    const std::nothrow_t& _nothrow
) noexcept
{
    static_cast<void>(_nothrow);
    std::free(_block);

    return;
}

#endif  // RE_STD_HAS_EXCEPTIONS

namespace
{
    //==========================================================================
    // 3.  HELPERS
    //==========================================================================

    // d_tests_keep, d_tests_refuse
    //   a sink's writes: into a std::string, and of nothing.
    std::size_t
    d_tests_keep(
        void*       _context,
        const void* _data,
        std::size_t _size
    )
    {
        static_cast<std::string*>(_context)->append(
            static_cast<const char*>(_data),
            _size);

        return _size;
    }

    std::size_t
    d_tests_refuse(
        void*       _context,
        const void* _data,
        std::size_t _size
    )
    {
        static_cast<void>(_context);
        static_cast<void>(_data);
        static_cast<void>(_size);

        return 0u;
    }

    // d_tests_held
    //   struct: an expression of the entry's, freed with it.
    struct d_tests_held
    {
        struct dj_math_expr* expr;

        d_tests_held()
            : expr(D_NULLPTR)
        {}

        explicit d_tests_held(
            const std::string&                _text,
            const struct dj_math_expr_syntax* _syntax = D_NULLPTR
        )
            : expr(D_NULLPTR)
        {
            static_cast<void>(
                d_math_expr_parse(_text.data(),
                                  _text.size(),
                                  _syntax,
                                  &expr,
                                  D_NULLPTR) == D_MATH_EXPR_STATUS_OK);
        }

        ~d_tests_held()
        {
            d_math_expr_free(expr);
        }

        d_tests_held(const d_tests_held&)            = delete;
        d_tests_held& operator=(const d_tests_held&) = delete;
    };

    // d_tests_text
    //   an expression's text, "?" where it is not written.
    std::string
    d_tests_text(
        const struct dj_math_expr*        _expr,
        const struct dj_math_expr_syntax* _syntax = D_NULLPTR
    )
    {
        std::string               text;
        const struct dj_pack_sink sink = { d_tests_keep, &text };

        return ( (d_math_expr_write(_expr, _syntax, sink)) ? text : "?" );
    }

    // d_tests_value_text
    //   a value's text, "?" where it is not written; the value released.
    std::string
    d_tests_value_text(
        struct dj_math_value _value
    )
    {
        std::string               text;
        const struct dj_pack_sink sink = { d_tests_keep, &text };
        const bool                kept = d_math_expr_write_value(&_value,
                                                                 sink);

        d_math_value_release(&_value);

        return ( (kept) ? text : "?" );
    }

    // d_tests_evaluated
    //   the text of what a text evaluates to with x and y bound, or its error's
    // message after "error: ".
    std::string
    d_tests_evaluated(
        const std::string&                 _text,
        enum dj_math_expr_type             _type    = D_MATH_EXPR_TYPE_VALUE,
        const struct dj_math_expr_context* _context = D_NULLPTR
    )
    {
        const struct dj_math_expr_binding bindings[] =
        {
            { "x", d_math_value_from_ratio(1, 3) },
            { "y", d_math_value_from_int(7) },
            { "x", d_math_value_from_int(2) }
        };
        const d_tests_held                held(_text);
        struct dj_math_value              value = d_math_value_none();
        struct dj_math_expr_error         error;

        if (d_math_expr_evaluate(held.expr,
                                 bindings,
                                 3u,
                                 _type,
                                 _context,
                                 &value,
                                 &error) != D_MATH_EXPR_STATUS_OK)
        {
            return std::string("error: ") + error.message;
        }

        return d_tests_value_text(value);
    }

    // d_tests_integrated
    //   the text of what a text's integral over x comes to, y 7, or its error's
    // message after "error: "; and what it tells, where it is asked.
    std::string
    d_tests_integrated(
        const std::string&                            _text,
        struct dj_math_value                          _from,
        struct dj_math_value                          _to,
        enum dj_math_expr_type                        _type    =
            D_MATH_EXPR_TYPE_DOUBLE,
        const struct dj_math_expr_quadrature_options* _options = D_NULLPTR,
        struct dj_math_expr_quadrature_report*        _report  = D_NULLPTR
    )
    {
        const struct dj_math_expr_binding y     =
            { "y", d_math_value_from_int(7) };
        const struct dj_math_expr_range   range = { "x", _from, _to };
        const d_tests_held                held(_text);
        struct dj_math_value              value = d_math_value_none();
        struct dj_math_expr_error         error;

        if (d_math_expr_integrate(held.expr,
                                  &range,
                                  &y,
                                  1u,
                                  _type,
                                  _options,
                                  &value,
                                  _report,
                                  &error) != D_MATH_EXPR_STATUS_OK)
        {
            return std::string("error: ") + error.message;
        }

        return d_tests_value_text(value);
    }

    // d_tests_derived_at
    //   the text of a text's derivative by x at _at, y 7, or its error's
    // message after "error: ".
    std::string
    d_tests_derived_at(
        const std::string&                            _text,
        struct dj_math_value                          _at,
        enum dj_math_expr_type                        _type    =
            D_MATH_EXPR_TYPE_DOUBLE,
        const struct dj_math_expr_difference_options* _options = D_NULLPTR
    )
    {
        const struct dj_math_expr_binding y     =
            { "y", d_math_value_from_int(7) };
        const struct dj_math_expr_binding point = { "x", _at };
        const d_tests_held                held(_text);
        struct dj_math_value              value = d_math_value_none();
        struct dj_math_expr_error         error;

        if (d_math_expr_derivative_at(held.expr,
                                      &point,
                                      &y,
                                      1u,
                                      _type,
                                      _options,
                                      &value,
                                      &error) != D_MATH_EXPR_STATUS_OK)
        {
            return std::string("error: ") + error.message;
        }

        return d_tests_value_text(value);
    }

    // d_tests_status
    //   the status a text is read with by a syntax, its error's place given
    // back; and whether the error and the expression agree with it.
    enum dj_math_expr_status
    d_tests_status(
        const std::string&                _text,
        const struct dj_math_expr_syntax* _syntax,
        std::size_t*                      _offset
    )
    {
        struct dj_math_expr*           expr = D_NULLPTR;
        struct dj_math_expr_error      error;
        const enum dj_math_expr_status status =
            d_math_expr_parse(_text.data(),
                              _text.size(),
                              _syntax,
                              &expr,
                              &error);
        const bool                     done   =
            (status == D_MATH_EXPR_STATUS_OK);

        *_offset = error.offset;
        D_TESTS_EXPECT( (error.status == status)              &&
                        ((expr != D_NULLPTR) == done)         &&
                        ((error.message[0] == '\0') == done)  &&
                        ( (!done) ||
                          (error.offset == D_MATH_EXPR_NO_OFFSET) ),
                        "an error of the call's status, with words where it is "
                        "one and no expression");
        d_math_expr_free(expr);

        return status;
    }

    //==========================================================================
    // 4.  AN EXPRESSION
    //==========================================================================

    // d_tests_parse
    //   a text read, by each option of its syntax, and its errors.
    void
    d_tests_parse()
    {
        struct dj_math_expr_syntax syntax = d_math_expr_syntax_default();
        struct dj_math_expr*       expr   = D_NULLPTR;
        struct dj_math_expr_error  error;
        std::size_t                offset = 0u;

        D_TESTS_EXPECT( (d_tests_text(d_tests_held("((a)+(b*c))").expr) ==
                             "a + b * c")  &&
                        (d_tests_text(d_tests_held("sqrt(x ^ 2); x: real")
                                          .expr) == "sqrt(x ^ 2); x: real"),
                        "a text read and written back, its domains with it");
        D_TESTS_EXPECT( (d_math_expr_parse("x + 1 and more",
                                           5u,
                                           D_NULLPTR,
                                           &expr,
                                           &error) == D_MATH_EXPR_STATUS_OK) &&
                        (d_tests_text(expr) == "x + 1"),
                        "a text by its length, with no NUL after it");
        d_math_expr_free(expr);
        D_TESTS_EXPECT( (d_tests_status("1 + $", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_BAD_CHARACTER)     &&
                        (offset == 4u)                             &&
                        (d_tests_status("(1 + 2", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_UNBALANCED)        &&
                        (offset == 0u)                             &&
                        (d_tests_status("1 + ", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_MISSING_OPERAND)   &&
                        (d_tests_status("2 x", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_UNEXPECTED_TOKEN)  &&
                        (offset == 2u)                             &&
                        (d_tests_status("[1, 2; 3]", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_BAD_SHAPE),
                        "a text that is no expression, by its status and its "
                        "place");
        D_TESTS_EXPECT( (d_tests_status("", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_MISSING_OPERAND)   &&
                        (d_math_expr_parse(D_NULLPTR,
                                           0u,
                                           D_NULLPTR,
                                           &expr,
                                           D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_MISSING_OPERAND)   &&
                        (d_math_expr_parse(D_NULLPTR,
                                           1u,
                                           D_NULLPTR,
                                           &expr,
                                           &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (expr == D_NULLPTR)                        &&
                        (error.status ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_parse("x",
                                           1u,
                                           D_NULLPTR,
                                           D_NULLPTR,
                                           &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "no text: the empty one, and none; and nowhere to give "
                        "the expression");

        syntax.implied_multiplication = true;
        syntax.absolute_bars          = true;
        D_TESTS_EXPECT( (d_tests_text(d_tests_held("2x + |y|",
                                                   &syntax).expr) ==
                             "2 * x + abs(y)")  &&
                        (d_tests_status("2x", D_NULLPTR, &offset) ==
                             D_MATH_EXPR_STATUS_UNEXPECTED_TOKEN),
                        "implied multiplication and bars, where the syntax has "
                        "them");
        syntax                  = d_math_expr_syntax_default();
        syntax.declarations     = D_MATH_EXPR_DECLARE_WHERE;
        syntax.declaration_word = "given";
        D_TESTS_EXPECT( (d_tests_text(d_tests_held("x ^ 2 given x: real",
                                                   &syntax).expr) ==
                             "x ^ 2; x: real")       &&
                        (d_tests_text(d_tests_held("x ^ 2 given x: real",
                                                   &syntax).expr,
                                      &syntax) ==
                             "x ^ 2 given x: real")  &&
                        (d_tests_status("x ^ 2; x: real", &syntax, &offset) !=
                             D_MATH_EXPR_STATUS_OK),
                        "a text's domains, read and written at the syntax's "
                        "places, after its word");
        syntax = d_math_expr_syntax_default();
        D_TESTS_EXPECT( (d_tests_status("x; x: real; x: complex",
                                        &syntax,
                                        &offset) != D_MATH_EXPR_STATUS_OK),
                        "a name declared twice, refused");
        syntax.redeclaration = D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST;
        D_TESTS_EXPECT( (d_tests_text(d_tests_held("x; x: real; x: complex",
                                                   &syntax).expr) ==
                             "x; x: real"),
                        "a name declared twice, its first kept");
        syntax.redeclaration = 5;
        D_TESTS_EXPECT( (d_tests_status("x", &syntax, &offset) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "a redeclaration there is not, refused");
        syntax              = d_math_expr_syntax_default();
        syntax.declarations = 16u;
        D_TESTS_EXPECT( (d_tests_status("x", &syntax, &offset) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "a place there is not, refused");
        syntax                  = d_math_expr_syntax_default();
        syntax.declaration_word = D_NULLPTR;
        D_TESTS_EXPECT( (d_tests_status("x", &syntax, &offset) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_tests_text(d_tests_held("x").expr,
                                      &syntax) == "?"),
                        "no word, refused, where a text is read and written");

        return;
    }

    // d_tests_message
    //   a message with no room for all of it, cut.
    void
    d_tests_message()
    {
        const std::string         name(400u, 'v');
        const d_tests_held        held(name);
        struct dj_math_value      value = d_math_value_none();
        struct dj_math_expr_error error;

        D_TESTS_EXPECT( (d_math_expr_evaluate(held.expr,
                                              D_NULLPTR,
                                              0u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              &value,
                                              &error) ==
                             D_MATH_EXPR_STATUS_UNBOUND_VARIABLE)  &&
                        (std::strlen(error.message) ==
                             D_MATH_EXPR_MESSAGE_SIZE - 1u)        &&
                        (error.message[D_MATH_EXPR_MESSAGE_SIZE - 2u] ==
                             'v'),
                        "a message longer than its room, cut");

        return;
    }

    // d_tests_holds
    //   an expression's variables, its text, and one of a value.
    void
    d_tests_holds()
    {
        const d_tests_held         held("b * sum(k * a, k, 1, b) + sin(c)");
        d_tests_held               third;
        std::string                text;
        const struct dj_pack_sink  refuses = { d_tests_refuse, D_NULLPTR };
        const struct dj_pack_sink  none    = { D_NULLPTR, D_NULLPTR };
        const struct dj_math_value value   = d_math_value_from_ratio(1, 3);

        // each name, up to the null
        for (std::size_t i = 0u; ( (i < 9u) &&
                                   (d_math_expr_variable(held.expr, i) !=
                                        D_NULLPTR) ); ++i)
        {
            text += d_math_expr_variable(held.expr, i);
        }

        D_TESTS_EXPECT( (text.size() == 3u)                    &&
                        (text.find('a') != std::string::npos)  &&
                        (text.find('b') != std::string::npos)  &&
                        (text.find('c') != std::string::npos)  &&
                        (d_math_expr_variable(held.expr, 3u) ==
                             D_NULLPTR)                        &&
                        (d_math_expr_variable(D_NULLPTR, 0u) == D_NULLPTR),
                        "its variables, each once, and not a sum's index");
        D_TESTS_EXPECT( (!d_math_expr_write(held.expr, D_NULLPTR, refuses))  &&
                        (!d_math_expr_write(held.expr, D_NULLPTR, none))     &&
                        (!d_math_expr_write(D_NULLPTR, D_NULLPTR, refuses)),
                        "a sink that takes nothing, none, and no expression");
        D_TESTS_EXPECT( (d_math_expr_from_value(&value,
                                                &third.expr,
                                                D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_OK)              &&
                        (d_tests_text(third.expr) == "(1/3)"),
                        "an expression of a value");

        struct dj_math_expr* none_made = D_NULLPTR;

        D_TESTS_EXPECT( (d_math_expr_from_value(D_NULLPTR,
                                                &none_made,
                                                D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (none_made == D_NULLPTR)                   &&
                        (d_math_expr_from_value(&value,
                                                D_NULLPTR,
                                                D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "of no value, and nowhere to give it");

        return;
    }

    //==========================================================================
    // 5.  COMPUTING
    //==========================================================================

    // d_tests_terms
    //   an expression simplified, and differentiated.
    void
    d_tests_terms()
    {
        const d_tests_held        root("sqrt(x ^ 2); x: positive");
        const d_tests_held        cube("x ^ 3 * y");
        const d_tests_held        size("abs(x)");
        const d_tests_held        poly("taylor(exp(x), x, 0, n)");
        d_tests_held              made[5];
        struct dj_math_expr_error error;

        D_TESTS_EXPECT( (d_math_expr_simplify(root.expr,
                                              &made[0].expr,
                                              &error) ==
                             D_MATH_EXPR_STATUS_OK)              &&
                        (error.status == D_MATH_EXPR_STATUS_OK)  &&
                        (d_tests_text(made[0].expr) == "x; x: positive"),
                        "a root simplified by its variable's domain");
        D_TESTS_EXPECT( (d_math_expr_derivative(cube.expr,
                                                "x",
                                                1u,
                                                D_NULLPTR,
                                                &made[1].expr,
                                                &error) ==
                             D_MATH_EXPR_STATUS_OK)                      &&
                        (d_math_expr_derivative(cube.expr,
                                                "x",
                                                3u,
                                                D_NULLPTR,
                                                &made[2].expr,
                                                &error) ==
                             D_MATH_EXPR_STATUS_OK)                      &&
                        (d_math_expr_derivative(cube.expr,
                                                "z",
                                                1u,
                                                D_NULLPTR,
                                                &made[3].expr,
                                                &error) ==
                             D_MATH_EXPR_STATUS_OK)                      &&
                        (d_math_expr_derivative(cube.expr,
                                                "x",
                                                0u,
                                                D_NULLPTR,
                                                &made[4].expr,
                                                &error) ==
                             D_MATH_EXPR_STATUS_OK)                      &&
                        (d_tests_text(made[1].expr) == "3 * x ^ 2 * y")  &&
                        (d_tests_text(made[2].expr) == "6 * y")          &&
                        (d_tests_text(made[3].expr) == "0")              &&
                        (d_tests_text(made[4].expr) == "x ^ 3 * y"),
                        "derivatives: the first, the third, by a variable it "
                        "does not hold, and none");

        const d_tests_held                     over("sin(x) / x");
        d_tests_held                           other[2];
        struct dj_math_expr_derivative_options form =
            d_math_expr_derivative_options_default();

        form.form = D_CFG_MATH_EXPR_DERIVATIVE_FRACTION;

        const enum dj_math_expr_status fraction =
            d_math_expr_derivative(over.expr, "x", 1u, &form, &other[0].expr,
                                   &error);

        form.form = 4;

        D_TESTS_EXPECT( (fraction == D_MATH_EXPR_STATUS_OK)        &&
                        (d_tests_text(other[0].expr) ==
                             "(x * cos(x) - sin(x)) / x ^ 2")      &&
                        (d_math_expr_derivative(over.expr, "x", 1u, &form,
                                                &other[1].expr, &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (other[1].expr == D_NULLPTR),
                        "a quotient's as one fraction, by the options, and a "
                        "form there is not");

        struct dj_math_expr* none = D_NULLPTR;

        D_TESTS_EXPECT( (d_math_expr_derivative(size.expr,
                                                "x",
                                                1u,
                                                D_NULLPTR,
                                                &none,
                                                &error) ==
                             D_MATH_EXPR_STATUS_NOT_DIFFERENTIABLE)  &&
                        (error.message[0] != '\0')                   &&
                        (none == D_NULLPTR)                          &&
                        (d_math_expr_simplify(poly.expr,
                                              &none,
                                              &error) !=
                             D_MATH_EXPR_STATUS_OK)                  &&
                        (none == D_NULLPTR),
                        "one with no derivative, and one that cannot be "
                        "written out");
        D_TESTS_EXPECT( (d_math_expr_simplify(D_NULLPTR,
                                              &none,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_simplify(size.expr,
                                              D_NULLPTR,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_derivative(D_NULLPTR,
                                                "x",
                                                1u,
                                                D_NULLPTR,
                                                &none,
                                                &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_derivative(size.expr,
                                                D_NULLPTR,
                                                1u,
                                                D_NULLPTR,
                                                &none,
                                                &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_derivative(size.expr,
                                                "x",
                                                1u,
                                                D_NULLPTR,
                                                D_NULLPTR,
                                                &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "no expression, no variable, and nowhere to give it");

        return;
    }

    // d_tests_integrated
    //   the text of the antiderivative of the text _text in x, by _options; or
    // with bounds of its integral between them; or its error's status, by
    // number; and after a colon what it took not to be 0, or is refused for,
    // where there is any.
    std::string
    d_tests_integrated(
        const char*                                       _text,
        const struct dj_math_expr_antiderivative_options* _options = D_NULLPTR,
        const char*                                       _from    = D_NULLPTR,
        const char*                                       _to      = D_NULLPTR
    )
    {
        const d_tests_held             held(_text);
        const d_tests_held             from( (_from != D_NULLPTR) ? _from
                                                                  : "0" );
        const d_tests_held             to( (_to != D_NULLPTR) ? _to : "0" );
        d_tests_held                   made;
        d_tests_held                   taken;
        struct dj_math_expr_error      error;
        const enum dj_math_expr_status status =
            ( (_from == D_NULLPTR)
                  ? d_math_expr_antiderivative(held.expr, "x", _options,
                                               &made.expr, &taken.expr, &error)
                  : d_math_expr_integral(held.expr, "x", from.expr, to.expr,
                                         _options, &made.expr, &taken.expr,
                                         &error) );

        // nothing given beside an error, and it said
        if ( (status != D_MATH_EXPR_STATUS_OK) &&
             ( (made.expr != D_NULLPTR)  ||
               (error.status != status)  ||
               (error.message[0] == '\0') ) )
        {
            return "?";
        }

        return ( (status == D_MATH_EXPR_STATUS_OK)
                     ? d_tests_text(made.expr)
                     : "error " + std::to_string(static_cast<int>(status)) ) +
               ( (taken.expr == D_NULLPTR) ? std::string()
                                           : ": " + d_tests_text(taken.expr) );
    }

    // d_tests_antiderivatives
    //   an antiderivative and an integral between two expressions, by each
    // option; those there are not; and the calls given nothing where they need
    // something.
    void
    d_tests_antiderivatives()
    {
        const std::string  none  = "error " + std::to_string(static_cast<int>(
            D_MATH_EXPR_STATUS_NO_CLOSED_FORM));
        const std::string  far_  = "error " + std::to_string(static_cast<int>(
            D_MATH_EXPR_STATUS_NO_CONVERGENCE));
        const std::string  wrong = "error " + std::to_string(static_cast<int>(
            D_MATH_EXPR_STATUS_INVALID_ARGUMENT));
        struct dj_math_expr_antiderivative_options options =
            d_math_expr_antiderivative_options_default();

        D_TESTS_EXPECT( (d_tests_integrated("x * exp(x)") ==
                             "(x - 1) * exp(x)")                           &&
                        (d_tests_integrated("1 / x; x: real") ==
                             "log(abs(x)); x: real")                       &&
                        (d_tests_integrated("exp(-x ^ 2)") == none)        &&
                        (d_tests_integrated("1 / (2 + cos(x))", D_NULLPTR,
                                            "0", "2 * pi") ==
                             "(2/3) * pi * sqrt(3)")                       &&
                        (d_tests_integrated("1 / x", D_NULLPTR, "a; "
                                            "a: positive",
                                            "b; b: positive") ==
                             "log(b) - log(a); a: positive; b: positive")  &&
                        (d_tests_integrated("1 / x", D_NULLPTR, "0", "1") ==
                             far_),
                        "an antiderivative, an integral between bounds of "
                        "their own declarations, and those there are not");
        options.logarithm = D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE;
        D_TESTS_EXPECT( (d_tests_integrated("1 / x", &options) ==
                             "log(abs(x))"),
                        "a logarithm as the options have it");
        options         = d_math_expr_antiderivative_options_default();
        options.generic = D_CFG_MATH_EXPR_GENERIC_REFUSED;
        D_TESTS_EXPECT( (d_tests_integrated("x ^ n", &options) == none +
                             ": [n + 1]")                           &&
                        (d_tests_integrated("x ^ n; n: positive",
                                            &options) ==
                             "x ^ (n + 1) / (n + 1); n: positive")  &&
                        (d_tests_integrated("x ^ n") ==
                             "x ^ (n + 1) / (n + 1): [n + 1]")      &&
                        (d_tests_integrated("1 / ((x + a) * (x + b)); "
                                            "a: positive; b: positive") ==
                             "log(x + b) / (a - b) - log(x + a) / (a - b); "
                             "a: positive; b: positive: "
                             "[a - b]; a: positive; b: positive"),
                        "nothing taken for granted; or n not -1, and said");
        options.generic = D_CFG_MATH_EXPR_GENERIC_CASES;
        D_TESTS_EXPECT( (d_tests_integrated("x ^ n", &options) ==
                             "piecewise(when(n = (-1), log(x)), otherwise("
                             "x ^ (n + 1) / (n + 1)))")            &&
                        (d_tests_integrated("x ^ n", &options, "1", "2") ==
                             "piecewise(when(n = (-1), log(2)), otherwise("
                             "2 ^ (n + 1) / (n + 1) - 1 / (n + 1)))"),
                        "or by cases, with nothing to say");
        options        = d_math_expr_antiderivative_options_default();
        options.proved = false;
        D_TESTS_EXPECT( (d_tests_integrated("x * exp(x)", &options) ==
                             d_tests_integrated("x * exp(x)")),
                        "as the rules make it, which is right");
        options       = d_math_expr_antiderivative_options_default();
        options.steps = 10u;
        D_TESTS_EXPECT( (d_tests_integrated("x ^ 3 * exp(2 * x)", &options) ==
                             none),
                        "no more steps than are allowed");
        options.logarithm = 4;
        D_TESTS_EXPECT( (d_tests_integrated("x", &options) == wrong)      &&
                        (d_tests_integrated("x", &options, "0", "1") ==
                             wrong),
                        "an option out of its range");
        options         = d_math_expr_antiderivative_options_default();
        options.generic = 0;
        D_TESTS_EXPECT( (d_tests_integrated("x", &options) == wrong),
                        "and one that names no choice");

        const d_tests_held             held("x");
        struct dj_math_expr*           nothing = D_NULLPTR;
        struct dj_math_expr*           none_   = held.expr;
        const enum dj_math_expr_status bad     =
            D_MATH_EXPR_STATUS_INVALID_ARGUMENT;

        D_TESTS_EXPECT( (d_math_expr_antiderivative(D_NULLPTR, "x", D_NULLPTR,
                                                    &nothing, &none_,
                                                    D_NULLPTR) == bad)  &&
                        (none_ == D_NULLPTR)                            &&
                        (d_math_expr_antiderivative(held.expr, D_NULLPTR,
                                                    D_NULLPTR, &nothing,
                                                    D_NULLPTR, D_NULLPTR) ==
                             bad)                                       &&
                        (d_math_expr_antiderivative(held.expr, "x", D_NULLPTR,
                                                    D_NULLPTR, D_NULLPTR,
                                                    D_NULLPTR) == bad)  &&
                        (nothing == D_NULLPTR),
                        "an antiderivative of no expression, by no variable, "
                        "and nowhere to give it");
        D_TESTS_EXPECT( (d_math_expr_integral(D_NULLPTR, "x", held.expr,
                                              held.expr, D_NULLPTR, &nothing,
                                              D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integral(held.expr, D_NULLPTR, held.expr,
                                              held.expr, D_NULLPTR, &nothing,
                                              D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integral(held.expr, "x", D_NULLPTR,
                                              held.expr, D_NULLPTR, &nothing,
                                              D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integral(held.expr, "x", held.expr,
                                              D_NULLPTR, D_NULLPTR, &nothing,
                                              D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integral(held.expr, "x", held.expr,
                                              held.expr, D_NULLPTR, D_NULLPTR,
                                              D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integral(held.expr, "x", held.expr,
                                              held.expr, D_NULLPTR, &nothing,
                                              D_NULLPTR, D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_BAD_BINDING)                 &&
                        (nothing == D_NULLPTR),
                        "an integral of no expression, by no variable, from no "
                        "bound, to none, nowhere to give it, and between "
                        "bounds that hold the variable");

        return;
    }

    // d_tests_values
    //   an expression evaluated, as a value and in each type, and its value's
    // text.
    void
    d_tests_values()
    {
        D_TESTS_EXPECT( (d_tests_evaluated("x / 6 + 1/y") == "10/21")    &&
                        (d_tests_evaluated("x + y") == "9")              &&
                        (d_tests_evaluated("1 - y") == "-6")             &&
                        (d_tests_evaluated("x < y") == "true")           &&
                        (d_tests_evaluated("sqrt(-9)") == "0 + 3 * im")  &&
                        (d_tests_evaluated("(x + 3 * im) / y") ==
                             "2/7 + 3/7 * im")                           &&
                        (d_tests_evaluated("[x, 1; 1/2, y] ^ 2") ==
                             "[(9/2), 9; (9/2), (99/2)]")                &&
                        (d_tests_evaluated("limit(sin(k) / k, k, 0)") ==
                             "1")                                        &&
                        (d_tests_evaluated("1 / (x - 2)") == "pole_error"),
                        "values, exact while they can be, the last binding of "
                        "a name its value");
        D_TESTS_EXPECT( (d_tests_evaluated("x / 3",
                                           D_MATH_EXPR_TYPE_DOUBLE) ==
                             "0.6666666666666666")  &&
                        (d_tests_evaluated("x / 3",
                                           D_MATH_EXPR_TYPE_FLOAT) ==
                             "0.6666667")           &&
                        (d_tests_evaluated("x / 4",
                                           D_MATH_EXPR_TYPE_LONG_DOUBLE) ==
                             "0.5")                 &&
                        (d_tests_evaluated("sqrt(-9)",
                                           D_MATH_EXPR_TYPE_DOUBLE) ==
                             "nan")                 &&
                        (d_tests_evaluated("1 / (x - 2)",
                                           D_MATH_EXPR_TYPE_DOUBLE) ==
                             "inf"),
                        "in a type, that type's numbers");
        D_TESTS_EXPECT( (d_tests_evaluated("x + z") ==
                             "error: the variable z is bound to no value")  &&
                        (d_tests_evaluated("nosuch(x)") ==
                             "error: no function of the language is named "
                             "nosuch")                                      &&
                        (d_tests_evaluated("x",
                                           static_cast<
                                               enum dj_math_expr_type>(7)) ==
                             "error: no type of that number"),
                        "a variable of no value, a function there is not, and "
                        "a type there is not");

        return;
    }

    // d_tests_value_texts
    //   a value's text, and the value it reads back as.
    void
    d_tests_value_texts()
    {
        const struct dj_math_value values[] =
        {
            d_math_value_from_int(3),
            d_math_value_from_int(-5),
            d_math_value_from_ratio(1, 3),
            d_math_value_from_ratio(-7, 2),
            d_math_value_from_d(0.1),
            d_math_value_from_d(-1.0e300),
            d_math_value_from_f(0.1f),
            d_math_value_from_bool(true),
            d_math_value_from_int(
                (std::numeric_limits<dj_math_imax>::min)())
        };
        const char* const          texts[]  =
        {
            "3", "-5", "1/3", "-7/2", "0.1", "-1e+300", "0.1", "true",
            D_NULLPTR
        };
        bool                       written  = true;
        bool                       again    = true;
        const struct dj_pack_sink  none     = { D_NULLPTR, D_NULLPTR };

        // each value: its text, and what the text evaluates to
        for (std::size_t i = 0u; i < sizeof(values) / sizeof(values[0]); ++i)
        {
            const std::string    text  = d_tests_value_text(values[i]);
            const d_tests_held   held(text);
            struct dj_math_value value = d_math_value_none();
            double               read  = 0.0;
            double               meant = 1.0;

            written = ( ( (texts[i] == D_NULLPTR) ||
                          (text == texts[i]) ) &&
                        (written) );
            again   = ( (d_math_expr_evaluate(held.expr,
                                              D_NULLPTR,
                                              0u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              &value,
                                              D_NULLPTR) ==
                             D_MATH_EXPR_STATUS_OK)              &&
                        ( (d_math_value_cmp(value, values[i]) ==
                               D_MATH_VALUE_EQUAL)              ||
                          (value.kind == D_MATH_VALUE_BOOLEAN)  ||
                          ( (d_math_value_to_d(&read, value))       &&
                            (d_math_value_to_d(&meant, values[i]))  &&
                            (static_cast<float>(read) ==
                                 static_cast<float>(meant)) ) )  &&
                        (again) );
            d_math_value_release(&value);
        }

        D_TESTS_EXPECT(written, "a value's text, in no brackets of its own");
        D_TESTS_EXPECT(again, "and the value it reads back as");
        D_TESTS_EXPECT( (!d_math_expr_write_value(D_NULLPTR, none)) &&
                        (!d_math_expr_write_value(&values[0], none)),
                        "no value, and no sink");

        return;
    }

    // d_tests_context
    //   each option of a context, by what it changes; and a member out of its
    // range, refused.
    void
    d_tests_context()
    {
        const m::expr_context       knobs;
        struct dj_math_expr_context context = d_math_expr_context_default();

        context.real_results = true;
        D_TESTS_EXPECT( (d_tests_evaluated("sqrt(-9)",
                                           D_MATH_EXPR_TYPE_VALUE,
                                           &context) == "domain_error"),
                        "real results: no complex one");
        context           = d_math_expr_context_default();
        context.precision = D_CFG_MATH_EXPR_PRECISION_NEEDED;
        D_TESTS_EXPECT( (d_tests_evaluated("(1 + 1e-9) ^ 2 - 1 - 2e-9",
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &context) !=
                             d_tests_evaluated("(1 + 1e-9) ^ 2 - 1 - 2e-9",
                                               D_MATH_EXPR_TYPE_DOUBLE))  &&
                        (d_tests_evaluated("1 / 3 + 1",
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &context) ==
                             d_tests_evaluated("1 / 3 + 1",
                                               D_MATH_EXPR_TYPE_DOUBLE)),
                        "more digits where a term's parts cancel, and there "
                        "alone");
        context            = d_math_expr_context_default();
        context.most_terms = 10u;
        D_TESTS_EXPECT( (d_tests_evaluated("sum(k, k, 1, 11)",
                                           D_MATH_EXPR_TYPE_VALUE,
                                           &context) == "domain_error"),
                        "a sum of too many terms: no value");
        context.failures = D_CFG_MATH_EXPR_FAILURE_ERROR;
        D_TESTS_EXPECT( (d_tests_evaluated("sum(k, k, 1, 11)",
                                           D_MATH_EXPR_TYPE_VALUE,
                                           &context).compare(0u, 6u,
                                                             "error:") == 0),
                        "and an error where failures are errors");
        context                  = d_math_expr_context_default();
        context.series.exact     = false;
        context.series.tolerance = 0.5L;
        context.series.method    = D_CFG_MATH_EXPR_SERIES_DIRECT;
        context.series.terms     = 4u;
        context.series.precision = D_CFG_MATH_EXPR_PRECISION_OWN;
        D_TESTS_EXPECT( (d_tests_evaluated("series(1 / k ^ 2, k, 1)",
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &context) !=
                             d_tests_evaluated("series(1 / k ^ 2, k, 1)",
                                               D_MATH_EXPR_TYPE_DOUBLE)),
                        "a series of four terms, by the context's method");
        context               = d_math_expr_context_default();
        context.limits.side   = D_CFG_MATH_EXPR_LIMIT_RIGHT;
        context.limits.method = D_CFG_MATH_EXPR_LIMIT_NUMERIC;
        D_TESTS_EXPECT( (d_tests_evaluated("limit(1 / k, k, 0)",
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &context) == "inf")  &&
                        (d_tests_evaluated("limit(1 / k, k, 0)",
                                           D_MATH_EXPR_TYPE_DOUBLE) == "nan"),
                        "a limit from the context's side");

        context                        = d_math_expr_context_default();
        context.integrals.rule         = D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID;
        context.integrals.subintervals = 1u;
        D_TESTS_EXPECT( (d_tests_evaluated("integral(k ^ 2, k, 0, 1)",
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &context) == "0.5")  &&
                        (d_tests_evaluated("integral(k ^ 2, k, 0, 1)",
                                           D_MATH_EXPR_TYPE_DOUBLE) ==
                             "0.3333333333333333"),
                        "an integral by the context's rule");
        context                 = d_math_expr_context_default();
        context.integrals.exact = false;
        D_TESTS_EXPECT( (d_tests_evaluated("integral(k ^ 2, k, 0, 1)") ==
                             "1/3")  &&
                        (d_tests_evaluated("integral(k ^ 2, k, 0, 1)",
                                           D_MATH_EXPR_TYPE_VALUE,
                                           &context) != "1/3"),
                        "an integral that is rational exact, where the context "
                        "asks for it");

        // each member out of its range, alone
        struct dj_math_expr_context wrong[18];
        const long double           nan     =
            std::numeric_limits<long double>::quiet_NaN();
        bool                        refused = true;

        for (std::size_t i = 0u; i < 18u; ++i)
        {
            wrong[i] = d_math_expr_context_default();
        }

        wrong[0].summation           = 0;
        wrong[1].failures            = 3;
        wrong[2].series.method       = 7;
        wrong[3].series.relative_to  = 0;
        wrong[4].series.precision    = 4;
        wrong[5].limits.side         = 0;
        wrong[6].limits.method       = 4;
        wrong[7].limits.precision    = 0;
        wrong[8].series.terms        = 0u;
        wrong[9].series.tolerance    = 1.0L;
        wrong[10].series.tolerance   = nan;
        wrong[11].limits.tolerance   = -1.0L;
        wrong[12].limits.step        = nan;
        wrong[13].limits.step        = -1.0L;
        wrong[14].integrals.rule     = 9;
        wrong[15].integrals.points   = 0u;
        wrong[16].precision          = 0;
        wrong[17].precision          = 5;

        for (std::size_t i = 0u; i < 18u; ++i)
        {
            refused = ( (d_tests_evaluated("x",
                                           D_MATH_EXPR_TYPE_VALUE,
                                           &wrong[i]) ==
                             "error: a member of the context is out of its "
                             "range") &&
                        (refused) );
        }

        D_TESTS_EXPECT(refused, "each member out of its range, refused");
        D_TESTS_EXPECT( (knobs.series.terms ==
                             d_math_expr_context_default().series.terms),
                        "the default left as it was");

        return;
    }

    // d_tests_nulls
    //   evaluate, given nothing where it needs something.
    void
    d_tests_nulls()
    {
        const d_tests_held                held("x");
        const struct dj_math_expr_binding unnamed =
            { D_NULLPTR, d_math_value_from_int(1) };
        struct dj_math_value              value   = d_math_value_from_int(5);
        struct dj_math_expr_error         error;

        D_TESTS_EXPECT( (d_math_expr_evaluate(D_NULLPTR,
                                              D_NULLPTR,
                                              0u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              &value,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (value.kind == D_MATH_VALUE_NONE)          &&
                        (d_math_expr_evaluate(held.expr,
                                              D_NULLPTR,
                                              1u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              &value,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_evaluate(held.expr,
                                              &unnamed,
                                              1u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              &value,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT)  &&
                        (d_math_expr_evaluate(held.expr,
                                              D_NULLPTR,
                                              0u,
                                              D_MATH_EXPR_TYPE_VALUE,
                                              D_NULLPTR,
                                              D_NULLPTR,
                                              &error) ==
                             D_MATH_EXPR_STATUS_INVALID_ARGUMENT),
                        "no expression, no bindings, one of no name, and "
                        "nowhere to give the value");

        return;
    }

    // d_tests_integrals
    //   integrals in each type, over finite ranges and infinite ones, of a
    // binding's value; those with none; what one tells; and its options, one
    // out of its range refused.
    void
    d_tests_integrals()
    {
        typedef struct dj_math_expr_quadrature_options options;

        const struct dj_math_value            zero     =
            d_math_value_from_int(0);
        const struct dj_math_value            one      =
            d_math_value_from_int(1);
        const struct dj_math_value            infinite =
            d_math_value_from_d(std::numeric_limits<double>::infinity());
        const struct dj_math_value            below    =
            d_math_value_from_d(-std::numeric_limits<double>::infinity());
        struct dj_math_expr_quadrature_report report;
        struct dj_math_expr_quadrature_report none;
        options                               simpson  =
            d_math_expr_quadrature_options_default();
        options                               any      = simpson;
        // long double where there are no pairs of doubles
        const int                             finest   =
            ( (D_MATH_DBL_EVAL_WIDE) ? D_CFG_MATH_EXPR_PRECISION_WIDE
                                     : D_CFG_MATH_EXPR_PRECISION_PAIRS );

        D_TESTS_EXPECT( (d_tests_integrated("exp(-x ^ 2)", below, infinite) ==
                             "1.772453850905516")                           &&
                        (d_tests_integrated("exp(-x ^ 2)", below, infinite,
                                            D_MATH_EXPR_TYPE_FLOAT) ==
                             "1.7724539")                                   &&
                        (d_tests_integrated("exp(-x ^ 2)", below, infinite,
                                            D_MATH_EXPR_TYPE_VALUE) ==
                             d_tests_integrated("exp(-x ^ 2)", below,
                                                infinite,
                                                D_MATH_EXPR_TYPE_LONG_DOUBLE))
                                                                            &&
                        (d_tests_integrated("x * y", zero, one) == "3.5")   &&
                        (d_tests_integrated("x * y", one, zero) == "-3.5")  &&
                        (d_tests_integrated("x * y", zero,
                                            d_math_value_from_ratio(1, 2),
                                            D_MATH_EXPR_TYPE_FLOAT) ==
                             "0.875"),
                        "integrals in each type, over an infinite range, and "
                        "of a binding's value");
        D_TESTS_EXPECT( (d_tests_integrated("1 / x", zero, one,
                                            D_MATH_EXPR_TYPE_DOUBLE, D_NULLPTR,
                                            &report).find(
                             "error: expr_integrate<Type>: no integral within "
                             "the tolerance") == 0u)                        &&
                        (report.points > 0u)                                &&
                        (report.pieces > 0u)                                &&
                        (report.error >
                             (std::numeric_limits<long double>::max)())     &&
                        (d_tests_integrated("x", zero,
                                            d_math_value_from_bool(true)) ==
                             "error: a bound is no real number")            &&
                        (d_tests_integrated("x + z", zero, one) ==
                             "error: the variable z is bound to no value")  &&
                        (d_tests_integrated("x", zero, one,
                                            static_cast<
                                                enum dj_math_expr_type>(7)) ==
                             "error: no type of that number"),
                        "one with no value, a bound that is no real number, a "
                        "variable of no value and a type there is not");

        simpson.rule         = D_CFG_MATH_EXPR_QUADRATURE_SIMPSON;
        simpson.subintervals = 2u;
        any.tolerance        = -1.0L;
        D_TESTS_EXPECT( (d_tests_integrated("exp(x)", zero, one,
                                            D_MATH_EXPR_TYPE_DOUBLE, D_NULLPTR,
                                            &report) ==
                             "1.7182818284590453")             &&
                        (report.error > 0.0L)                  &&
                        (report.error < 1.0e-14L)              &&
                        (report.points > 200u)                 &&
                        (report.pieces == 8u)                  &&
                        (report.precision == finest)           &&
                        (d_tests_integrated("x ^ 3", zero, one,
                                            D_MATH_EXPR_TYPE_DOUBLE, &simpson,
                                            &none) == "0.25")  &&
                        (none.points == 0u)                    &&
                        (none.error == 0.0L)                   &&
                        (none.precision ==
                             D_CFG_MATH_EXPR_PRECISION_OWN)    &&
                        (d_tests_integrated("x ^ (-99/100)", zero, one,
                                            D_MATH_EXPR_TYPE_DOUBLE, &any)
                             .compare(0u, 6u, "error:") != 0),
                        "what an integral tells; by a rule that does not "
                        "adapt; and the last answer, whatever its error");

        // each option out of its range, alone
        options           wrong[9];
        const long double nan     =
            std::numeric_limits<long double>::quiet_NaN();
        bool              refused = true;

        for (std::size_t i = 0u; i < 9u; ++i)
        {
            wrong[i] = d_math_expr_quadrature_options_default();
        }

        wrong[0].rule         = 0;
        wrong[1].rule         = 9;
        wrong[2].relative_to  = 3;
        wrong[3].precision    = 0;
        wrong[4].subintervals = 0u;
        wrong[5].levels       = 1u;
        wrong[6].pieces       = 0u;
        wrong[7].points       = 0u;
        wrong[8].tolerance    = nan;

        for (std::size_t i = 0u; i < 9u; ++i)
        {
            refused = ( (d_tests_integrated("x", zero, one,
                                            D_MATH_EXPR_TYPE_DOUBLE,
                                            &wrong[i]) ==
                             "error: an option of the integral is out of its "
                             "range") &&
                        (refused) );
        }

        D_TESTS_EXPECT(refused, "each option out of its range, refused");

        return;
    }

    // d_tests_derivatives_at
    //   derivatives at a point in each type, by each option, and those there
    // are not.
    void
    d_tests_derivatives_at()
    {
        const struct dj_math_value             three =
            d_math_value_from_int(3);
        struct dj_math_expr_difference_options step  =
            d_math_expr_difference_options_default();

        step.method = D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL;
        step.step   = 0.5L;
        D_TESTS_EXPECT( (d_tests_derived_at("x ^ 2 * y", three,
                                            D_MATH_EXPR_TYPE_DOUBLE,
                                            &step) == "42")           &&
                        (d_tests_derived_at("x ^ 2 * y", three,
                                            D_MATH_EXPR_TYPE_FLOAT,
                                            &step) == "42")           &&
                        (d_tests_derived_at("x ^ 2 * y", three,
                                            D_MATH_EXPR_TYPE_VALUE,
                                            &step) == "42")           &&
                        (std::fabs(std::strtod(
                                       d_tests_derived_at("x ^ 2 * y", three)
                                           .c_str(),
                                       D_NULLPTR) - 42.0) < 1.0e-10)  &&
                        (std::fabs(std::strtod(
                                       d_tests_derived_at("abs(x)", three)
                                           .c_str(),
                                       D_NULLPTR) - 1.0) < 1.0e-12),
                        "derivatives at a point, by a step given and by "
                        "Ridders' extrapolation");
        step.method = 5;
        D_TESTS_EXPECT( (d_tests_derived_at("x", three,
                                            D_MATH_EXPR_TYPE_DOUBLE,
                                            &step) ==
                             "error: an option of the difference is out of its "
                             "range")                                       &&
                        ( (step.method = 1), (step.step = -1.0L),
                          (d_tests_derived_at("x", three,
                                              D_MATH_EXPR_TYPE_DOUBLE,
                                              &step) ==
                               "error: an option of the difference is out of "
                               "its range") )                               &&
                        (d_tests_derived_at("x",
                                            d_math_value_from_bool(true)) ==
                             "error: the point is no real number")          &&
                        (d_tests_derived_at("x + z", three) ==
                             "error: the variable z is bound to no value")  &&
                        (d_tests_derived_at("x", three,
                                            static_cast<
                                                enum dj_math_expr_type>(0)) ==
                             "error: no type of that number"),
                        "an option out of its range, a point that is no real "
                        "number, a variable of no value and a type there is "
                        "not");

        return;
    }

    // d_tests_numeric_nulls
    //   integrate and derivative_at, given nothing where they need something.
    void
    d_tests_numeric_nulls()
    {
        const d_tests_held                    held("x");
        const struct dj_math_expr_binding     unnamed =
            { D_NULLPTR, d_math_value_from_int(1) };
        const struct dj_math_expr_binding     point   =
            { "x", d_math_value_from_int(1) };
        const struct dj_math_expr_range       range   =
            { "x", d_math_value_from_int(0), d_math_value_from_int(1) };
        const struct dj_math_expr_range       nameless =
            { D_NULLPTR, d_math_value_from_int(0), d_math_value_from_int(1) };
        struct dj_math_expr_quadrature_report report  =
            { 1.0L, 2u, 3u, 0 };
        struct dj_math_value                  value   =
            d_math_value_from_int(5);
        const enum dj_math_expr_type          type    =
            D_MATH_EXPR_TYPE_DOUBLE;
        const enum dj_math_expr_status        bad     =
            D_MATH_EXPR_STATUS_INVALID_ARGUMENT;

        D_TESTS_EXPECT( (d_math_expr_integrate(D_NULLPTR, &range, D_NULLPTR,
                                               0u, type, D_NULLPTR, &value,
                                               &report, D_NULLPTR) == bad)    &&
                        (value.kind == D_MATH_VALUE_NONE)                     &&
                        (report.error == 0.0L)                                &&
                        (report.points == 0u)                                 &&
                        (report.precision ==
                             D_CFG_MATH_EXPR_PRECISION_OWN)                   &&
                        (d_math_expr_integrate(held.expr, D_NULLPTR,
                                               D_NULLPTR, 0u, type, D_NULLPTR,
                                               &value, D_NULLPTR,
                                               D_NULLPTR) == bad)             &&
                        (d_math_expr_integrate(held.expr, &nameless,
                                               D_NULLPTR, 0u, type, D_NULLPTR,
                                               &value, D_NULLPTR,
                                               D_NULLPTR) == bad)             &&
                        (d_math_expr_integrate(held.expr, &range, D_NULLPTR,
                                               1u, type, D_NULLPTR, &value,
                                               D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integrate(held.expr, &range, &unnamed, 1u,
                                               type, D_NULLPTR, &value,
                                               D_NULLPTR, D_NULLPTR) == bad)  &&
                        (d_math_expr_integrate(held.expr, &range, D_NULLPTR,
                                               0u, type, D_NULLPTR, D_NULLPTR,
                                               D_NULLPTR, D_NULLPTR) == bad),
                        "an integral of no expression, over no range or no "
                        "variable, of no bindings, one of no name, and nowhere "
                        "to give it");
        D_TESTS_EXPECT( (d_math_expr_derivative_at(D_NULLPTR, &point, D_NULLPTR,
                                                   0u, type, D_NULLPTR, &value,
                                                   D_NULLPTR) == bad)  &&
                        (d_math_expr_derivative_at(held.expr, D_NULLPTR,
                                                   D_NULLPTR, 0u, type,
                                                   D_NULLPTR, &value,
                                                   D_NULLPTR) == bad)  &&
                        (d_math_expr_derivative_at(held.expr, &unnamed,
                                                   D_NULLPTR, 0u, type,
                                                   D_NULLPTR, &value,
                                                   D_NULLPTR) == bad)  &&
                        (d_math_expr_derivative_at(held.expr, &point, D_NULLPTR,
                                                   1u, type, D_NULLPTR, &value,
                                                   D_NULLPTR) == bad)  &&
                        (d_math_expr_derivative_at(held.expr, &point, &unnamed,
                                                   1u, type, D_NULLPTR, &value,
                                                   D_NULLPTR) == bad)  &&
                        (d_math_expr_derivative_at(held.expr, &point, D_NULLPTR,
                                                   0u, type, D_NULLPTR,
                                                   D_NULLPTR,
                                                   D_NULLPTR) == bad),
                        "a derivative of no expression, at no point or of no "
                        "variable, of no bindings, one of no name, and nowhere "
                        "to give it");

        return;
    }

    //==========================================================================
    // 6.  MEMORY
    //==========================================================================

#if RE_STD_HAS_EXCEPTIONS
    // d_tests_short_of_memory
    //   one text read, simplified, differentiated, its derivative's
    // antiderivative found, evaluated and integrated, with the _failing-th
    // allocation refused: whether each call that did not end OK said NO_MEMORY
    // and gave nothing; and in _done, whether all ended OK.
    bool
    d_tests_short_of_memory(
        std::size_t _failing,
        bool*       _done
    )
    {
        static const char                      text[] =
            "sin(x ^ 2) / 3 + sum(k * x, k, 1, 4) + [1, 2][1]";
        const struct dj_math_expr_binding      x      =
            { "x", d_math_value_from_ratio(1, 3) };
        const struct dj_math_expr_range        range  =
            { "x", d_math_value_from_int(0), d_math_value_from_int(1) };
        struct dj_math_expr_quadrature_options few    =
            d_math_expr_quadrature_options_default();
        struct dj_math_expr*                   made[4] =
            { D_NULLPTR, D_NULLPTR, D_NULLPTR, D_NULLPTR };
        struct dj_math_value                   value  = d_math_value_none();
        enum dj_math_expr_status               status = D_MATH_EXPR_STATUS_OK;
        bool                                   told   = true;

        few.pieces = 1u;

        g_allocations = 0u;
        g_failing     = _failing;
        status        = d_math_expr_parse(text,
                                          sizeof(text) - 1u,
                                          D_NULLPTR,
                                          &made[0],
                                          D_NULLPTR);
        told          = ( (status == D_MATH_EXPR_STATUS_OK) ==
                              (made[0] != D_NULLPTR) );

        if (status == D_MATH_EXPR_STATUS_OK)
        {
            status = d_math_expr_simplify(made[0],
                                          &made[1],
                                          D_NULLPTR);
            told   = ( ( (status == D_MATH_EXPR_STATUS_OK) ==
                             (made[1] != D_NULLPTR) ) &&
                       (told) );
        }

        if (status == D_MATH_EXPR_STATUS_OK)
        {
            status = d_math_expr_derivative(made[1],
                                            "x",
                                            1u,
                                            D_NULLPTR,
                                            &made[2],
                                            D_NULLPTR);
            told   = ( ( (status == D_MATH_EXPR_STATUS_OK) ==
                             (made[2] != D_NULLPTR) ) &&
                       (told) );
        }

        if (status == D_MATH_EXPR_STATUS_OK)
        {
            status = d_math_expr_antiderivative(made[2],
                                                "x",
                                                D_NULLPTR,
                                                &made[3],
                                                D_NULLPTR,
                                                D_NULLPTR);
            told   = ( ( (status == D_MATH_EXPR_STATUS_OK) ==
                             (made[3] != D_NULLPTR) ) &&
                       (told) );
        }

        if (status == D_MATH_EXPR_STATUS_OK)
        {
            status = d_math_expr_evaluate(made[2],
                                          &x,
                                          1u,
                                          D_MATH_EXPR_TYPE_VALUE,
                                          D_NULLPTR,
                                          &value,
                                          D_NULLPTR);
            told   = ( ( (status == D_MATH_EXPR_STATUS_OK) ||
                         (value.kind == D_MATH_VALUE_NONE) ) &&
                       (told) );
        }

        if (status == D_MATH_EXPR_STATUS_OK)
        {
            d_math_value_release(&value);
            status = d_math_expr_integrate(made[2],
                                           &range,
                                           D_NULLPTR,
                                           0u,
                                           D_MATH_EXPR_TYPE_DOUBLE,
                                           &few,
                                           &value,
                                           D_NULLPTR,
                                           D_NULLPTR);
            told   = ( ( (status == D_MATH_EXPR_STATUS_OK) ||
                         (value.kind == D_MATH_VALUE_NONE) ) &&
                       (told) );
        }

        g_failing = 0u;
        *_done    = (status == D_MATH_EXPR_STATUS_OK);
        d_math_value_release(&value);
        d_math_expr_free(made[3]);
        d_math_expr_free(made[2]);
        d_math_expr_free(made[1]);
        d_math_expr_free(made[0]);

        return ( (told) &&
                 ( (*_done) ||
                   (status == D_MATH_EXPR_STATUS_NO_MEMORY) ) );
    }

    // d_tests_memory
    //   each allocation refused in turn, until there is none left to refuse;
    // none, where a memory checker has put its own operator new in place of
    // this program's.
    void
    d_tests_memory()
    {
        bool        done = false;
        bool        told = true;
        std::size_t n    = 0u;

        while (!done)
        {
            ++n;
            told = ( (d_tests_short_of_memory(n, &done)) &&
                     (told) );

            // every allocation was refused once
            if ( (done) &&
                 (g_allocations >= n) )
            {
                done = false;
            }
        }

        D_TESTS_EXPECT( (told) &&
                        ( (n > 100u) ||
                          (g_allocations == 0u) ),
                        "memory that runs out: NO_MEMORY, and nothing given");

        return;
    }
#endif  // RE_STD_HAS_EXCEPTIONS

    //==========================================================================
    // 7.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   every part, from the language's floor.
    void
    d_tests_module()
    {
        d_tests_defaults();
        d_tests_parse();
        d_tests_message();
        d_tests_holds();
        d_tests_terms();
        d_tests_antiderivatives();
        d_tests_values();
        d_tests_value_texts();
        d_tests_context();
        d_tests_nulls();
        d_tests_integrals();
        d_tests_derivatives_at();
        d_tests_numeric_nulls();
#if RE_STD_HAS_EXCEPTIONS
        d_tests_memory();
#endif  // RE_STD_HAS_EXCEPTIONS

        return;
    }
}  // namespace

#else

namespace
{
    //==========================================================================
    // 7.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   in the language's default form, the options alone, from its floor.
    void
    d_tests_module()
    {
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        d_tests_defaults();
#else
        D_TESTS_EXPECT( (d_math_expr_syntax_default().redeclaration ==
                             D_CFG_MATH_EXPR_REDECLARE),
                        "the syntax made by default, below the language's "
                        "floor");
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER, and the entry

int
main(void)
{
    d_tests_module();

    std::printf("t_expr_entry_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return ( (g_failures == 0) ? 0 : 1 );
}
