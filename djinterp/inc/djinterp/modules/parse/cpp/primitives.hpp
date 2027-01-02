/*******************************************************************************
* djinterp [parse]                                                primitives.hpp
*
* Atomic parsers — the leaves of every CRTP composition tree.
*   Each primitive is a concrete class inheriting from DParserExpr,
* with the parsing logic in parse_impl.  A factory function returns
* that class by value, so call sites read as combinator literature
* expects (`literal('a')`, `digit()`) while the compiler sees the
* exact concrete type.  Composition through these is fully visible,
* fully inlinable, and pays zero virtual dispatch.
*
*   Erasure into parser<R, E> happens only when the call site wants
* a uniform type (storage, recursive references, return values) or
* the four functional protocols.
*
* CONTENTS
*   I.    nullary success / failure
*           succeed_parser  / succeed(v)
*           fail_parser     / fail<R>(msg)
*   II.   input-position observers
*           eof_parser       / eof<E>()
*           position_parser  / position<E>()
*           remaining_parser / remaining<E>()
*   III.  single-element consumers
*           any_parser       / any<E>()
*           satisfy_parser   / satisfy(pred)
*           one_of_parser    / one_of<E>({...})
*           none_of_parser   / none_of<E>({...})
*   IV.   text-specific shorthands  (E == char)
*           literal_parser / literal(c)
*           plus inline factories: digit(), alpha(), alnum(), space()
*
* HOW TO USE
* ----------
*   Use the factories - literal, digit, satisfy and the rest - as the leaves of
* a parser, and compose them with combinators.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/primitives.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  nullary success / failure
    -------------------------
2.  input-position observers
    ------------------------
3.  single-element consumers
    ------------------------
4.  text-specific shorthands  (E == char)
    -------------------------------------
*/

#ifndef DJINTERP_PARSE_PRIMITIVES_HPP
#define DJINTERP_PARSE_PRIMITIVES_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <vector>            // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "parse.hpp"                  // DParseStatus, DParseResult
#include "parser/parser.hpp"          // DParserExpr, output_type


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  nullary success / failure
//==============================================================================

// DSucceedParser
//   class: a parser that always succeeds with a stored value and
// consumes no input.  The CRTP form of monad_traits::unit /
// applicative pure for the parser carrier.
template<typename Result,
         typename Element = char>
class DSucceedParser
    : public DParserExpr<DSucceedParser<Result, Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Result;
    using value_type   = Result;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Result>;

    explicit DSucceedParser(
        Result _value
    )
        : m_value(static_cast<Result&&>(_value))
    {}

    // parse_impl
    //   method: returns the stored value without advancing _state.
    output_type
    parse_impl(
        state_type& /*_state*/
    ) const
    {
        return output_type(m_value);
    }

private:
    Result m_value;
};

// succeed
//   factory: builds a succeed_parser by deducing the value type.
template<typename Result,
         typename Element = char>
D_NODISCARD
DSucceedParser<Result, Element> succeed(
    Result _value
)
{
    return DSucceedParser<Result, Element>(
        static_cast<Result&&>(_value));
}

// DFailParser
//   class: a parser that always fails with a stored message and
// status code.  alternative_traits::empty is the no-message form;
// fail labels the failure explicitly.
template<typename Result,
         typename Element = char>
class DFailParser
    : public DParserExpr<DFailParser<Result, Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Result;
    using value_type   = Result;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Result>;

    DFailParser(
        const std::string& _message,
        DParseStatus       _status
    )
        : m_message(_message),
          m_status (_status)
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return output_type::make_error(
            m_status,
            _state.m_offset,
            m_message);
    }

private:
    std::string  m_message;
    DParseStatus m_status;
};

// fail
//   factory: builds a fail_parser.  Result must be supplied
// explicitly since it can't be deduced.
template<typename Result,
         typename Element = char>
D_NODISCARD
DFailParser<Result, Element> fail(
    const std::string& _message = std::string("fail"),
    DParseStatus       _status  = DParseStatusFailure
)
{
    return DFailParser<Result, Element>(_message, _status);
}


//==============================================================================
// 2.  input-position observers
//==============================================================================

// DEofParser
//   class: succeeds with `true` iff the state is at end of input.
// The natural terminator for a grammar that must consume its whole
// input.
template<typename Element = char>
class DEofParser
    : public DParserExpr<DEofParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = bool;
    using value_type   = bool;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<bool>;

    DEofParser() = default;

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        if (_state.at_end())
        {
            return output_type(true);
        }

        return output_type::make_error(
            DParseStatusFailure,
            _state.m_offset,
            "eof: input remaining");
    }
};

// eof
//   factory: builds an eof_parser.
template<typename Element = char>
D_NODISCARD
DEofParser<Element> eof()
{
    return DEofParser<Element>();
}

// DPositionParser
//   class: succeeds with the current offset, consuming nothing.
template<typename Element = char>
class DPositionParser
    : public DParserExpr<DPositionParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = std::size_t;
    using value_type   = std::size_t;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<std::size_t>;

    DPositionParser() = default;

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return output_type(_state.m_offset);
    }
};

// position
//   factory: builds a position_parser.
template<typename Element = char>
D_NODISCARD
DPositionParser<Element> position()
{
    return DPositionParser<Element>();
}

// DRemainingParser
//   class: succeeds with the count of unconsumed elements.
template<typename Element = char>
class DRemainingParser
    : public DParserExpr<DRemainingParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = std::size_t;
    using value_type   = std::size_t;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<std::size_t>;

    DRemainingParser() = default;

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        return output_type(_state.remaining());
    }
};

// remaining
//   factory: builds a remaining_parser.
template<typename Element = char>
D_NODISCARD
DRemainingParser<Element> remaining()
{
    return DRemainingParser<Element>();
}


//==============================================================================
// 3.  single-element consumers
//==============================================================================

// DAnyParser
//   class: consumes one element and returns it.  Fails at end of
// input.
template<typename Element = char>
class DAnyParser
    : public DParserExpr<DAnyParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Element;
    using value_type   = Element;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Element>;

    DAnyParser() = default;

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        Element e;

        if (_state.at_end())
        {
            return output_type::make_error(
                DParseStatusEndOfInput,
                _state.m_offset,
                "any: unexpected end of input");
        }

        e = *_state.current();
        _state.advance(1);

        return output_type(e);
    }
};

// any
//   factory: builds an any_parser.
template<typename Element = char>
D_NODISCARD
DAnyParser<Element> any()
{
    return DAnyParser<Element>();
}

// DSatisfyParser
//   class: consumes one element passing a stored predicate; fails
// otherwise (and on end of input).  The atomic conditional
// consumer — every text-class shorthand below is satisfy with a
// different predicate.
template<typename Predicate,
         typename Element = char>
class DSatisfyParser
    : public DParserExpr<DSatisfyParser<Predicate, Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Element;
    using value_type   = Element;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Element>;

    DSatisfyParser(
        Predicate          _predicate,
        const std::string& _label
    )
        : m_predicate(static_cast<Predicate&&>(_predicate)),
          m_label    (_label)
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        Element e;

        if (_state.at_end())
        {
            return output_type::make_error(
                DParseStatusEndOfInput,
                _state.m_offset,
                m_label + ": unexpected end of input");
        }

        e = *_state.current();

        if (!m_predicate(e))
        {
            return output_type::make_error(
                DParseStatusFailure,
                _state.m_offset,
                m_label + ": predicate failed");
        }

        _state.advance(1);

        return output_type(e);
    }

private:
    Predicate   m_predicate;
    std::string m_label;
};

// satisfy
//   factory: builds a satisfy_parser, deducing the predicate type.
template<typename Predicate,
         typename Element = char>
D_NODISCARD
DSatisfyParser<Predicate, Element> satisfy(
    Predicate          _predicate,
    const std::string& _label = std::string("satisfy")
)
{
    return DSatisfyParser<Predicate, Element>(
        static_cast<Predicate&&>(_predicate),
        _label);
}

// DOneOfSetParser
//   class: consumes one element if it appears in a stored set;
// fails otherwise.  Named with `_set_` to disambiguate from the
// combinator `one_of_parser` factory (n-ary ordered choice) in
// combinators.hpp.
template<typename Element = char>
class DOneOfSetParser
    : public DParserExpr<DOneOfSetParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Element;
    using value_type   = Element;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Element>;

    explicit DOneOfSetParser(
        std::vector<Element> _set
    )
        : m_set(static_cast<std::vector<Element>&&>(_set))
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        Element     e;
        std::size_t i;

        if (_state.at_end())
        {
            return output_type::make_error(
                DParseStatusEndOfInput,
                _state.m_offset,
                "one_of: unexpected end of input");
        }

        e = *_state.current();

        for (i = 0; i < m_set.size(); ++i)
        {
            if (m_set[i] == e)
            {
                _state.advance(1);

                return output_type(e);
            }
        }

        return output_type::make_error(
            DParseStatusFailure,
            _state.m_offset,
            "one_of: element not in set");
    }

private:
    std::vector<Element> m_set;
};

// one_of
//   factory: builds a one_of_set_parser from an initializer list.
template<typename Element = char>
D_NODISCARD
DOneOfSetParser<Element> one_of(
    std::initializer_list<Element> _set
)
{
    return DOneOfSetParser<Element>(
        std::vector<Element>(_set.begin(), _set.end()));
}

// DNoneOfSetParser
//   class: consumes one element NOT in a stored set; fails on a
// member of the set and on end of input.
template<typename Element = char>
class DNoneOfSetParser
    : public DParserExpr<DNoneOfSetParser<Element>>
{
public:
    using input_type   = Element;
    using element_type = Element;
    using result_type  = Element;
    using value_type   = Element;
    using state_type   = DParseState<Element>;
    using output_type  = DParseResult<Element>;

    explicit DNoneOfSetParser(
        std::vector<Element> _set
    )
        : m_set(static_cast<std::vector<Element>&&>(_set))
    {}

    output_type
    parse_impl(
        state_type& _state
    ) const
    {
        Element     e;
        std::size_t i;

        if (_state.at_end())
        {
            return output_type::make_error(
                DParseStatusEndOfInput,
                _state.m_offset,
                "none_of: unexpected end of input");
        }

        e = *_state.current();

        for (i = 0; i < m_set.size(); ++i)
        {
            if (m_set[i] == e)
            {
                return output_type::make_error(
                    DParseStatusFailure,
                    _state.m_offset,
                    "none_of: element in forbidden set");
            }
        }

        _state.advance(1);

        return output_type(e);
    }

private:
    std::vector<Element> m_set;
};

// none_of
//   factory: builds a none_of_set_parser.
template<typename Element = char>
D_NODISCARD
DNoneOfSetParser<Element> none_of(
    std::initializer_list<Element> _set
)
{
    return DNoneOfSetParser<Element>(
        std::vector<Element>(_set.begin(), _set.end()));
}


//==============================================================================
// 4.  text-specific shorthands  (E == char)
//==============================================================================

// DLiteralParser
//   class: matches exactly a stored character, returning it.  The
// text-parser analogue of `satisfy(== c)`.
class DLiteralParser
    : public DParserExpr<DLiteralParser>
{
public:
    using input_type   = char;
    using element_type = char;
    using result_type  = char;
    using value_type   = char;
    using state_type   = DParseState<char>;
    using output_type  = DParseResult<char>;

    explicit DLiteralParser(
        char _c
    )
        : m_c(_c)
    {}

    output_type parse_impl(
        state_type& _state
    ) const
    {
        char actual;

        if (_state.at_end())
        {
            return output_type::make_error(
                DParseStatusEndOfInput,
                _state.m_offset,
                "literal: unexpected end of input");
        }

        actual = *_state.current();

        if (actual != m_c)
        {
            return output_type::make_error(
                DParseStatusFailure,
                _state.m_offset,
                "literal: character mismatch");
        }

        _state.advance(1);

        return output_type(m_c);
    }

private:
    char m_c;
};

// literal
//   factory: builds a literal_parser.
D_NODISCARD inline
DLiteralParser literal(
    char _c
)
{
    return DLiteralParser(_c);
}

// Text-class shorthands.  Each is a satisfy_parser with a lambda
// predicate, returned via the appropriate factory.  The auto-
// returned types differ per call site but all derive from
// DParserExpr so they participate in CRTP composition.

// DDigitPredicate
//   internal: ASCII decimal-digit test.
NS_INTERNAL

    struct DDigitPredicate
    {
        bool operator()(
            char _c
        ) const D_NOEXCEPT
        {
            return ( (_c >= '0') && (_c <= '9') );
        }
    };

    struct DAlphaPredicate
    {
        bool operator()(
            char _c
        ) const D_NOEXCEPT
        {
            return ( ( (_c >= 'a') && (_c <= 'z') ) ||
                     ( (_c >= 'A') && (_c <= 'Z') ) );
        }
    };

    struct DAlnumPredicate
    {
        bool operator()(
            char _c
        ) const D_NOEXCEPT
        {
            return ( ( (_c >= 'a') && (_c <= 'z') )  ||
                     ( (_c >= 'A') && (_c <= 'Z') )  ||
                     ( (_c >= '0') && (_c <= '9') ) );
        }
    };

    struct DSpacePredicate
    {
        bool operator()(
            char _c
        ) const D_NOEXCEPT
        {
            return ( (_c == ' ')  || (_c == '\t') ||
                     (_c == '\n') || (_c == '\r') );
        }
    };

NS_END  // internal

// digit
//   factory: matches an ASCII decimal digit.
D_NODISCARD inline
DSatisfyParser<internal::DDigitPredicate, char> digit()
{
    return DSatisfyParser<internal::DDigitPredicate, char>(
        internal::DDigitPredicate(),
        "digit");
}

// alpha
//   factory: matches an ASCII letter.
D_NODISCARD inline
DSatisfyParser<internal::DAlphaPredicate, char> alpha()
{
    return DSatisfyParser<internal::DAlphaPredicate, char>(
        internal::DAlphaPredicate(),
        "alpha");
}

// alnum
//   factory: matches an ASCII letter or decimal digit.
D_NODISCARD inline
DSatisfyParser<internal::DAlnumPredicate, char> alnum()
{
    return DSatisfyParser<internal::DAlnumPredicate, char>(
        internal::DAlnumPredicate(),
        "alnum");
}

// space
//   factory: matches an ASCII whitespace character.
D_NODISCARD inline
DSatisfyParser<internal::DSpacePredicate, char> space()
{
    return DSatisfyParser<internal::DSpacePredicate, char>(
        internal::DSpacePredicate(),
        "space");
}

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PRIMITIVES_HPP
