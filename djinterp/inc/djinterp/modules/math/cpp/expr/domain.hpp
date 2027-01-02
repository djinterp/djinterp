/*******************************************************************************
* djinterp [math]                                                     domain.hpp
*
* Declared domains: what a variable stands for, by name, for the rewrites;
* and what a term is known to be by its form and those declarations.
*   A DOMAIN is what a variable's values are taken from (S274): a complex
* number, the domain of every variable not declared; a real number, a
* positive one or an integer, each a complex number too, of which a rule
* true only there then holds; a quaternion; or a matrix, of a shape where
* one is declared (S251). A real, positive or integer variable commutes
* with every factor; a complex one with every factor but a quaternion's; a
* quaternion or a matrix keeps its place among the factors that do not
* commute, as their literals do (S376).
*   DECLARATIONS give the domains, by name: declare("x", expr_domain::real)
* declares one, and its at(...) the next, as bindings bind values
* (evaluate.hpp): declare("A", 2, 2).at("x", expr_domain::positive). A
* name declared once more takes its last domain. Simplification reads them
* (simplify.hpp); a fold does not, as a declaration is a promise about the
* values a term will be given, not a value.
*   WHAT A TERM IS KNOWN TO BE. A term is known real, positive or an integer
* by its form alone: its numbers, its constants pi and e, its variables'
* domains, and what its operators and functions make of those, below;
* every other term is not known to be, and may be. Known real: a real
* number, pi, e, a variable declared real, positive or an integer; a sum,
* difference, product, quotient, mod, -x or +x of terms known real; a
* power of a base known real to an exponent known an integer, or of a base
* known positive to an exponent known real; exp, exp2, expm1, sin, cos, tan,
* sinh, cosh, tanh, atan, asinh, cbrt, floor, ceil, round, trunc, sign,
* abs, conj, real, imag or arg of an argument known real; atan2, hypot,
* fmod, remainder, max or min of arguments known real; and sqrt, log,
* log2 or log10 of an argument known positive, as sqrt(-2) is a complex
* number, 1.414... im. Known positive: a real number above 0, pi, e, a
* variable declared positive; a sum, product or quotient of terms known
* positive, or +x of one; a power of a base known positive to an exponent
* known real; exp, exp2 or cosh of an argument known real, and sqrt or abs
* of one known positive. Known an integer: an exact integer, a variable
* declared an integer; a sum, difference or product of terms known
* integers, or -x or +x of one; a power of a base known an integer to an
* exact integer of 0 or more; floor, ceil, round or trunc of an argument
* known real, and abs of one known an integer.
*   A CALL THAT BINDS A VARIABLE (binder.hpp) is known by its body, in which
* the variable is an integer where it is an index and real where a limit is
* taken in it or it is integrated over, whatever the term declares of that
* name: real, a sum, a product, a series, a limit or an integral of a body
* known real; an integer, a sum or a product of one known an integer; and
* positive, a product of one known positive, as a sum of no term is 0.
*   STEPS. Step 25 (4a), its second part, made this header: the domains the
* rewrites of simplify.hpp read, as its third part's derivative will. Step
* 27 (4c), its second part, added the calls that bind a variable, and S708's
* chunk, 108, the integral.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp. declare(name, domain) gives declarations of one
* variable, and declare(name, rows, columns) of a matrix of that shape, to
* which at adds more; expr_simplify(term, declarations) and
* expr::simplify(declarations) read them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) section 3 is the language's own source's alone. It compiles from
* C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/domain.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOMAINS
    -------
    1.  The domain
         1.  expr_domain
         2.  expr_declaration
    2.  Declarations
         1.  expr_declarations
         2.  declare
         3.  expr_domain_of
    3.  The domains' words
         1.  expr_domain_name
         2.  expr_domain_named
2.  WHAT A TERM IS KNOWN TO BE
    --------------------------
    1.  Of a term
         1.  expr_known_real
         2.  expr_known_positive
         3.  expr_known_integer
3.  WHAT A TERM IS KNOWN TO BE, DEFINED
    -----------------------------------
    1.  Of its leaves and calls
         1.  expr_call_of_count
             expr_call_of_one
             expr_call_of_two
         2.  expr_exact_whole
             expr_whole_at_least
         3.  expr_real_leaf
         4.  expr_declared_inside
             expr_known_bound
    2.  Of a term
         1.  expr_known_real
         2.  expr_known_positive
         3.  expr_known_integer
*/

#ifndef DJINTERP_MATH_EXPR_DOMAIN_HPP
#define DJINTERP_MATH_EXPR_DOMAIN_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  DOMAINS
//==============================================================================

// 1.1    The domain
//------------------------------------------------------------------------------
// 1.1.1
// expr_domain
//   enum: what a variable's values are taken from (S274): a complex number,
// every variable's that is not declared; a real number, a positive one or
// an integer; a quaternion; or a matrix (S251).
enum class expr_domain
{
    complex    = 0,    // a complex number: a variable not declared
    real       = 1,    // a real number
    positive   = 2,    // a real number above 0
    integer    = 3,    // an integer
    quaternion = 4,    // a quaternion
    matrix     = 5     // a vector or a matrix
};

// 1.1.2
// expr_declaration
//   struct: a variable's domain, and of a matrix its shape: its rows and its
// columns, each 0 where it is not declared.
struct expr_declaration
{
    expr_domain domain;
    std::size_t rows;
    std::size_t columns;

    // a complex number: the domain of a variable not declared.
    expr_declaration()
        : domain(expr_domain::complex),
          rows(0),
          columns(0)
    {}

    // _domain, of no shape.
    explicit expr_declaration(
        expr_domain _domain
    )
        : domain(_domain),
          rows(0),
          columns(0)
    {}

    // a matrix of _rows rows and _columns columns.
    expr_declaration(
        std::size_t _rows,
        std::size_t _columns
    )
        : domain(expr_domain::matrix),
          rows(_rows),
          columns(_columns)
    {}

    // whether a variable of this domain is a real number: real, positive or
    // an integer.
    D_NODISCARD bool
    is_real() const D_NOEXCEPT
    {
        return ( (domain == expr_domain::real)      ||
                 (domain == expr_domain::positive)  ||
                 (domain == expr_domain::integer) );
    }

    // whether it is a square matrix: a matrix declared of as many rows as
    // columns, more than none.
    D_NODISCARD bool
    is_square() const D_NOEXCEPT
    {
        return ( (domain == expr_domain::matrix)  &&
                 (rows != 0)                      &&
                 (rows == columns) );
    }
};

// 1.2    Declarations
//------------------------------------------------------------------------------
// 1.2.1
// expr_declarations
//   class: the domains of variables, by name, one each: what the rewrites
// read a variable's domain from. at declares a name, or declares it anew,
// and returns the declarations, so that they chain, as bindings do:
// declare("x", expr_domain::real).at("A", 2, 2).
class expr_declarations
{
public:
    // no declaration: every variable a complex number.
    expr_declarations()
        : m_entries()
    {}

    // at
    //   declares _name of _domain, of no shape, in place of any domain it
    // had. Returns the declarations, for the next.
    expr_declarations&
    at(
        const std::string& _name,
        expr_domain        _domain
    )
    {
        return put(_name,
                   expr_declaration(_domain));
    }

    // at
    //   declares _name a matrix of _rows rows and _columns columns, in place
    // of any domain it had. Returns the declarations, for the next.
    expr_declarations&
    at(
        const std::string& _name,
        std::size_t        _rows,
        std::size_t        _columns
    )
    {
        return put(_name,
                   expr_declaration(_rows,
                                    _columns));
    }

    // find
    //   the declaration of _name, or null where none is; the pointer is
    // good until the declarations next change.
    D_NODISCARD const expr_declaration*
    find(
        const std::string& _name
    ) const
    {
        // the declaration of the name
        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            if (m_entries[i].first == _name)
            {
                return &m_entries[i].second;
            }
        }

        return D_NULLPTR;
    }

    D_NODISCARD std::size_t
    size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    D_NODISCARD bool
    empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

    // at
    //   declares _name _declaration, in place of any domain it had. Returns
    // the declarations, for the next.
    expr_declarations&
    at(
        const std::string&      _name,
        const expr_declaration& _declaration
    )
    {
        return put(_name,
                   _declaration);
    }

    // at
    //   declares each of _more's names in turn, in _more's order, each in
    // place of any domain it had, so that where both declare a name,
    // _more's declaration is kept. Returns the declarations, for the next.
    expr_declarations&
    at(
        const expr_declarations& _more
    )
    {
        const std::vector<std::pair<std::string, expr_declaration> > more =
            _more.m_entries;

        for (std::size_t i = 0; i < more.size(); ++i)
        {
            put(more[i].first,
                more[i].second);
        }

        return *this;
    }

    // name
    //   the name of the declaration at _index, below size(), in the order
    // the names were first declared.
    D_NODISCARD const std::string&
    name(
        std::size_t _index
    ) const
    {
        return m_entries[_index].first;
    }

    // declaration
    //   the declaration at _index, below size(), of name(_index).
    D_NODISCARD const expr_declaration&
    declaration(
        std::size_t _index
    ) const
    {
        return m_entries[_index].second;
    }

private:
    // put
    //   _name declared _declaration, in place of any it had.
    expr_declarations&
    put(
        const std::string&      _name,
        const expr_declaration& _declaration
    )
    {
        // a declaration of the name already
        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            if (m_entries[i].first == _name)
            {
                m_entries[i].second = _declaration;

                return *this;
            }
        }

        m_entries.push_back(std::pair<std::string, expr_declaration>(
                                _name,
                                _declaration));

        return *this;
    }

    std::vector<std::pair<std::string, expr_declaration> > m_entries;
};

// 1.2.2
// declare
//   functions: declarations of one variable, _name of _domain, or a matrix
// of _rows rows and _columns columns, to which at adds more:
// declare("x", expr_domain::real).at("A", 2, 2).
D_NODISCARD inline expr_declarations
declare(
    const std::string& _name,
    expr_domain        _domain
)
{
    expr_declarations declarations;
    declarations.at(_name, _domain);

    return declarations;
}

D_NODISCARD inline expr_declarations
declare(
    const std::string& _name,
    std::size_t        _rows,
    std::size_t        _columns
)
{
    expr_declarations declarations;
    declarations.at(_name, _rows, _columns);

    return declarations;
}

// 1.2.3
// expr_domain_of
//   function: the declaration of the variable _name in _declared, or a
// complex number's where it has none (S274).
D_NODISCARD inline expr_declaration
expr_domain_of(
    const expr_declarations& _declared,
    const std::string&       _name
)
{
    const expr_declaration* declaration = _declared.find(_name);

    return ( (declaration != D_NULLPTR) ? *declaration
                                        : expr_declaration() );
}

// 1.3    The domains' words
//------------------------------------------------------------------------------
// The words a declaration in the text names its domain by (parse.hpp):
// complex, real, positive, integer, quaternion and matrix, each read only
// after a declaration's colon, so that none of them is kept from naming a
// variable or a function.

// 1.3.1
// expr_domain_name
//   function: the word of _domain, as a declaration in the text writes it.
D_NODISCARD inline const char*
expr_domain_name(
    expr_domain _domain
) D_NOEXCEPT
{
    switch (_domain)
    {
        case expr_domain::real:
            return "real";

        case expr_domain::positive:
            return "positive";

        case expr_domain::integer:
            return "integer";

        case expr_domain::quaternion:
            return "quaternion";

        case expr_domain::matrix:
            return "matrix";

        default:
            break;
    }

    return "complex";
}

// 1.3.2
// expr_domain_named
//   function: whether _word names a domain, with _domain the domain it
// names; false, and _domain as it was, where it names none.
D_NODISCARD inline bool
expr_domain_named(
    const std::string& _word,
    expr_domain&       _domain
)
{
    static const expr_domain domains[] = { expr_domain::complex,
                                           expr_domain::real,
                                           expr_domain::positive,
                                           expr_domain::integer,
                                           expr_domain::quaternion,
                                           expr_domain::matrix };

    // each domain's word
    for (std::size_t i = 0; i < 6; ++i)
    {
        if (_word == expr_domain_name(domains[i]))
        {
            _domain = domains[i];

            return true;
        }
    }

    return false;
}


//==============================================================================
// 2.  WHAT A TERM IS KNOWN TO BE
//==============================================================================
// By its form and the declarations alone: each true only where the term's
// value, wherever it has one, is so; false of a term that may be so.

// 2.1    Of a term
//------------------------------------------------------------------------------
// 2.1.1
// expr_known_real
//   function: whether _term is known to be a real number, by its form and
// _declared (the banner's list).
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_real(
    const expr_term&         _term,
    const expr_declarations& _declared
);

// 2.1.2
// expr_known_positive
//   function: whether _term is known to be a real number above 0, by its
// form and _declared (the banner's list).
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_positive(
    const expr_term&         _term,
    const expr_declarations& _declared
);

// 2.1.3
// expr_known_integer
//   function: whether _term is known to be an integer, by its form and
// _declared (the banner's list).
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_integer(
    const expr_term&         _term,
    const expr_declarations& _declared
);

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// djinterp
#include "../value.hpp"        // value
#include "./binder.hpp"        // expr_binding_of, expr_bound_of
#include "./complex_kind.hpp"  // expr_complex_real_number
#include "./operator.hpp"      // expr_op_kind

NS_DJINTERP
NS_MATH


//==============================================================================
// 3.  WHAT A TERM IS KNOWN TO BE, DEFINED
//==============================================================================

// 3.1    Of its leaves and calls
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // expr_call_of_count, expr_call_of_one, expr_call_of_two
    //   functions: whether _term is a call of one of _names with _count
    // arguments, with one, or with two.
    inline bool
    expr_call_of_count(
        const expr_term&                _term,
        const std::vector<std::string>& _names,
        std::size_t                     _count
    )
    {
        // a call, of as many arguments
        if ( (!expr_is_application(_term))                   ||
             (expr_op_of(_term).kind != expr_op_kind::call)  ||
             (expr_operands_of(_term).size() != _count) )
        {
            return false;
        }

        // of one of the names
        for (std::size_t i = 0; i < _names.size(); ++i)
        {
            if (expr_op_of(_term).function == _names[i])
            {
                return true;
            }
        }

        return false;
    }

    inline bool
    expr_call_of_one(
        const expr_term&                _term,
        const std::vector<std::string>& _names
    )
    {
        return expr_call_of_count(_term,
                                  _names,
                                  1);
    }

    inline bool
    expr_call_of_two(
        const expr_term&                _term,
        const std::vector<std::string>& _names
    )
    {
        return expr_call_of_count(_term,
                                  _names,
                                  2);
    }

    // 3.1.2
    // expr_exact_whole, expr_whole_at_least
    //   functions: whether _term is an exact integer; and whether it is one
    // of _least or more.
    inline bool
    expr_exact_whole(
        const expr_term& _term
    )
    {
        dj_math_imax whole = 0;

        return ( (expr_is_number(_term))                  &&
                 (expr_atom_of(_term).number.is_exact())  &&
                 (expr_atom_of(_term).number.to(whole)) );
    }

    inline bool
    expr_whole_at_least(
        const expr_term& _term,
        dj_math_imax     _least
    )
    {
        dj_math_imax whole = 0;

        return ( (expr_exact_whole(_term))               &&
                 (expr_atom_of(_term).number.to(whole))  &&
                 (whole >= _least) );
    }

    // 3.1.3
    // expr_real_leaf
    //   function: whether _term is a real number, or the constant pi or e.
    inline bool
    expr_real_leaf(
        const expr_term& _term
    )
    {
        return ( ( (expr_is_number(_term)) &&
                   (expr_complex_real_number(expr_atom_of(_term).number)) ) ||
                 ( (expr_is_constant(_term)) &&
                   ( (expr_atom_of(_term).text == "pi") ||
                     (expr_atom_of(_term).text == "e") ) ) );
    }

    // 3.1.4
    // expr_declared_inside
    //   function: the domains of the variables of a binding call's body: the
    // term's, _declared, but the call's own variable's: an integer, a sum's,
    // a product's and a series' index; real, a limit's, which nears its
    // point along the real line, and an integral's, whose range is of it; and
    // a Taylor polynomial's as declared.
    inline expr_declarations
    expr_declared_inside(
        const expr_bound&        _bound,
        const expr_declarations& _declared
    )
    {
        expr_declarations inside = _declared;

        // by call
        switch (_bound.binding)
        {
            case expr_binding::sum:
            case expr_binding::product:
            case expr_binding::series:
                inside.at(_bound.variable, expr_domain::integer);
                break;
            case expr_binding::limit:
            case expr_binding::integral:
                inside.at(_bound.variable, expr_domain::real);
                break;
            case expr_binding::taylor:
            case expr_binding::none:
            default:
                break;
        }

        return inside;
    }

    // expr_known_bound
    //   function: whether _term is a binding call, and its body known to be
    // what _known asks, by the domains inside it.
    inline bool
    expr_known_bound(
        const expr_term&         _term,
        const expr_declarations& _declared,
        bool                     _products,
        bool                     _sums,
        bool                     _limits,
        bool                   (*_known)(const expr_term&,
                                         const expr_declarations&)
    )
    {
        const expr_binding binding = expr_binding_of(expr_op_of(_term));

        // a call the question's answer carries through
        if ( !( ( (_products) && (binding == expr_binding::product) )  ||
                ( (_sums)     && (binding == expr_binding::sum) )      ||
                ( (_limits)   &&
                  ( (binding == expr_binding::series)  ||
                    (binding == expr_binding::limit)   ||
                    (binding == expr_binding::integral) ) ) ) )
        {
            return false;
        }

        const expr_result<expr_bound> bound = expr_bound_of(_term);

        return ( (bound.is_ok()) &&
                 (_known(bound.value().body,
                         expr_declared_inside(bound.value(),
                                              _declared))) );
    }

NS_END  // internal

// 3.2    Of a term
//------------------------------------------------------------------------------
// 3.2.1
// expr_known_real
//   function: 2.1.1's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_real(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    // a leaf: a real number, pi or e, or a variable declared real
    if (!expr_is_application(_term))
    {
        return ( (internal::expr_real_leaf(_term)) ||
                 ( (expr_is_variable(_term)) &&
                   (expr_domain_of(_declared,
                                   expr_atom_of(_term).text).is_real()) ) );
    }

    const expr_op_kind            kind     = expr_op_of(_term).kind;
    const std::vector<expr_term>& operands = expr_operands_of(_term);
    bool                          real     = true;

    // the arithmetic of real terms
    if ( (kind == expr_op_kind::add)  ||
         (kind == expr_op_kind::sub)  ||
         (kind == expr_op_kind::mul)  ||
         (kind == expr_op_kind::div)  ||
         (kind == expr_op_kind::mod)  ||
         (kind == expr_op_kind::neg)  ||
         (kind == expr_op_kind::pos) )
    {
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            real = ( (real) &&
                     (expr_known_real(operands[i],
                                      _declared)) );
        }

        return ( (real) && (!operands.empty()) );
    }

    // a power: real to an integer, or positive to a real
    if ( (kind == expr_op_kind::pow) &&
         (operands.size() == 2) )
    {
        return ( ( (expr_known_real(operands[0], _declared))  &&
                   (expr_known_integer(operands[1], _declared)) ) ||
                 ( (expr_known_positive(operands[0], _declared))  &&
                   (expr_known_real(operands[1], _declared)) ) );
    }

    // a function real on the reals, of a real argument
    if (internal::expr_call_of_one(_term,
                                   { "exp", "exp2", "expm1", "sin", "cos",
                                     "tan", "sinh", "cosh", "tanh", "atan",
                                     "asinh", "cbrt", "floor", "ceil",
                                     "round", "trunc", "sign", "abs",
                                     "conj", "real", "imag", "arg" }))
    {
        return expr_known_real(operands[0],
                               _declared);
    }

    if (internal::expr_call_of_two(_term,
                                   { "atan2", "hypot", "fmod", "remainder",
                                     "max", "min" }))
    {
        return ( (expr_known_real(operands[0], _declared)) &&
                 (expr_known_real(operands[1], _declared)) );
    }

    // a function real on the positive numbers, of a positive argument
    if (internal::expr_call_of_one(_term,
                                   { "sqrt", "log", "log2", "log10" }))
    {
        return expr_known_positive(operands[0],
                                   _declared);
    }

    // a sum, a product, a series, a limit or an integral of real values
    return internal::expr_known_bound(_term, _declared, true, true, true,
                                      &expr_known_real);
}

// 3.2.2
// expr_known_positive
//   function: 2.1.2's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_positive(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    // a leaf: a real number above 0, pi or e, or a variable declared
    // positive
    if (!expr_is_application(_term))
    {
        if (expr_is_number(_term))
        {
            return ( (internal::expr_real_leaf(_term)) &&
                     (expr_atom_of(_term).number.compare(value(0)) ==
                          D_MATH_VALUE_GREATER) );
        }

        return ( ( (expr_is_constant(_term)) &&
                   (internal::expr_real_leaf(_term)) ) ||
                 ( (expr_is_variable(_term)) &&
                   (expr_domain_of(_declared,
                                   expr_atom_of(_term).text).domain ==
                        expr_domain::positive) ) );
    }

    const expr_op_kind            kind     = expr_op_of(_term).kind;
    const std::vector<expr_term>& operands = expr_operands_of(_term);
    bool                          positive = true;

    // the sums, products and quotients of positive terms
    if ( (kind == expr_op_kind::add)  ||
         (kind == expr_op_kind::mul)  ||
         (kind == expr_op_kind::div)  ||
         (kind == expr_op_kind::pos) )
    {
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            positive = ( (positive) &&
                         (expr_known_positive(operands[i],
                                              _declared)) );
        }

        return ( (positive) && (!operands.empty()) );
    }

    // a power: positive to a real
    if ( (kind == expr_op_kind::pow) &&
         (operands.size() == 2) )
    {
        return ( (expr_known_positive(operands[0], _declared)) &&
                 (expr_known_real(operands[1], _declared)) );
    }

    // a function positive on the reals, of a real argument
    if (internal::expr_call_of_one(_term,
                                   { "exp", "exp2", "cosh" }))
    {
        return expr_known_real(operands[0],
                               _declared);
    }

    // a function positive on the positive numbers, of a positive argument
    if (internal::expr_call_of_one(_term,
                                   { "sqrt", "abs" }))
    {
        return expr_known_positive(operands[0],
                                   _declared);
    }

    // a product of positive factors, of none too; a sum of no term is 0,
    // and a limit of positive values may be
    return internal::expr_known_bound(_term, _declared, true, false, false,
                                      &expr_known_positive);
}

// 3.2.3
// expr_known_integer
//   function: 2.1.3's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_integer(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    // a leaf: an exact integer, or a variable declared an integer
    if (!expr_is_application(_term))
    {
        return ( (internal::expr_exact_whole(_term)) ||
                 ( (expr_is_variable(_term)) &&
                   (expr_domain_of(_declared,
                                   expr_atom_of(_term).text).domain ==
                        expr_domain::integer) ) );
    }

    const expr_op_kind            kind     = expr_op_of(_term).kind;
    const std::vector<expr_term>& operands = expr_operands_of(_term);
    bool                          integer  = true;

    // the sums, differences and products of integers
    if ( (kind == expr_op_kind::add)  ||
         (kind == expr_op_kind::sub)  ||
         (kind == expr_op_kind::mul)  ||
         (kind == expr_op_kind::neg)  ||
         (kind == expr_op_kind::pos) )
    {
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            integer = ( (integer) &&
                        (expr_known_integer(operands[i],
                                            _declared)) );
        }

        return ( (integer) && (!operands.empty()) );
    }

    // a power: an integer to an exact integer of 0 or more
    if ( (kind == expr_op_kind::pow) &&
         (operands.size() == 2) )
    {
        return ( (expr_known_integer(operands[0], _declared)) &&
                 (internal::expr_whole_at_least(operands[1], 0)) );
    }

    // a rounding of a real argument
    if (internal::expr_call_of_one(_term,
                                   { "floor", "ceil", "round", "trunc" }))
    {
        return expr_known_real(operands[0],
                               _declared);
    }

    // the absolute value of an integer
    if (internal::expr_call_of_one(_term,
                                   { "abs" }))
    {
        return expr_known_integer(operands[0],
                                  _declared);
    }

    // a sum or a product of integers
    return internal::expr_known_bound(_term, _declared, true, true, false,
                                      &expr_known_integer);
}

NS_END  // math
NS_END  // djinterp

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_DOMAIN_HPP
