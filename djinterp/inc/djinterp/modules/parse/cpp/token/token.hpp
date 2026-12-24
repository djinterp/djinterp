/*******************************************************************************
* djinterp [parse]                                                     token.hpp
*
* Generic token primitives — token, traits, and concepts merged.
*   A token, in the formal-language sense, is a discriminated lexeme:
* a value drawn from a finite set of categories (the *kind*) paired
* with an associated payload (the *value*).  Tokens are produced by
* a scanner and consumed by a token-stream parser; this header is
* agnostic to both ends and to the underlying input domain.
*
*   In the language of ch-parsing.tex, the set of token kinds is one
* concrete instance of the terminal alphabet Σ from the grammar
* tuple G = (N, Σ, P, S).  A parser whose input_type is a token
* type therefore operates over a Σ stream of pre-classified
* lexemes, with the structural decomposition handled by a scanner
* upstream.
*
*   No positional information, source span, severity flag, or other
* metadata is imposed by this header — those layer on via domain-
* specific token derivatives (text tokens carrying line/column,
* binary tokens carrying byte offsets, etc.).
*
*   This header consolidates what were three separate files —
* token.hpp, token_traits.hpp, token_concepts.hpp — into one
* primary module.  The traits suite is purely structural (no
* tagging, no base-class checks, no RTTI) and the C++20 concepts
* mirror the traits exactly.
*
* CONTENTS
*   I.    token<KindType, ValueType>          the (kind, value) pair
*   II.   operator== / operator!=             value equality
*   III.  has_kind_type / has_value_type      member-typedef detectors
*                                             (from the shared core)
*   IV.   is_token<T>                         structural conformance
*   V.    tokens_compatible<A, B>             shared-kind compatibility
*   VI.   token_kind_type / token_value_type  SFINAE-safe extractors
*   VII.  C++20 concepts mirroring the traits
*
* HOW TO USE
* ----------
*   Make tokens of a kind and a payload, and describe a token type to the
* parsers through its traits.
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
* path:      /inc/djinterp/modules/parse/cpp/token/token.hpp
* link(s):   ch-parsing.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DToken
    -----
2.  operator==  /  operator!=
    -------------------------
3.  member-typedef detectors (shared core)
    --------------------------------------
4.  is_token
    --------
5.  tokens_compatible
    -----------------
6.  SFINAE-safe extractors
    ----------------------
7.  C++20 concepts
    --------------
*/

#ifndef DJINTERP_PARSE_TOKEN_HPP
#define DJINTERP_PARSE_TOKEN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::enable_if, std::is_same, std::true_type
// djinterp
#include "../../../../cpp/djinterp.hpp"            // framework root
#include "../../../../cpp/meta/type_utility.hpp"   // void_t, clean_t
#include "../../../../cpp/meta/member_traits.hpp"  // D_DEFINE_MEMBER_TYPE_OR
#include "../parse.hpp"                            // NS_PARSE


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  token
//==============================================================================

// DToken
//   struct: a discriminated lexeme — the (kind, value) pair that
// constitutes the most abstract notion of a token.  The kind is
// drawn from a finite set of categories (the user-supplied
// KindType); the value carries the associated payload.
//
//   Both type parameters are abstract: the struct imposes no
// requirements on input domain, source-stream representation, or
// metadata.  Tokens may be produced from text, binary, token
// streams, or any other source.
//
//   KindType    should support equality comparison.  Common choices
//               include user-defined enums, small integer types,
//               and string-like types.
//
//   ValueType   is unconstrained.  Use an empty struct (or any
//               cheaply-constructible placeholder) for tokens that
//               carry no payload.
template<typename KindType,
         typename ValueType>
struct DToken
{
    using kind_type  = KindType;
    using value_type = ValueType;

    kind_type   m_kind;
    value_type  m_value;

    DToken()
        : m_kind(),
          m_value()
    {}

    DToken(
        const kind_type&  _kind,
        const value_type& _value
    )
        : m_kind (_kind),
          m_value(_value)
    {}
};


//==============================================================================
// 2.  operator==  /  operator!=
//==============================================================================

// operator== (token, token)
//   function: two tokens are equal iff their kinds and values
// compare equal.  Requires both kind_type and value_type to
// support equality comparison.
template<typename KindType,
         typename ValueType>
inline
bool operator==(
    const DToken<KindType, ValueType>& _a,
    const DToken<KindType, ValueType>& _b
)
{
    return ( (_a.m_kind == _b.m_kind) &&
             (_a.m_value == _b.m_value) );
}

// operator!= (token, token)
//   function: negation of operator==.
template<typename KindType,
         typename ValueType>
inline
bool operator!=(
    const DToken<KindType, ValueType>& _a,
    const DToken<KindType, ValueType>& _b
)
{
    return (!(_a == _b));
}


//==============================================================================
// 3.  member-typedef detectors (shared core)
//==============================================================================
//   has_kind_type and has_value_type are provided by
// core/meta/member_traits.hpp at djinterp:: scope and are visible
// here via the enclosing namespace.  No re-definition needed.


//==============================================================================
// 4.  is_token
//==============================================================================

NS_INTERNAL

    // is_token_helper
    //   trait: primary template (failure case).
    template<typename T,
             typename = void>
    struct is_token_helper : std::false_type
    {};

    // is_token_helper (success case)
    //   trait: succeeds when T exposes both kind_type and
    // value_type typedefs.  The pairing of these two names —
    // neither common alone in non-token types — is taken as the
    // structural signature of a token.
    template<typename T>
    struct is_token_helper<
        T,
        void_t<typename clean_t<T>::kind_type,
               typename clean_t<T>::value_type>
    > : std::true_type
    {};

NS_END  // internal

// is_token
//   trait: full structural check for token conformance.
template<typename T>
struct is_token : internal::is_token_helper<T>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    static constexpr bool is_token_v = is_token<T>::value;
#endif


//==============================================================================
// 5.  tokens_compatible
//==============================================================================

NS_INTERNAL

    // tokens_compatible_helper
    //   trait: primary template (failure case).
    template<typename A,
             typename B,
             bool     BothTokens = ( is_token<A>::value &&
                                      is_token<B>::value ),
             typename             = void>
    struct tokens_compatible_helper : std::false_type
    {};

    // tokens_compatible_helper (success case)
    //   trait: both are tokens sharing kind_type — drawn from the
    // same alphabet of categories.
    template<typename A,
             typename B>
    struct tokens_compatible_helper<
        A, B,
        true,
        typename std::enable_if<
            std::is_same<
                typename clean_t<A>::kind_type,
                typename clean_t<B>::kind_type>::value>::type
    > : std::true_type
    {};

NS_END  // internal

// tokens_compatible
//   trait: two token types share kind_type and are therefore drawn
// from the same alphabet of categories.
template<typename A,
         typename B>
struct tokens_compatible
    : internal::tokens_compatible_helper<A, B>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename A,
             typename B>
    static constexpr bool tokens_compatible_v =
        tokens_compatible<A, B>::value;
#endif


//==============================================================================
// 6.  SFINAE-safe extractors
//==============================================================================

// token_kind_type / token_kind_type_t
//   trait/type: SFINAE-safe extraction of a token's kind_type;
// yields `void` when absent.
D_DEFINE_MEMBER_TYPE_OR(token_kind_type, kind_type, void)

// token_value_type / token_value_type_t
//   trait/type: SFINAE-safe extraction of a token's value_type.
D_DEFINE_MEMBER_TYPE_OR(token_value_type, value_type, void)


//==============================================================================
// 7.  C++20 concepts
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // token_kind_typed
    //   concept: a type exposing kind_type.
    template<typename T>
    concept token_kind_typed = has_kind_type<T>::value;

    // token_value_typed
    //   concept: a type exposing value_type.
    template<typename T>
    concept token_value_typed = has_value_type<T>::value;

    // token_surface
    //   concept: a type exposing both nested types.
    template<typename T>
    concept token_surface =
        ( has_kind_type<T>::value &&
          has_value_type<T>::value );

    // token_concept
    //   concept: structurally conforming token.
    template<typename T>
    concept token_concept = is_token<T>::value;

    // tokens_same_alphabet
    //   concept: a token pair drawn from the same kind alphabet.
    template<typename A,
             typename B>
    concept tokens_same_alphabet = tokens_compatible<A, B>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_TOKEN_HPP
