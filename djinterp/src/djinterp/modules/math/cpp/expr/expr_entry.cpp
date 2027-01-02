/*******************************************************************************
* djinterp [math]                                                 expr_entry.cpp
*
* The run-time expression language's entry for C (math/c/expr/expr.h), over
* C++'s handle, math::expr (math/cpp/expr/expr.hpp).
*   Each call checks what it is given, turns C's options into C++'s, member for
* member, and does what the handle's member of that name does. Where the
* language answers with an error, the caller's takes its status, by number, its
* place, and as much of its message as there is room for.
*   NOTHING THROWN REACHES C. The language throws nothing of its own, and the
* standard library's containers throw only where memory runs out, so whatever
* is caught here is that. A build without exceptions has nothing to catch.
*   BUILDING IT (S778). As C++11 or above, with the program's knobs, and linked
* with the parser's C units. With D_CFG_MATH_EXPR_COMPILED 1 (cfg_expr.h) it
* takes seconds, and expr.cpp is linked too. With 0 it is empty, as expr.cpp is,
* unless D_CFG_MATH_EXPR_ENTRY is 1: then it compiles the language itself,
* minutes of it at -O2, as any unit that uses it does. Below C++11 it is empty,
* as the language is.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/math/cpp/expr/expr_entry.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/math/c/expr/expr.h"  // corresponding header
// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h"  // the knobs

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_CFG_MATH_EXPR_ENTRY) )

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcpy, std::strlen
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr.hpp"  // the language
#include "../../../../../../inc/djinterp/modules/math/cpp/value.hpp"  // math::value


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_math_expr
//   struct: an expression as C holds it: C++'s handle, one with no error in it;
// and its variables' names, in the order they are first read.
struct dj_math_expr
{
    djinterp::math::expr     handle;
    std::vector<std::string> variables;

    explicit dj_math_expr(
        const djinterp::math::expr& _handle
    )
        : handle(_handle),
          variables(djinterp::math::expr_variables(_handle.term()))
    {}
};

NS_DJINTERP
NS_MATH

// D_INTERNAL_MATH_EXPR_STATUS_IS
//   macro: whether C's status _c is C++'s status _cpp, by number.
#define D_INTERNAL_MATH_EXPR_STATUS_IS(_c, _cpp)                               \
    (static_cast<int>(D_MATH_EXPR_STATUS_##_c) ==                              \
         static_cast<int>(expr_status::_cpp))

// each of C++'s statuses by its number in C, so that a cast turns one into the
// other
D_STATIC_ASSERT( (D_INTERNAL_MATH_EXPR_STATUS_IS(NOT_YET,
                                                 not_yet))             &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(BAD_CHARACTER,
                                                 bad_character))       &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(UNEXPECTED_TOKEN,
                                                 unexpected_token))    &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(MISSING_OPERAND,
                                                 missing_operand))     &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(UNBALANCED,
                                                 unbalanced))          &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(UNBOUND_VARIABLE,
                                                 unbound_variable))    &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(UNKNOWN_NAME,
                                                 unknown_name))        &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(WRONG_ARITY,
                                                 wrong_arity))         &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(BAD_SHAPE,
                                                 bad_shape))           &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(NOT_DIFFERENTIABLE,
                                                 not_differentiable))  &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(NO_CONVERGENCE,
                                                 no_convergence))      &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(NO_CLOSED_FORM,
                                                 no_closed_form))      &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(BAD_BINDING,
                                                 bad_binding))         &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(NOT_EXPANDED,
                                                 not_expanded))        &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(BAD_BOUND,
                                                 bad_bound))           &&
                 (D_INTERNAL_MATH_EXPR_STATUS_IS(TOO_MANY_TERMS,
                                                 too_many_terms)),
                 "expr.h: each status of the language must be expr_status's");

#undef D_INTERNAL_MATH_EXPR_STATUS_IS

D_STATIC_ASSERT( (D_MATH_EXPR_NO_OFFSET == expr_no_offset),
                 "expr.h: an error with no place must be expr_common.hpp's");

/**
 * @brief Fills a caller's error, and gives its status.
 *
 * @param[out] _error    the error; or null.
 * @param[in]  _status   the status.
 * @param[in]  _offset   the place in the text; or D_MATH_EXPR_NO_OFFSET.
 * @param[in]  _message  the message, cut where there is no room for all of it.
 * @return `_status`.
 */
static
enum dj_math_expr_status
entry_said(
    struct dj_math_expr_error* _error,
    enum dj_math_expr_status   _status,
    std::size_t                _offset,
    const char*                _message
)
{
    // no error to fill
    if (_error == D_NULLPTR)
    {
        return _status;
    }

    const std::size_t whole  = std::strlen(_message);
    const std::size_t length = ( (whole < D_MATH_EXPR_MESSAGE_SIZE)
                                     ? whole
                                     : D_MATH_EXPR_MESSAGE_SIZE - 1u );

    _error->status = _status;
    _error->offset = _offset;
    std::memcpy(_error->message, _message, length);
    _error->message[length] = '\0';

    return _status;
}

/**
 * @brief Fills a caller's error with one of the language's, and gives its
 *        status.
 *
 * @param[out] _error  the caller's error; or null.
 * @param[in]  _what   the language's.
 * @return its status, C's.
 */
static
enum dj_math_expr_status
entry_failed(
    struct dj_math_expr_error* _error,
    const expr_error&          _what
)
{
    return entry_said(_error,
                      static_cast<enum dj_math_expr_status>(_what.status),
                      _what.offset,
                      _what.message.c_str());
}

/**
 * @brief Says that a call was given what it does not take.
 *
 * @param[out] _error  the caller's error; or null.
 * @param[in]  _what   what, in words.
 * @return D_MATH_EXPR_STATUS_INVALID_ARGUMENT.
 */
static
enum dj_math_expr_status
entry_refused(
    struct dj_math_expr_error* _error,
    const char*                _what
)
{
    return entry_said(_error,
                      D_MATH_EXPR_STATUS_INVALID_ARGUMENT,
                      D_MATH_EXPR_NO_OFFSET,
                      _what);
}

/**
 * @brief Runs a call's work, so that nothing it throws reaches the caller.
 *
 * @param[out] _error  the caller's error; or null.
 * @param[in]  _work   the work, which gives a status.
 * @return its status; or D_MATH_EXPR_STATUS_NO_MEMORY, said, where it threw.
 */
template<typename Work>
static
enum dj_math_expr_status
entry_guarded(
    struct dj_math_expr_error* _error,
    const Work&                _work
)
{
    D_TRY
    {
        return _work();
    }
    D_CATCH_ALL
    {
        return entry_said(_error,
                          D_MATH_EXPR_STATUS_NO_MEMORY,
                          D_MATH_EXPR_NO_OFFSET,
                          "memory ran out");
    }
}

/**
 * @brief Gives a caller the expression a handle holds, or the error it holds.
 *
 * @param[in]  _handle  the handle.
 * @param[out] _expr    receives the expression.
 * @param[out] _error   the caller's error; or null.
 * @return D_MATH_EXPR_STATUS_OK, or the status of the handle's error.
 */
static
enum dj_math_expr_status
entry_made(
    const expr&                _handle,
    struct dj_math_expr**      _expr,
    struct dj_math_expr_error* _error
)
{
    // an error, not an expression
    if (!_handle.ok())
    {
        return entry_failed(_error,
                            _handle.error());
    }

    *_expr = new dj_math_expr(_handle);

    return entry_said(_error,
                      D_MATH_EXPR_STATUS_OK,
                      D_MATH_EXPR_NO_OFFSET,
                      "");
}

/**
 * @brief Whether _x is one of an option's values, which cfg_expr.h numbers
 *        from 1.
 *
 * @param[in] _x     the value.
 * @param[in] _last  the last of them.
 * @return `true` if it is.
 */
static
bool
entry_named(
    int _x,
    int _last
)
{
    return ( (_x >= 1) &&
             (_x <= _last) );
}

/**
 * @brief Turns C's syntax into C++'s.
 *
 * @param[in]  _from  C's; or null, for the one made by default.
 * @param[out] _to    C++'s.
 * @return `true`; `false` where a member is out of its range.
 */
static
bool
entry_syntax_of(
    const struct dj_math_expr_syntax* _from,
    expr_syntax&                      _to
)
{
    // made by default
    if (_from == D_NULLPTR)
    {
        return true;
    }

    // a place there is not, no word, or a redeclaration there is not
    if ( (_from->declarations >
              static_cast<unsigned>(D_MATH_EXPR_DECLARE_EVERY))  ||
         (_from->declaration_word == D_NULLPTR)                  ||
         (!entry_named(_from->redeclaration,
                       D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT)) )
    {
        return false;
    }

    _to.implied_multiplication = _from->implied_multiplication;
    _to.absolute_bars          = _from->absolute_bars;
    _to.declarations           = _from->declarations;
    _to.declaration_word       = _from->declaration_word;
    _to.redeclaration          =
        static_cast<expr_redeclaration>(_from->redeclaration);

    return true;
}

/**
 * @brief Turns C's options of an integral into C++'s.
 *
 * @param[in]  _from  C's; or null, for those made by default.
 * @param[out] _to    C++'s.
 * @return `true`; `false` where a member is out of its range, or the tolerance
 *         is a NaN.
 */
static
bool
entry_quadrature_of(
    const struct dj_math_expr_quadrature_options* _from,
    expr_quadrature_options&                      _to
)
{
    // made by default
    if (_from == D_NULLPTR)
    {
        return true;
    }

    // a choice there is not, or a number out of its range, as a NaN is
    if ( (!entry_named(_from->rule, D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC))  ||
         (!entry_named(_from->relative_to, D_CFG_MATH_EXPR_SCALE_TERMS))    ||
         (!entry_named(_from->precision, D_CFG_MATH_EXPR_PRECISION_PAIRS))  ||
         (_from->subintervals < 1u)                                         ||
         (_from->levels < 2u)                                               ||
         (_from->pieces < 1u)                                               ||
         (_from->points < 1u)                                               ||
         (!(_from->tolerance < 1.0L)) )
    {
        return false;
    }

    _to.rule         = static_cast<expr_quadrature>(_from->rule);
    _to.subintervals = _from->subintervals;
    _to.levels       = _from->levels;
    _to.tolerance    = _from->tolerance;
    _to.pieces       = _from->pieces;
    _to.points       = _from->points;
    _to.epsilons     = _from->epsilons;
    _to.relative_to  = static_cast<expr_series_scale>(_from->relative_to);
    _to.precision    = static_cast<expr_working_precision>(_from->precision);
    _to.exact        = _from->exact;
    _to.exact_steps  = _from->exact_steps;

    return true;
}

/**
 * @brief Turns C's options of an antiderivative into C++'s.
 *
 * @param[in]  _from  C's; or null, for those made by default.
 * @param[out] _to    C++'s.
 * @return `true`; `false` for a way to write a logarithm there is not.
 */
static
bool
entry_antiderivative_of(
    const struct dj_math_expr_antiderivative_options* _from,
    expr_antiderivative_options&                      _to
)
{
    // made by default
    if (_from == D_NULLPTR)
    {
        return true;
    }

    if (!entry_named(_from->logarithm, D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE))
    {
        return false;
    }

    _to.logarithm = static_cast<expr_logarithm>(_from->logarithm);
    _to.generic   = _from->generic;
    _to.proved    = _from->proved;
    _to.steps     = _from->steps;

    return true;
}

/**
 * @brief Turns C's options of a derivative at a point into C++'s.
 *
 * @param[in]  _from  C's; or null, for those made by default.
 * @param[out] _to    C++'s.
 * @return `true`; `false` where a member is out of its range, or the step is a
 *         NaN.
 */
static
bool
entry_difference_of(
    const struct dj_math_expr_difference_options* _from,
    expr_difference_options&                      _to
)
{
    // made by default
    if (_from == D_NULLPTR)
    {
        return true;
    }

    // a difference there is not, or no step
    if ( (!entry_named(_from->method, D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS)) ||
         (!(_from->step >= 0.0L)) )
    {
        return false;
    }

    _to.method = static_cast<expr_difference>(_from->method);
    _to.step   = _from->step;

    return true;
}

/**
 * @brief Turns C's context into C++'s.
 *
 * @param[in]  _from  C's; or null, for the one made by default.
 * @param[out] _to    C++'s.
 * @return `true`; `false` where a member is out of its range, or a tolerance
 *         or a step is a NaN.
 */
static
bool
entry_context_of(
    const struct dj_math_expr_context* _from,
    expr_context&                      _to
)
{
    // made by default
    if (_from == D_NULLPTR)
    {
        return true;
    }

    const struct dj_math_expr_series_options& series = _from->series;
    const struct dj_math_expr_limit_options&  limits = _from->limits;

    // a choice there is not
    if ( (!entry_named(_from->summation, D_CFG_MATH_EXPR_SUMMATION_PAIRS))  ||
         (!entry_named(_from->failures, D_CFG_MATH_EXPR_FAILURE_ERROR))     ||
         (!entry_named(series.method, D_CFG_MATH_EXPR_SERIES_AUTOMATIC))    ||
         (!entry_named(series.relative_to, D_CFG_MATH_EXPR_SCALE_TERMS))    ||
         (!entry_named(series.precision, D_CFG_MATH_EXPR_PRECISION_PAIRS))  ||
         (!entry_named(limits.side, D_CFG_MATH_EXPR_LIMIT_RIGHT))           ||
         (!entry_named(limits.method, D_CFG_MATH_EXPR_LIMIT_AUTOMATIC))     ||
         (!entry_named(limits.precision, D_CFG_MATH_EXPR_PRECISION_PAIRS)) )
    {
        return false;
    }

    // a number out of its range, or a NaN, which is in none
    if ( (series.terms < 1u)            ||
         (!(series.tolerance >= 0.0L))  ||
         (!(series.tolerance < 1.0L))   ||
         (!(limits.tolerance >= 0.0L))  ||
         (!(limits.tolerance < 1.0L))   ||
         (!(limits.step >= 0.0L))       ||
         (!entry_quadrature_of(&_from->integrals,
                               _to.integrals)) )
    {
        return false;
    }

    _to.real_results       = _from->real_results;
    _to.sums.summation     = static_cast<expr_summation>(_from->summation);
    _to.series.method      = static_cast<expr_series_method>(series.method);
    _to.series.terms       = series.terms;
    _to.series.tolerance   = series.tolerance;
    _to.series.epsilons    = series.epsilons;
    _to.series.relative_to =
        static_cast<expr_series_scale>(series.relative_to);
    _to.series.precision   =
        static_cast<expr_working_precision>(series.precision);
    _to.series.exact       = series.exact;
    _to.limits.side        = static_cast<expr_limit_side>(limits.side);
    _to.limits.method      = static_cast<expr_limit_method>(limits.method);
    _to.limits.precision   =
        static_cast<expr_working_precision>(limits.precision);
    _to.limits.step        = limits.step;
    _to.limits.tolerance   = limits.tolerance;
    _to.limits.epsilons    = limits.epsilons;
    _to.limits.steps       = limits.steps;
    _to.limits.generic     = limits.generic;
    _to.most_terms         = _from->most_terms;
    _to.failures           = static_cast<expr_failure>(_from->failures);

    return true;
}

/**
 * @brief Turns C's bindings into C++'s, each one holder more of the caller's
 *        value.
 *
 * @param[in]  _from   C's; may be null where _count is 0.
 * @param[in]  _count  how many there are.
 * @param[out] _to     C++'s.
 * @return `true`; `false` where one has no name.
 */
static
bool
entry_bindings_of(
    const struct dj_math_expr_binding* _from,
    std::size_t                        _count,
    expr_bindings&                     _to
)
{
    for (std::size_t i = 0u; i < _count; ++i)
    {
        // of no name
        if (_from[i].name == D_NULLPTR)
        {
            return false;
        }

        _to.at(_from[i].name,
               value::adopt(d_math_value_retain(_from[i].value)));
    }

    return true;
}

/**
 * @brief Gives a caller the value a fold came to, or its error.
 *
 * @param[in]  _answer  the fold's answer, a value or a number of a type.
 * @param[out] _value   receives the value, its hold the caller's.
 * @param[out] _error   the caller's error; or null.
 * @return D_MATH_EXPR_STATUS_OK, or the error's status.
 */
template<typename Type>
static
enum dj_math_expr_status
entry_evaluated(
    const expr_result<Type>&   _answer,
    struct dj_math_value*      _value,
    struct dj_math_expr_error* _error
)
{
    // an error, not a value
    if (_answer.is_err())
    {
        return entry_failed(_error,
                            _answer.error());
    }

    value held(_answer.value());

    *_value = held.detach();

    return entry_said(_error,
                      D_MATH_EXPR_STATUS_OK,
                      D_MATH_EXPR_NO_OFFSET,
                      "");
}

/**
 * @brief A value as a number of a type, rounded where it is none of its.
 *
 * @param[in]  _value   the value.
 * @param[out] _number  receives the number.
 * @return `true`; `false` for a value that is no real number.
 */
static
bool
entry_number_of(
    const struct dj_math_value& _value,
    float&                      _number
)
{
    return d_math_value_to_f(&_number,
                             _value);
}

static
bool
entry_number_of(
    const struct dj_math_value& _value,
    double&                     _number
)
{
    return d_math_value_to_d(&_number,
                             _value);
}

static
bool
entry_number_of(
    const struct dj_math_value& _value,
    long double&                _number
)
{
    return d_math_value_to_ld(&_number,
                              _value);
}

/**
 * @brief Gives a caller an integral in a type, and what it tells of itself.
 *
 * @param[in]  _handle    the integrand.
 * @param[in]  _range     its variable, and the range.
 * @param[in]  _bindings  its other variables' values.
 * @param[in]  _options   how it is computed.
 * @param[out] _value     receives the integral.
 * @param[out] _report    receives what it tells; or null.
 * @param[out] _error     the caller's error; or null.
 * @return D_MATH_EXPR_STATUS_OK, or the error's status.
 */
template<typename Type>
static
enum dj_math_expr_status
entry_integrated(
    const expr&                            _handle,
    const struct dj_math_expr_range&       _range,
    const expr_bindings&                   _bindings,
    const expr_quadrature_options&         _options,
    struct dj_math_value*                  _value,
    struct dj_math_expr_quadrature_report* _report,
    struct dj_math_expr_error*             _error
)
{
    Type                   from = Type(0);
    Type                   to   = Type(0);
    expr_quadrature_report told;

    // a bound that is no place on the real line
    if ( (!entry_number_of(_range.from, from)) ||
         (!entry_number_of(_range.to, to)) )
    {
        return entry_refused(_error,
                             "a bound is no real number");
    }

    const enum dj_math_expr_status status = entry_evaluated(
        _handle.integrate<Type>(_range.name,
                                from,
                                to,
                                _bindings,
                                _options,
                                &told),
        _value,
        _error);

    // what it tells, where it is asked
    if (_report != D_NULLPTR)
    {
        _report->error     = told.error;
        _report->points    = told.points;
        _report->pieces    = told.pieces;
        _report->precision = static_cast<int>(told.precision);
    }

    return status;
}

/**
 * @brief Gives a caller a derivative at a point in a type.
 *
 * @param[in]  _handle    the expression.
 * @param[in]  _point     its variable, and the point.
 * @param[in]  _bindings  its other variables' values.
 * @param[in]  _options   the difference and its step.
 * @param[out] _value     receives the derivative.
 * @param[out] _error     the caller's error; or null.
 * @return D_MATH_EXPR_STATUS_OK, or the error's status.
 */
template<typename Type>
static
enum dj_math_expr_status
entry_derived_at(
    const expr&                        _handle,
    const struct dj_math_expr_binding& _point,
    const expr_bindings&               _bindings,
    const expr_difference_options&     _options,
    struct dj_math_value*              _value,
    struct dj_math_expr_error*         _error
)
{
    Type at = Type(0);

    // no place on the real line
    if (!entry_number_of(_point.value, at))
    {
        return entry_refused(_error,
                             "the point is no real number");
    }

    return entry_evaluated(_handle.derivative_at<Type>(_point.name,
                                                       at,
                                                       _bindings,
                                                       _options),
                           _value,
                           _error);
}

/**
 * @brief Gives a sink a text, in one write.
 *
 * @param[in] _sink  the sink.
 * @param[in] _text  the text.
 * @return `true` where it took it all, or there is none of it.
 */
static
bool
entry_written(
    struct dj_pack_sink _sink,
    const std::string&  _text
)
{
    return ( (_text.empty()) ||
             (_sink.write(_sink.context,
                          _text.data(),
                          _text.size()) == _text.size()) );
}

/**
 * @brief Whether one pair of round brackets holds a whole text: the first
 *        character opens it and the last closes it.
 *
 * @param[in] _text  the text, its brackets balanced.
 * @return `true` if one does.
 */
static
bool
entry_bracketed(
    const std::string& _text
)
{
    // no bracket at an end
    if ( (_text.size() < 2u)  ||
         (_text[0u] != '(')   ||
         (_text[_text.size() - 1u] != ')') )
    {
        return false;
    }

    std::size_t depth = 0u;

    // the first bracket, closed before the last character or by it
    for (std::size_t i = 0u; i + 1u < _text.size(); ++i)
    {
        depth += ( (_text[i] == '(') ? 1u : 0u );
        depth -= ( (_text[i] == ')') ? 1u : 0u );

        if (depth == 0u)
        {
            return false;
        }
    }

    return true;
}

NS_END  // math
NS_END  // djinterp

// m
//   namespace: the language's, as the calls below, which are C's, name it.
namespace m = djinterp::math;


//==============================================================================
// 2.  AN EXPRESSION
//==============================================================================

/*
d_math_expr_parse
  C++'s parse, over a copy of the text.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_parse(
    const char*                       _text,
    size_t                            _length,
    const struct dj_math_expr_syntax* _syntax,
    struct dj_math_expr**             _expr,
    struct dj_math_expr_error*        _error
)
{
    // nowhere to give the expression
    if (_expr == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_expr = D_NULLPTR;

    // no text
    if ( (_text == D_NULLPTR) &&
         (_length > 0u) )
    {
        return m::entry_refused(_error,
                                "no text");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            m::expr_syntax syntax;

            // a syntax with a member out of its range
            if (!m::entry_syntax_of(_syntax,
                                    syntax))
            {
                return m::entry_refused(_error,
                                        "a member of the syntax is out of "
                                        "its range");
            }

            // std::string takes no null, not even of no bytes
            const std::string text( (_length > 0u) ? _text : "",
                                    _length);

            return m::entry_made(m::parse(text,
                                          syntax),
                                 _expr,
                                 _error);
        });
}

/*
d_math_expr_from_value
  A term of the number, one holder more of the caller's value.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_from_value(
    const struct dj_math_value* _value,
    struct dj_math_expr**       _expr,
    struct dj_math_expr_error*  _error
)
{
    // nowhere to give the expression
    if (_expr == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_expr = D_NULLPTR;

    // no value
    if (_value == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no value");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            const m::value held =
                m::value::adopt(d_math_value_retain(*_value));

            return m::entry_made(m::expr(m::expr_number(held)),
                                 _expr,
                                 _error);
        });
}

/*
d_math_expr_free
  The handle's own release: its terms and its names.
*/
extern "C"
void
d_math_expr_free(
    struct dj_math_expr* _expr
)
{
    delete _expr;

    return;
}

/*
d_math_expr_variable
  The names were read when the expression was made.
*/
extern "C"
const char*
d_math_expr_variable(
    const struct dj_math_expr* _expr,
    size_t                     _index
)
{
    return ( ( (_expr != D_NULLPTR) &&
               (_index < _expr->variables.size()) )
                 ? _expr->variables[_index].c_str()
                 : D_NULLPTR );
}

/*
d_math_expr_write
  C++'s str of the syntax, given to the sink whole.
*/
extern "C"
bool
d_math_expr_write(
    const struct dj_math_expr*        _expr,
    const struct dj_math_expr_syntax* _syntax,
    struct dj_pack_sink               _sink
)
{
    bool written = false;

    // no expression, or nowhere to write it
    if ( (_expr == D_NULLPTR) ||
         (_sink.write == D_NULLPTR) )
    {
        return false;
    }

    return ( (m::entry_guarded(
                  D_NULLPTR,
                  [&]()
                  {
                      m::expr_syntax syntax;

                      written = ( (m::entry_syntax_of(_syntax,
                                                      syntax)) &&
                                  (m::entry_written(
                                       _sink,
                                       _expr->handle.str(syntax))) );

                      return D_MATH_EXPR_STATUS_OK;
                  }) == D_MATH_EXPR_STATUS_OK) &&
             (written) );
}


//==============================================================================
// 3.  COMPUTING
//==============================================================================

/*
d_math_expr_simplify
  C++'s simplify, of the domains the expression declares.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_simplify(
    const struct dj_math_expr* _expr,
    struct dj_math_expr**      _simple,
    struct dj_math_expr_error* _error
)
{
    // nowhere to give the expression
    if (_simple == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_simple = D_NULLPTR;

    // nothing to simplify
    if (_expr == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no expression");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            return m::entry_made(_expr->handle.simplify(),
                                 _simple,
                                 _error);
        });
}

/*
d_math_expr_derivative
  C++'s diff, of the domains the expression declares.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_derivative(
    const struct dj_math_expr* _expr,
    const char*                _variable,
    unsigned                   _order,
    struct dj_math_expr**      _derivative,
    struct dj_math_expr_error* _error
)
{
    // nowhere to give the expression
    if (_derivative == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_derivative = D_NULLPTR;

    // nothing to differentiate, or by nothing
    if ( (_expr == D_NULLPTR) ||
         (_variable == D_NULLPTR) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR) ? "no expression"
                                                     : "no variable");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            return m::entry_made(_expr->handle.diff(_variable,
                                                    _order),
                                 _derivative,
                                 _error);
        });
}

/*
d_math_expr_antiderivative
  C++'s antiderivative, of the domains the expression declares.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_antiderivative(
    const struct dj_math_expr*                        _expr,
    const char*                                       _variable,
    const struct dj_math_expr_antiderivative_options* _options,
    struct dj_math_expr**                             _antiderivative,
    struct dj_math_expr_error*                        _error
)
{
    // nowhere to give the expression
    if (_antiderivative == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_antiderivative = D_NULLPTR;

    // nothing to integrate, or by nothing
    if ( (_expr == D_NULLPTR) ||
         (_variable == D_NULLPTR) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR) ? "no expression"
                                                     : "no variable");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            m::expr_antiderivative_options options;

            if (!m::entry_antiderivative_of(_options,
                                            options))
            {
                return m::entry_refused(_error,
                                        "an option out of its range");
            }

            return m::entry_made(
                _expr->handle.antiderivative(_variable,
                                             m::expr_declarations(),
                                             options),
                _antiderivative,
                _error);
        });
}

/*
d_math_expr_integral
  C++'s integral, of the domains the expression and then its bounds declare.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_integral(
    const struct dj_math_expr*                        _expr,
    const char*                                       _variable,
    const struct dj_math_expr*                        _from,
    const struct dj_math_expr*                        _to,
    const struct dj_math_expr_antiderivative_options* _options,
    struct dj_math_expr**                             _integral,
    struct dj_math_expr_error*                        _error
)
{
    // nowhere to give the expression
    if (_integral == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the expression");
    }

    *_integral = D_NULLPTR;

    // nothing to integrate, by nothing, or over no range
    if ( (_expr == D_NULLPTR)      ||
         (_variable == D_NULLPTR)  ||
         (_from == D_NULLPTR)      ||
         (_to == D_NULLPTR) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR)
                                    ? "no expression"
                                    : ( (_variable == D_NULLPTR)
                                            ? "no variable"
                                            : "no bound" ));
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            m::expr_antiderivative_options options;
            m::expr_declarations           declared =
                _from->handle.declarations();

            if (!m::entry_antiderivative_of(_options,
                                            options))
            {
                return m::entry_refused(_error,
                                        "an option out of its range");
            }

            return m::entry_made(
                _expr->handle.integral(_variable,
                                       _from->handle.term(),
                                       _to->handle.term(),
                                       declared.at(_to->handle.declarations()),
                                       options),
                _integral,
                _error);
        });
}

/*
d_math_expr_evaluate
  C++'s eval, as a value or in a type; each binding is one holder more of the
caller's value for as long as the fold runs.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_evaluate(
    const struct dj_math_expr*         _expr,
    const struct dj_math_expr_binding* _bindings,
    size_t                             _count,
    enum dj_math_expr_type             _type,
    const struct dj_math_expr_context* _context,
    struct dj_math_value*              _value,
    struct dj_math_expr_error*         _error
)
{
    // nowhere to give the value
    if (_value == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the value");
    }

    *_value = d_math_value_none();

    // nothing to evaluate, or no bindings where there are some
    if ( (_expr == D_NULLPTR) ||
         ( (_bindings == D_NULLPTR) &&
           (_count > 0u) ) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR) ? "no expression"
                                                     : "no bindings");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            const m::expr&   handle = _expr->handle;
            m::expr_context  context;
            m::expr_bindings bindings;

            // a context with a member out of its range
            if (!m::entry_context_of(_context,
                                     context))
            {
                return m::entry_refused(_error,
                                        "a member of the context is out of "
                                        "its range");
            }

            // each variable's value
            if (!m::entry_bindings_of(_bindings,
                                      _count,
                                      bindings))
            {
                return m::entry_refused(_error,
                                        "a binding has no name");
            }

            // in values, or in the type asked for
            switch (_type)
            {
                case D_MATH_EXPR_TYPE_VALUE:
                    return m::entry_evaluated(
                        handle.eval(bindings, context),
                        _value,
                        _error);
                case D_MATH_EXPR_TYPE_FLOAT:
                    return m::entry_evaluated(
                        handle.eval<float>(bindings, context),
                        _value,
                        _error);
                case D_MATH_EXPR_TYPE_DOUBLE:
                    return m::entry_evaluated(
                        handle.eval<double>(bindings, context),
                        _value,
                        _error);
                case D_MATH_EXPR_TYPE_LONG_DOUBLE:
                    return m::entry_evaluated(
                        handle.eval<long double>(bindings, context),
                        _value,
                        _error);
                default:
                    return m::entry_refused(_error,
                                            "no type of that number");
            }
        });
}

/*
d_math_expr_integrate
  C++'s integrate, in the type asked for; as a value in long double, as a text's
own integral is.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_integrate(
    const struct dj_math_expr*                    _expr,
    const struct dj_math_expr_range*              _range,
    const struct dj_math_expr_binding*            _bindings,
    size_t                                        _count,
    enum dj_math_expr_type                        _type,
    const struct dj_math_expr_quadrature_options* _options,
    struct dj_math_value*                         _value,
    struct dj_math_expr_quadrature_report*        _report,
    struct dj_math_expr_error*                    _error
)
{
    // nothing told yet
    if (_report != D_NULLPTR)
    {
        _report->error     = 0.0L;
        _report->points    = 0u;
        _report->pieces    = 0u;
        _report->precision = D_CFG_MATH_EXPR_PRECISION_OWN;
    }

    // nowhere to give the value
    if (_value == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the value");
    }

    *_value = d_math_value_none();

    // nothing to integrate, or no bindings where there are some
    if ( (_expr == D_NULLPTR) ||
         ( (_bindings == D_NULLPTR) &&
           (_count > 0u) ) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR) ? "no expression"
                                                     : "no bindings");
    }

    // over nothing
    if ( (_range == D_NULLPTR) ||
         (_range->name == D_NULLPTR) )
    {
        return m::entry_refused(_error,
                                (_range == D_NULLPTR) ? "no range"
                                                      : "no variable");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            const m::expr&             handle = _expr->handle;
            m::expr_quadrature_options options;
            m::expr_bindings           bindings;

            // an option out of its range
            if (!m::entry_quadrature_of(_options,
                                        options))
            {
                return m::entry_refused(_error,
                                        "an option of the integral is out of "
                                        "its range");
            }

            // each other variable's value
            if (!m::entry_bindings_of(_bindings,
                                      _count,
                                      bindings))
            {
                return m::entry_refused(_error,
                                        "a binding has no name");
            }

            // in the type asked for
            switch (_type)
            {
                case D_MATH_EXPR_TYPE_FLOAT:
                    return m::entry_integrated<float>(
                        handle, *_range, bindings, options, _value, _report,
                        _error);
                case D_MATH_EXPR_TYPE_DOUBLE:
                    return m::entry_integrated<double>(
                        handle, *_range, bindings, options, _value, _report,
                        _error);
                case D_MATH_EXPR_TYPE_VALUE:
                case D_MATH_EXPR_TYPE_LONG_DOUBLE:
                    return m::entry_integrated<long double>(
                        handle, *_range, bindings, options, _value, _report,
                        _error);
                default:
                    return m::entry_refused(_error,
                                            "no type of that number");
            }
        });
}

/*
d_math_expr_derivative_at
  C++'s derivative_at, in the type asked for; as a value in long double.
*/
extern "C"
enum dj_math_expr_status
d_math_expr_derivative_at(
    const struct dj_math_expr*                    _expr,
    const struct dj_math_expr_binding*            _point,
    const struct dj_math_expr_binding*            _bindings,
    size_t                                        _count,
    enum dj_math_expr_type                        _type,
    const struct dj_math_expr_difference_options* _options,
    struct dj_math_value*                         _value,
    struct dj_math_expr_error*                    _error
)
{
    // nowhere to give the value
    if (_value == D_NULLPTR)
    {
        return m::entry_refused(_error,
                                "no place for the value");
    }

    *_value = d_math_value_none();

    // nothing to differentiate, or no bindings where there are some
    if ( (_expr == D_NULLPTR) ||
         ( (_bindings == D_NULLPTR) &&
           (_count > 0u) ) )
    {
        return m::entry_refused(_error,
                                (_expr == D_NULLPTR) ? "no expression"
                                                     : "no bindings");
    }

    // at nothing
    if ( (_point == D_NULLPTR) ||
         (_point->name == D_NULLPTR) )
    {
        return m::entry_refused(_error,
                                (_point == D_NULLPTR) ? "no point"
                                                      : "no variable");
    }

    return m::entry_guarded(
        _error,
        [&]()
        {
            const m::expr&             handle = _expr->handle;
            m::expr_difference_options options;
            m::expr_bindings           bindings;

            // an option out of its range
            if (!m::entry_difference_of(_options,
                                        options))
            {
                return m::entry_refused(_error,
                                        "an option of the difference is out of "
                                        "its range");
            }

            // each other variable's value
            if (!m::entry_bindings_of(_bindings,
                                      _count,
                                      bindings))
            {
                return m::entry_refused(_error,
                                        "a binding has no name");
            }

            // in the type asked for
            switch (_type)
            {
                case D_MATH_EXPR_TYPE_FLOAT:
                    return m::entry_derived_at<float>(
                        handle, *_point, bindings, options, _value, _error);
                case D_MATH_EXPR_TYPE_DOUBLE:
                    return m::entry_derived_at<double>(
                        handle, *_point, bindings, options, _value, _error);
                case D_MATH_EXPR_TYPE_VALUE:
                case D_MATH_EXPR_TYPE_LONG_DOUBLE:
                    return m::entry_derived_at<long double>(
                        handle, *_point, bindings, options, _value, _error);
                default:
                    return m::entry_refused(_error,
                                            "no type of that number");
            }
        });
}

/*
d_math_expr_write_value
  The language's renderer writes a number that is no unsigned decimal in
brackets, as an operand is; the pair that holds the whole text is left off.
*/
extern "C"
bool
d_math_expr_write_value(
    const struct dj_math_value* _value,
    struct dj_pack_sink         _sink
)
{
    bool written = false;

    // no value, or nowhere to write it
    if ( (_value == D_NULLPTR) ||
         (_sink.write == D_NULLPTR) )
    {
        return false;
    }

    return ( (m::entry_guarded(
                  D_NULLPTR,
                  [&]()
                  {
                      const m::value held =
                          m::value::adopt(d_math_value_retain(*_value));
                      const std::string text =
                          m::expr_render(m::expr_number(held));

                      written = m::entry_written(
                          _sink,
                          (m::entry_bracketed(text))
                              ? text.substr(1u, text.size() - 2u)
                              : text);

                      return D_MATH_EXPR_STATUS_OK;
                  }) == D_MATH_EXPR_STATUS_OK) &&
             (written) );
}


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER, and the entry
