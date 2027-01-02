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
*   WHAT A TERM IS KNOWN TO BE. A term is known real, not below 0, positive
* or an integer by its form alone: its numbers, its constants pi and e, its
* variables' domains, and what its operators and functions make of those,
* below; every other term is not known to be, and may be. Known real: a real
* number, pi, e, a variable declared real, positive or an integer; a sum,
* difference, product, quotient, mod, -x or +x of terms known real; a
* power of a base known real to an exponent known an integer, or of a base
* known not to be below 0 to an exponent known real; exp, exp2, expm1, sin,
* cos, tan, sinh, cosh, tanh, atan, asinh, cbrt, floor, ceil, round, trunc,
* sign, abs, conj, real, imag or arg of an argument known real; atan2, hypot,
* fmod, remainder, max or min of arguments known real; log, log2 or log10 of
* an argument known positive, and sqrt of one known not to be below 0, as
* sqrt(-2) is a complex number, 1.414... im. Known not to be below 0: 0, a
* term known positive; abs of a term known real, and its power to an exact
* even integer; a sum, a product or a quotient of such terms, sqrt of one,
* its power to an exponent known real, and a function of it that keeps a
* sign. Known positive: a real number above 0, pi, e, a variable declared
* positive; a product of terms known positive, one over a term known not to
* be below 0, or +x of one; a sum of terms known not to be below 0, one of
* them positive, as x ^ 2 + 1 is of a real x; a power of a base known
* positive to an exponent known real, and of one known real to an exact even
* integer below 0; exp, exp2 or cosh of an argument known real, and sqrt or
* abs of one known positive, and a function of it that keeps a sign: cbrt,
* sinh, tanh, asinh, atan, expm1, log1p and sign, of which log1p is real of
* what is not below 0. Known an integer: an exact integer, a variable
* declared an integer; a sum, difference or product of terms known integers,
* or -x or +x of one; a power of a base known an integer to an exact integer
* of 0 or more; floor, ceil, round or trunc of an argument known real, and
* abs of one known an integer. What has no value where a variable is 0, as
* 1 / x ^ 2 has none, is what it is known to be wherever it has one.
*   A TERM OF NUMBERS ALONE, by the four operations, powers and sqrt, cbrt,
* abs, exp and log, is known positive too where its value is: it is computed
* in long double with a bound on how far off that may be, and where that does
* not tell it from 0 it is as its form has it. So sqrt(sqrt(2) - 1) is known
* real, and sqrt(1 - sqrt(2)), a complex number, is not. With
* D_CFG_MATH_EXPR_COMPUTED_SIGNS 0 no sign is computed, and neither is known.
*   A CALL THAT BINDS A VARIABLE (binder.hpp) is known by its body, in which
* the variable is an integer where it is an index and real where a limit is
* taken in it or it is integrated over, whatever the term declares of that
* name: real, a sum, a product, a series, a limit or an integral of a body
* known real; an integer, a sum or a product of one known an integer; not
* below 0, a sum or a product of one that is not; and positive, a product of
* one known positive, as a sum of no term is 0.
*   STEPS. Step 25 (4a), its second part, made this header: the domains the
* rewrites of simplify.hpp read, as its third part's derivative will. Step
* 27 (4c), its second part, added the calls that bind a variable, S708's
* chunk, 108, the integral, and step 28 (4d) what is not below 0.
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
*   D_CFG_MATH_EXPR_COMPUTED_SIGNS (cfg_expr.h): whether the sign of a term of
* numbers alone may be computed; 1 by default. With D_CFG_MATH_EXPR_COMPILED 1
* section 3 is the language's own source's alone. It compiles from
* C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/domain.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.26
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
         2.  expr_known_nonnegative
         3.  expr_known_positive
         4.  expr_known_integer
3.  WHAT A TERM IS KNOWN TO BE, DEFINED
    -----------------------------------
    1.  Of its leaves and calls
         1.  expr_exact_whole
             expr_whole_at_least
         2.  expr_declared_inside
         3.  expr_near
             expr_near_of
         4.  expr_fact
             expr_facts
         5.  expr_known
             expr_known_leaf
             expr_known_power
             expr_known_call
             expr_known_bound
    2.  Of a term
         1.  expr_known_real
         2.  expr_known_nonnegative
         3.  expr_known_positive
         4.  expr_known_integer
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
// expr_known_nonnegative
//   function: whether _term is known to be a real number not below 0, by its
// form and _declared (the banner's list).
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_nonnegative(
    const expr_term&         _term,
    const expr_declarations& _declared
);

// 2.1.3
// expr_known_positive
//   function: whether _term is known to be a real number above 0, by its
// form and _declared (the banner's list).
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_positive(
    const expr_term&         _term,
    const expr_declarations& _declared
);

// 2.1.4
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

// std
#include <cmath>   // std::isfinite, std::fabs, std::exp, std::log, ...
#include <limits>  // std::numeric_limits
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

    // 3.1.2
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

    // 3.1.3
    // expr_near
    //   struct: a number near the value of a real term that holds no variable,
    // and how far from it that may be; none, of any other term.
    struct expr_near
    {
        bool        found;
        long double value;
        long double error;

        expr_near() D_NOEXCEPT :
            found(false),
            value(0.0L),
            error(0.0L)
        {
        }

        // _value, computed of what is off by _error, and rounded
        expr_near(
            long double _value,
            long double _error
        ) D_NOEXCEPT :
            found( (std::isfinite(_value)) && (std::isfinite(_error)) ),
            value(_value),
            error(_error + (8.0L * std::fabs(_value) *
                            std::numeric_limits<long double>::epsilon()))
        {
        }

        // whether what it is near is above 0
        bool
        is_above() const D_NOEXCEPT
        {
            return ( (found) && (value > error) );
        }

        // near the opposite of that
        expr_near
        opposite() const D_NOEXCEPT
        {
            expr_near made = *this;

            made.value = -value;

            return made;
        }
    };

    // expr_near_of
    //   functions: what the function _name gives of _a; and what _a and _b give
    // by the operator _kind, a power of a base above 0.
    inline expr_near
    expr_near_of(
        const std::string& _name,
        const expr_near&   _a
    )
    {
        const long double a    = _a.value;
        const long double e    = _a.error;
        const bool        over = _a.is_above();

        if (!_a.found)
        {
            return expr_near();
        }

        if (_name == "abs")
        {
            return expr_near(std::fabs(a), e);
        }

        if ( (_name == "exp") && (e < 1.0L) )
        {
            return expr_near(std::exp(a), std::exp(a) * 2.0L * e);
        }

        if ( (_name == "log") && (over) )
        {
            return expr_near(std::log(a), e / (a - e));
        }

        if ( (_name == "sqrt") && (over) )
        {
            return expr_near(std::sqrt(a), e / std::sqrt(a));
        }

        if ( (_name == "cbrt") && (std::fabs(a) > 2.0L * e) )
        {
            const long double root = std::cbrt(a);

            return expr_near(root, e / (root * root));
        }

        return expr_near();
    }

    inline expr_near
    expr_near_of(
        expr_op_kind     _kind,
        const expr_near& _a,
        const expr_near& _b
    )
    {
        const long double a = _a.value;
        const long double b = _b.value;
        const long double p = std::fabs(a);
        const long double q = std::fabs(b);

        if ( (!_a.found) || (!_b.found) )
        {
            return expr_near();
        }

        // by the operator
        switch (_kind)
        {
            case expr_op_kind::add:
                return expr_near(a + b, _a.error + _b.error);
            case expr_op_kind::sub:
                return expr_near(a - b, _a.error + _b.error);
            case expr_op_kind::mul:
                return expr_near(a * b, (p * _b.error) + (q * _a.error) +
                                            (_a.error * _b.error));
            case expr_op_kind::div:
                return ( (q > _b.error)
                             ? expr_near(a / b,
                                         (_a.error + ((p / q) * _b.error)) /
                                             (q - _b.error))
                             : expr_near() );
            case expr_op_kind::pow:
                return expr_near_of(
                    "exp",
                    expr_near_of(expr_op_kind::mul,
                                 _b,
                                 expr_near_of("log", _a)));
            default:
                break;
        }

        return expr_near();
    }

    // 3.1.4
    // expr_fact
    //   enum: what a term may be known to be: a real number; one that is not
    // below 0; one above it, which is not below it either; and an integer.
    enum class expr_fact
    {
        real,
        nonnegative,
        positive,
        integer
    };

    // expr_facts
    //   struct: what a term is known to be, each fact held with those that
    // follow from it, so that one of which nothing else is known is real; and
    // a number near its value.
    struct expr_facts
    {
        bool      real;
        bool      nonnegative;
        bool      positive;
        bool      integer;
        expr_near number;

        // nothing known; and one fact, with what follows from it
        expr_facts() D_NOEXCEPT :
            real(false),
            nonnegative(false),
            positive(false),
            integer(false),
            number()
        {
        }

        explicit expr_facts(
            expr_fact _fact
        ) D_NOEXCEPT :
            real(true),
            nonnegative( (_fact == expr_fact::nonnegative) ||
                         (_fact == expr_fact::positive) ),
            positive(_fact == expr_fact::positive),
            integer(_fact == expr_fact::integer),
            number()
        {
        }

        // whether _fact is known
        bool
        knows(
            expr_fact _fact
        ) const D_NOEXCEPT
        {
            return ( (_fact == expr_fact::real)
                         ? real
                         : ( (_fact == expr_fact::nonnegative)
                                 ? nonnegative
                                 : ( (_fact == expr_fact::positive)
                                         ? positive
                                         : integer ) ) );
        }

        // what either of the two says of one term
        expr_facts&
        add(
            const expr_facts& _other
        ) D_NOEXCEPT
        {
            real        = ( (real)        || (_other.real) );
            nonnegative = ( (nonnegative) || (_other.nonnegative) );
            positive    = ( (positive)    || (_other.positive) );
            integer     = ( (integer)     || (_other.integer) );

            return *this;
        }

        // the number near its value, and its sign where that tells it
        expr_facts&
        is_near(
            const expr_near& _near
        ) D_NOEXCEPT
        {
            number      = ( (real) ? _near : expr_near() );
            positive    = ( (positive) ||
                            ( (D_CFG_MATH_EXPR_COMPUTED_SIGNS != 0) &&
                              (number.is_above()) ) );
            nonnegative = ( (nonnegative) || (positive) );

            return *this;
        }

        // what is known of two terms both
        expr_facts&
        keep(
            const expr_facts& _other
        ) D_NOEXCEPT
        {
            real        = ( (real)        && (_other.real) );
            nonnegative = ( (nonnegative) && (_other.nonnegative) );
            positive    = ( (positive)    && (_other.positive) );
            integer     = ( (integer)     && (_other.integer) );

            return *this;
        }
    };

    // 3.1.5
    // expr_known
    //   function: what _term is known to be (the banner's), in one pass: each
    // operand is asked once, so that a deep term takes no more than its size.
    inline expr_facts
    expr_known(
        const expr_term&         _term,
        const expr_declarations& _declared
    );

    // expr_known_leaf, expr_known_power, expr_known_call, expr_known_bound
    //   functions: expr_known's of a number, a constant or a variable; of a
    // power, of a base known as _base; of a call of one or of two arguments;
    // and of a call that binds a variable, by its body.
    inline expr_facts
    expr_known_leaf(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        if (expr_is_variable(_term))
        {
            const expr_declaration of = expr_domain_of(
                _declared, expr_atom_of(_term).text);

            if (!of.is_real())
            {
                return expr_facts();
            }

            return expr_facts( (of.domain == expr_domain::positive)
                                   ? expr_fact::positive
                                   : ( (of.domain == expr_domain::integer)
                                           ? expr_fact::integer
                                           : expr_fact::real ) );
        }

        if (expr_is_constant(_term))
        {
            const bool pi = (expr_atom_of(_term).text == "pi");

            return ( ( (pi) || (expr_atom_of(_term).text == "e") )
                         ? expr_facts(expr_fact::positive).is_near(expr_near(
                               ( (pi) ? std::acos(-1.0L) : std::exp(1.0L) ),
                               0.0L))
                         : expr_facts() );
        }

        if ( (!expr_is_number(_term)) ||
             (!expr_complex_real_number(expr_atom_of(_term).number)) )
        {
            return expr_facts();
        }

        // a real number: by its sign, and whether it is whole
        const dj_math_value_order order =
            expr_atom_of(_term).number.compare(value(0));
        long double               nearest = 0.0L;
        expr_facts                known(expr_fact::real);

        known.nonnegative = ( (order == D_MATH_VALUE_GREATER) ||
                              (order == D_MATH_VALUE_EQUAL) );
        known.positive    = (order == D_MATH_VALUE_GREATER);
        known.integer     = expr_exact_whole(_term);

        return ( (expr_atom_of(_term).number.to(nearest))
                     ? known.is_near(expr_near(nearest, 0.0L))
                     : known );
    }

    inline expr_facts
    expr_known_power(
        const expr_facts&        _base,
        const expr_term&         _exponent,
        const expr_declarations& _declared
    )
    {
        const expr_facts  to = expr_known(_exponent, _declared);
        const long double n  = to.number.value;
        expr_facts        known;

        // an integer of numbers alone, told from the others, and an even one
        const bool whole = ( (to.integer) && (to.number.found) &&
                             (to.number.error < 0.25L) );
        const bool even  = ( (whole) &&
                             (std::fmod(std::floor(n + 0.5L), 2.0L) == 0.0L) );

        if ( ( (_base.positive) && (to.real) ) ||
             ( (_base.real) && (even) && (n < -0.5L) ) )
        {
            known = expr_facts(expr_fact::positive);
        }
        else if ( ( (_base.nonnegative) && (to.real) ) ||
                  ( (_base.real) && (even) ) )
        {
            known = expr_facts(expr_fact::nonnegative);
        }
        else if ( (_base.real) && (to.integer) )
        {
            known = expr_facts(expr_fact::real);
        }

        known.integer = ( (_base.integer) &&
                          (expr_whole_at_least(_exponent, 0)) );

        // near it, by its base's magnitude, and of one below 0 by the sign
        const expr_near size = expr_near_of(expr_op_kind::pow,
                                            expr_near_of("abs", _base.number),
                                            to.number);

        return known.is_near( ( (_base.positive) || (even) )
                                  ? size
                                  : ( (whole) ? size.opposite()
                                              : expr_near() ) );
    }

    inline expr_facts
    expr_known_call(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // of an argument that is the first, a call is the second
        static const struct
        {
            const char* name;
            expr_fact   argument;
            expr_fact   call;
        } ones[] =
            { { "exp",   expr_fact::real,        expr_fact::positive    },
              { "exp2",  expr_fact::real,        expr_fact::positive    },
              { "cosh",  expr_fact::real,        expr_fact::positive    },
              { "expm1", expr_fact::real,        expr_fact::real        },
              { "sin",   expr_fact::real,        expr_fact::real        },
              { "cos",   expr_fact::real,        expr_fact::real        },
              { "tan",   expr_fact::real,        expr_fact::real        },
              { "sinh",  expr_fact::real,        expr_fact::real        },
              { "tanh",  expr_fact::real,        expr_fact::real        },
              { "atan",  expr_fact::real,        expr_fact::real        },
              { "asinh", expr_fact::real,        expr_fact::real        },
              { "cbrt",  expr_fact::real,        expr_fact::real        },
              { "sign",  expr_fact::real,        expr_fact::real        },
              { "conj",  expr_fact::real,        expr_fact::real        },
              { "real",  expr_fact::real,        expr_fact::real        },
              { "imag",  expr_fact::real,        expr_fact::real        },
              { "arg",   expr_fact::real,        expr_fact::real        },
              { "floor", expr_fact::real,        expr_fact::integer     },
              { "ceil",  expr_fact::real,        expr_fact::integer     },
              { "round", expr_fact::real,        expr_fact::integer     },
              { "trunc", expr_fact::real,        expr_fact::integer     },
              { "abs",   expr_fact::real,        expr_fact::nonnegative },
              { "abs",   expr_fact::positive,    expr_fact::positive    },
              { "abs",   expr_fact::integer,     expr_fact::integer     },
              { "sqrt",  expr_fact::nonnegative, expr_fact::nonnegative },
              { "sqrt",  expr_fact::positive,    expr_fact::positive    },
              { "log",   expr_fact::positive,    expr_fact::real        },
              { "log2",  expr_fact::positive,    expr_fact::real        },
              { "log10", expr_fact::positive,    expr_fact::real        } };
        // those that keep an argument's sign, and those of two arguments
        static const char* const signs[] =
            { "cbrt", "sinh", "tanh", "asinh", "atan", "expm1", "log1p",
              "sign" };
        static const char* const twos[] =
            { "atan2", "hypot", "fmod", "remainder", "max", "min" };

        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const std::string             name     = expr_op_of(_term).function;
        expr_facts                    known;
        expr_facts                    argument;

        if (operands.empty())
        {
            return known;
        }

        argument = expr_known(operands[0], _declared);

        for (std::size_t i = 0; ( (operands.size() == 1) &&
                                  (i < sizeof(ones) / sizeof(ones[0])) ); ++i)
        {
            if ( (name == ones[i].name) &&
                 (argument.knows(ones[i].argument)) )
            {
                known.add(expr_facts(ones[i].call));
            }
        }

        for (std::size_t i = 0;
             ( (argument.nonnegative) && (operands.size() == 1) &&
               (i < sizeof(signs) / sizeof(signs[0])) ); ++i)
        {
            if (name == signs[i])
            {
                known = expr_facts( (argument.positive)
                                        ? expr_fact::positive
                                        : expr_fact::nonnegative );
            }
        }

        known.is_near(expr_near_of(name, argument.number));

        for (std::size_t i = 0; ( (operands.size() == 2) &&
                                  (i < sizeof(twos) / sizeof(twos[0])) ); ++i)
        {
            if ( (name == twos[i])  &&
                 (argument.real)    &&
                 (expr_known(operands[1], _declared).real) )
            {
                known = expr_facts(expr_fact::real);
            }
        }

        return known;
    }

    inline expr_facts
    expr_known_bound(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        const expr_result<expr_bound> bound = expr_bound_of(_term);
        expr_facts                    known;

        if (bound.is_err())
        {
            return known;
        }

        const expr_facts body = expr_known(
            bound.value().body,
            expr_declared_inside(bound.value(),
                                 _declared));

        // by call
        switch (bound.value().binding)
        {
            case expr_binding::product:
                known = body;
                break;
            case expr_binding::sum:
                known          = body;
                known.positive = false;  // a sum of no term is 0
                break;
            case expr_binding::series:
            case expr_binding::limit:
            case expr_binding::integral:
                known.real = body.real;
                break;
            case expr_binding::taylor:
            case expr_binding::none:
            default:
                break;
        }

        // the body's number is one term's alone
        known.number = expr_near();

        return known;
    }

    inline expr_facts
    expr_known(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        if (!expr_is_application(_term))
        {
            return expr_known_leaf(_term,
                                   _declared);
        }

        const expr_op                 op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);

        if (op.kind == expr_op_kind::call)
        {
            return ( (expr_binding_of(op) != expr_binding::none)
                         ? expr_known_bound(_term, _declared)
                         : expr_known_call(_term, _declared) );
        }

        if (operands.empty())
        {
            return expr_facts();
        }

        expr_facts all    = expr_known(operands[0], _declared);
        expr_near  number = all.number;
        bool       above  = all.positive;

        if ( (op.kind == expr_op_kind::pow) && (operands.size() == 2) )
        {
            return expr_known_power(all,
                                    operands[1],
                                    _declared);
        }

        // what every operand is, one that divides above 0 wherever it is not
        // below it; whether one is above 0; and a number near them together
        for (std::size_t i = 1; ( (all.real) && (i < operands.size()) ); ++i)
        {
            expr_facts next = expr_known(operands[i], _declared);

            next.positive = ( (next.positive) ||
                              ( (op.kind == expr_op_kind::div) &&
                                (next.nonnegative) ) );
            number        = expr_near_of(op.kind, number, next.number);
            above         = ( (above) || (next.positive) );
            all.keep(next);
        }

        number = ( (op.kind == expr_op_kind::neg) ? number.opposite()
                                                  : number );

        // by the operator
        switch (op.kind)
        {
            case expr_op_kind::add:
                all.positive = ( (all.nonnegative) && (above) );
                break;
            case expr_op_kind::mul:
            case expr_op_kind::pos:
                break;
            case expr_op_kind::div:
                all.integer = false;
                break;
            case expr_op_kind::sub:
            case expr_op_kind::neg:
                all.nonnegative = false;
                all.positive    = false;
                break;
            case expr_op_kind::mod:
                all = ( (all.real) ? expr_facts(expr_fact::real)
                                   : expr_facts() );
                break;
            default:
                all = expr_facts();
                break;
        }

        return all.is_near(number);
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
    return internal::expr_known(_term,
                                _declared).real;
}

// 3.2.2
// expr_known_nonnegative
//   function: 2.1.2's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_nonnegative(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    return internal::expr_known(_term,
                                _declared).nonnegative;
}

// 3.2.3
// expr_known_positive
//   function: 2.1.3's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_positive(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    return internal::expr_known(_term,
                                _declared).positive;
}

// 3.2.4
// expr_known_integer
//   function: 2.1.4's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_known_integer(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    return internal::expr_known(_term,
                                _declared).integer;
}

NS_END  // math
NS_END  // djinterp

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_DOMAIN_HPP
