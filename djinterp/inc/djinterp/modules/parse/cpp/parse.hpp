/*******************************************************************************
* djinterp [parse]                                                     parse.hpp
*
* Common primitives of the parsing subframework.
*   Per the formal definition in ch-parsing.tex, a parser is a function
*
*       P A = Σ* → maybe⟨A × Σ*⟩          (the maybe arm)
*           = Σ* → result⟨A × Σ*, E⟩      (the result arm, with typed E)
*
* and the parsing subframework's job is to carry that function value-
* semantically and to expose it as an instance of the four protocols of
* the functional companion (Functor, Applicative, Alternative, Monad).
* This header carries only the support types that face into the parser:
*
*   parse_state<E>    the surface stream Σ*, threaded by reference as the
*                     operational counterpart of the formal residual.  The
*                     parser receives the state, may advance `offset`, and
*                     returns the produced value; on Alternative failure
*                     the offset is restored by `alt` so the caller sees
*                     the formal `match-or-restore` semantics.
*
*   parse_error       the error type E in the `DResult` arm.  Value-
*                     semantic, copyable without lifetime caveats.
*
*   parse_result<T>   a thin refinement of functional::result<T,
*                     parse_error>: it IS a result and inherits the
*                     monadic surface (map, and_then, or_else, match,
*                     value_or, operator|, the protocol specialisations
*                     in result.hpp).  The legacy ok()/value()/error()/
*                     make_ok()/make_error() face is preserved so the
*                     formal definition's `maybe⟨A × Σ*⟩` reads cleanly
*                     at the call site.
*
*   parseable / parse_traits     minor (token) ↔ major (aggregate) mapping
*   DParseStatus                 integral outcome classifier + codes
*
*   The parser carrier itself lives in parser/parser.hpp.  Combinators
* over it (Functor/Applicative/Alternative/Monad), atomic parsers, and
* the compose-parse prism live alongside it under parser/.  The grammar
* tuple (N, Σ, P, S) and the polynomial functor F whose initial algebra
* μF is the parsable carrier live in grammar/.
*
* HOW TO USE
* ----------
*   Include it for the parser carrier's support types; a parser reads a
* parse_state, may advance it, and returns a parse_result.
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
* path:      /inc/djinterp/modules/parse/cpp/parse.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.01.11
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  parseable  /  parse_traits
    --------------------------
2.  DParseStatus
    ------------
3.  DParseError
    -----------
4.  DParseResult
    ------------
5.  DParseState
    -----------
*/

#ifndef DJINTERP_PARSE_HPP
#define DJINTERP_PARSE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::false_type, std::declval
#include <utility>      // std::declval
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/type_utility.hpp"  // void_t
#include "./substrate.hpp"                     // NS_PARSE
#include "../../../cpp/functional/result.hpp"  // DOkTag, DConstructTag
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  parseable  /  parse_traits
//==============================================================================

// parseable
//   trait: associates a minor (token) type with a major (parsed
// aggregate) type for a given parseable domain.
template<typename Minor,
         typename Major>
struct DParseable
{
    using minor = Minor;
    using major = Major;
};

// is_parseable
//   trait: primary template — not parseable by default.
template<typename Type,
         typename = void>
struct is_parseable : std::false_type
{};

// is_parseable (SFINAE specialisation)
//   trait: true when Type exposes nested minor and major aliases.
template<typename Type>
struct is_parseable<
    Type,
    void_t<typename Type::minor,
           typename Type::major>
> : std::true_type
{};

// is_parseable<std::string>
//   trait: std::string is parseable (chars → strings).
template<>
struct is_parseable<std::string, void> : std::true_type
{};

// is_parseable<const char*>
//   trait: const char* is parseable (chars → C-strings).
template<>
struct is_parseable<const char*, void> : std::true_type
{};

// is_parseable<char*>
//   trait: char* is parseable (chars → C-strings).
template<>
struct is_parseable<char*, void> : std::true_type
{};

// parse_traits
//   trait: primary template — maps a parseable type to its minor/major pair.
template<typename Type>
struct parse_traits;

// parse_traits<std::string>
//   trait: std::string parses from char to std::string.
template<>
struct parse_traits<std::string> : DParseable<char, std::string>
{};

// parse_traits<const char*>
//   trait: const char* parses from char to const char*.
template<>
struct parse_traits<const char*> : DParseable<char, const char*>
{};

// parse_traits<char*>
//   trait: char* parses from char to char*.
template<>
struct parse_traits<char*> : DParseable<char, char*>
{};


//==============================================================================
// 2.  DParseStatus
//==============================================================================

// DParseStatus
//   typedef: classifies the outcome of a parse operation.
typedef re_std::int32_t DParseStatus;

// DParseStatus*
//   constants: standard parse status codes.  Derived parsers may
// define additional codes above DParseStatusUserBase.
D_CONSTEXPR DParseStatus DParseStatusSuccess    =  0;
D_CONSTEXPR DParseStatus DParseStatusFailure    =  1;
D_CONSTEXPR DParseStatus DParseStatusEndOfInput =  2;
D_CONSTEXPR DParseStatus DParseStatusOverflow   =  3;
D_CONSTEXPR DParseStatus DParseStatusMalformed  =  4;
D_CONSTEXPR DParseStatus DParseStatusUserBase   = 64;


//==============================================================================
// 3.  parse_error
//==============================================================================

// DParseError
//   class: value-semantic descriptor of a parse failure — the input
// offset at which it occurred, a status code, and a human-readable
// message.  The message is an owning std::string so a parse_error
// can be safely copied without lifetime caveats; this is the E in
// the formal `result⟨A × Σ*, E⟩` arm of the parser carrier.
class DParseError
{
public:
    DParseError()
        : m_status (DParseStatusFailure),
          m_offset (0),
          m_message()
    {}

    DParseError(
        DParseStatus       _status,
        std::size_t        _offset,
        const std::string& _message = std::string()
    )
        : m_status (_status),
          m_offset (_offset),
          m_message(_message)
    {}

    DParseError(
        DParseStatus _status,
        std::size_t  _offset,
        const char*  _message
    )
        : m_status (_status),
          m_offset (_offset),
          m_message(_message ? _message : "")
    {}

    // status
    //   method: the status code classifying the failure.
    D_NODISCARD
    DParseStatus status() const
    {
        return m_status;
    }

    // offset
    //   method: the input offset at which the failure occurred.
    D_NODISCARD
    std::size_t offset() const
    {
        return m_offset;
    }

    // message
    //   method: the human-readable description of the failure.
    D_NODISCARD
    const std::string& message() const
    {
        return m_message;
    }

private:
    DParseStatus m_status;
    std::size_t  m_offset;
    std::string  m_message;
};

// operator== (parse_error)
//   function: two errors are equal iff status, offset, and message
// all match.  Enables parse_result equality (result<T, E> requires
// == on E).
inline
bool operator==(
    const DParseError& _a,
    const DParseError& _b
)
{
    return ( (_a.status()  == _b.status())  &&
             (_a.offset()  == _b.offset())  &&
             (_a.message() == _b.message()) );
}

// operator!= (parse_error)
//   function: negation of operator==.
inline
bool operator!=(
    const DParseError& _a,
    const DParseError& _b
)
{
    return (!(_a == _b));
}


//==============================================================================
// 4.  parse_result
//==============================================================================

// DParseResult
//   class: the outcome of a fallible parse — a value of type
// ValueType (success) or a parse_error (failure).  A refinement of
// functional::result<ValueType, parse_error>: it IS a result and
// inherits the whole monadic surface (map, and_then, or_else,
// match, value_or, operator|, plus the functor / monad protocol
// specialisations defined in result.hpp).  This is the C++ shape
// of the formal `result⟨A × Σ*, E⟩` arm of the parser carrier; the
// `× Σ*` part is threaded through the parse_state reference the
// parser is given rather than packed into the return.
//
//   The compact legacy face is preserved so call sites read as the
// formal definition does:
//
//     parse_result(value)         implicit success construction
//     parse_result(error)         implicit failure construction
//     .ok()                       success predicate
//     .value()                    contained value
//     .error()                    contained error
//     parse_result::make_ok(v)    success factory
//     parse_result::make_error(.) failure factory from fields
//
//   It has result's own constructors too, the ones and_then and or_else
// build the outcome that passes through with, so what those are given may
// return a parse_result as well as a result.
//
//   The inherited result<>::ok() returning maybe<T> is shadowed
// here by the boolean predicate the parse vocabulary wants; the
// inherited form is reachable via functional::to_maybe on the base.
template<typename ValueType>
class DParseResult
    : public functional::DResult<ValueType, DParseError>
{
private:
    using base_type = functional::DResult<ValueType, DParseError>;

public:
    using value_type = ValueType;
    using error_type = DParseError;

    // constructors (tagged)
    //   constructors: result's own, by which and_then, or_else and the
    // pipeline's factories build one of either side.
    using base_type::base_type;

    DParseResult(
        const ValueType& _value
    )
        : base_type(
              functional::internal::DOkTag(
                  functional::internal::DOkTag::DConstructTag()),
              _value)
    {}

    DParseResult(
        ValueType&& _value
    )
        : base_type(
              functional::internal::DOkTag(
                  functional::internal::DOkTag::DConstructTag()),
              static_cast<ValueType&&>(_value))
    {}

    DParseResult(
        const DParseError& _error
    )
        : base_type(
              functional::internal::DErrTag(
                  functional::internal::DErrTag::DConstructTag()),
              _error)
    {}

    DParseResult(
        DParseError&& _error
    )
        : base_type(
              functional::internal::DErrTag(
                  functional::internal::DErrTag::DConstructTag()),
              static_cast<DParseError&&>(_error))
    {}

    DParseResult(
        const base_type& _base
    )
        : base_type(_base)
    {}

    DParseResult(
        base_type&& _base
    )
        : base_type(static_cast<base_type&&>(_base))
    {}

    // ok
    //   method: returns true on success.  Shadows the inherited
    // result::ok() (which returns maybe<T>) with the boolean
    // predicate the parse vocabulary expects.
    D_NODISCARD
    bool ok() const
    {
        return this->is_ok();
    }

    // value
    //   method: returns a reference to the contained value.
    //   Precondition: ok() == true.
    D_NODISCARD
    const ValueType& value() const
    {
        return base_type::value();
    }

    D_NODISCARD
    ValueType& value()
    {
        return base_type::value();
    }

    // error
    //   method: returns the contained error descriptor.
    //   Precondition: ok() == false.
    D_NODISCARD
    const DParseError& error() const
    {
        return base_type::error();
    }

    // make_ok
    //   factory: creates a successful parse_result.
    D_NODISCARD static
    DParseResult make_ok(
        const ValueType& _value
    )
    {
        return DParseResult(_value);
    }

    // make_error
    //   factory: creates a failed parse_result from raw fields.
    D_NODISCARD static
    DParseResult make_error(
        DParseStatus       _status,
        std::size_t        _offset,
        const std::string& _message = std::string()
    )
    {
        return DParseResult(DParseError(_status, _offset, _message));
    }

    D_NODISCARD static
    DParseResult make_error(
        DParseStatus _status,
        std::size_t  _offset,
        const char*  _message
    )
    {
        return DParseResult(DParseError(_status, _offset, _message));
    }
};


//==============================================================================
// 5.  parse_state
//==============================================================================

// DParseState
//   struct: the surface stream Σ* the parser consumes.  Tracks the
// position and remaining extent of a parse over an input of element
// type ElementType.  Threaded by reference through the parser
// function as the operational counterpart of the formal residual:
// a successful parse advances `offset`; Alternative's `alt`
// combinator saves and restores `offset` so failures don't leak
// consumed input to the next branch.
//
//   Agnostic to the nature of the data — character streams, byte
// buffers, token sequences all instantiate it.
template<typename ElementType>
struct DParseState
{
    using element_type = ElementType;

    const ElementType* m_data;
    std::size_t         m_length;
    std::size_t         m_offset;

    DParseState()
        : m_data   (nullptr),
          m_length (0),
          m_offset (0)
    {}

    DParseState(
        const ElementType* _data,
        std::size_t         _length,
        std::size_t         _offset = 0
    )
        : m_data   (_data),
          m_length (_length),
          m_offset (_offset)
    {}

    // remaining
    //   method: the number of elements still available.
    D_NODISCARD
    std::size_t remaining() const
    {
        return (m_offset < m_length)
                    ? (m_length - m_offset)
                    : 0;
    }

    // at_end
    //   method: true when no input remains.
    D_NODISCARD
    bool at_end() const
    {
        return (m_offset >= m_length);
    }

    // current
    //   method: a pointer to the current element, or null at end.
    D_NODISCARD
    const ElementType* current() const
    {
        return at_end()
                    ? nullptr
                    : (m_data + m_offset);
    }

    // advance
    //   method: moves the offset forward by _count elements, clamped
    // to the end of the input; any count will do, for the count is measured
    // against what remains rather than added first.
    void advance(
        std::size_t _count = 1
    )
    {
        m_offset = (_count < remaining()) ? (m_offset + _count)
                                          : m_length;

        return;
    }
};

// DTextParseState
//   struct: the parse state over characters that the text parsers (the
// CSS parser among them) thread: parse_state<char>, plus the character
// conveniences they use and a line and column, kept current as
// advance_tracking moves the cursor (counted from where the state began).
struct DTextParseState : DParseState<char>
{
    std::size_t m_line;    // 1-based line of the cursor
    std::size_t m_column;  // 1-based column of the cursor

    DTextParseState()
        : DParseState<char>(),
          m_line(1),
          m_column(1)
    {}

    DTextParseState(
        const char* _data,
        std::size_t _length,
        std::size_t _offset = 0
    )
        : DParseState<char>(_data, _length, _offset),
          m_line(1),
          m_column(1)
    {}

    // peek
    //   accessor: the character at the cursor, or '\0' at the end.
    D_NODISCARD char peek() const
    {
        return (m_offset < m_length) ? m_data[m_offset] : '\0';
    }

    // peek_at
    //   accessor: the character _ahead places past the cursor, or '\0'
    // past the end, however far.
    D_NODISCARD char peek_at(
        std::size_t _ahead
    ) const
    {
        return (_ahead < remaining()) ? m_data[m_offset + _ahead]
                                      : '\0';
    }

    // advance_tracking
    //   mutator: moves the cursor _count characters, stopping at the end,
    // and keeps line and column current: a line feed starts a new line.
    void advance_tracking(
        std::size_t _count
    )
    {
        // one character at a time, so each line feed is seen
        for (std::size_t i = 0; (i < _count) && (m_offset < m_length); ++i)
        {
            // a line feed moves to the start of the next line
            if (m_data[m_offset] == '\n')
            {
                ++m_line;
                m_column = 1;
            }
            else
            {
                ++m_column;
            }

            ++m_offset;
        }

        return;
    }
};

// DTextParserBase
//   class: the CRTP base of the text parsers (the CSS parsers among them).
// Derived supplies do_parse(text_parse_state&); the base gives it parse()
// over a state, over a pointer and a length, and over a std::string. The
// return types name Self, which defaults to Derived, so that do_parse is
// looked up only when parse() is used: as Derived's base, Derived is
// still incomplete here.
template<typename Derived>
class DTextParserBase
{
public:
    // parse (state)
    //   method: runs the parser on _state, advancing it.
    template<typename Self = Derived>
    auto
    parse(
        DTextParseState& _state
    ) -> decltype(std::declval<Self&>().do_parse(_state))
    {
        return static_cast<Derived&>(*this).do_parse(_state);
    }

    // parse (text)
    //   method: runs the parser on _length characters from _data.
    template<typename Self = Derived>
    auto
    parse(
        const char* _data,
        std::size_t _length
    ) -> decltype(std::declval<Self&>().do_parse(
                      std::declval<DTextParseState&>()))
    {
        DTextParseState state(_data, _length);

        return static_cast<Derived&>(*this).do_parse(state);
    }

    // parse (string)
    //   method: runs the parser on the whole of _text.
    template<typename Self = Derived>
    auto
    parse(
        const std::string& _text
    ) -> decltype(std::declval<Self&>().do_parse(
                      std::declval<DTextParseState&>()))
    {
        return this->template parse<Self>(_text.data(),
                                          _text.size());
    }
};

// DCharPredicateIsWhitespace
//   predicate: whether a character is ASCII whitespace - space, tab,
// line feed, carriage return, vertical tab or form feed - in the form
// the text parsers take predicates: a type with a static test().
struct DCharPredicateIsWhitespace
{
    static D_CONSTEXPR
    bool test(
        char _c
    ) D_NOEXCEPT
    {
        return ( (_c == ' ')   ||
                 (_c == '\t')  ||
                 (_c == '\n')  ||
                 (_c == '\r')  ||
                 (_c == '\v')  ||
                 (_c == '\f') );
    }
};

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_HPP
