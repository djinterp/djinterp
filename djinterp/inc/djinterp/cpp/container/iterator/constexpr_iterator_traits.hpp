/*******************************************************************************
* djinterp [container]                             constexpr_iterator_traits.hpp
*
* Compile-time iterability classification traits.
*   Detects whether a type can be iterated at compile time, either by exposing
* constexpr-friendly begin/end methods, by exposing dedicated
* constexpr_begin/constexpr_end accessors, or by declaring a nested
* constexpr_iterator type alias.
*   The umbrella concept "constexpr-iterable" is defined as:
*     A) iterable, and
*     B) at compile time
*   Detection is purely structural: types declare their constexpr iteration
* capability through their public interface. No tag types or base classes are
* required.
*   Portability. C++11 baseline. Variable template `_v` aliases are gated behind
* D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES (C++14+). The detection idiom uses
* void_t (C++17 std, polyfilled to void_t for earlier standards).
*
* HOW TO USE
* ----------
*   Include it and ask is_constexpr_iterable<T>, has_constexpr_begin_method,
* has_constexpr_iterator_alias and the rest, or read
* constexpr_iterator_class<T>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/iterator/constexpr_iterator_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  METHOD DETECTION
    ----------------
2.  NESTED TYPE DETECTION
    ---------------------
3.  ITERATION PROBES
    ----------------
4.  has_constexpr_iteration
    -----------------------
5.  is_constexpr_iterable
    ---------------------
6.  COMBINED CLASSIFICATION
    -----------------------
*/

#ifndef DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_TRAITS_HPP
#define DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../meta/type_traits.hpp"  // void_t, through type_utility.hpp
#include "./iterator_traits.hpp"       // is_iterable


NS_DJINTERP


//==============================================================================
// 1.  METHOD DETECTION
//==============================================================================
// Structural detection of constexpr_begin() / constexpr_end()
// member functions.  Containers wishing to opt into compile-
// time iteration may expose either of these accessors in
// addition to (or instead of) a nested constexpr_iterator
// type alias.

// has_constexpr_begin_method
//   trait: detects a const member `constexpr_begin()`.
template<typename Type,
         typename = void>
struct has_constexpr_begin_method : std::false_type
{};

// has_constexpr_begin_method<Type, void_t< decltype(std::declval<const
// Type&>().constexpr_begin()) >>
//   trait: the `void_t< decltype(std::declval<const
// Type&>().constexpr_begin()) >` case; it reports true.
template<typename Type>
struct has_constexpr_begin_method<Type, void_t<
    decltype(std::declval<const Type&>().constexpr_begin())
>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_constexpr_begin_method_v
    //   variable template: value of has_constexpr_begin_method<Type>.
    template<typename Type>
    constexpr bool has_constexpr_begin_method_v =
        has_constexpr_begin_method<Type>::value;
#endif

// has_constexpr_end_method
//   trait: detects a const member `constexpr_end()`.
template<typename Type,
         typename = void>
struct has_constexpr_end_method : std::false_type
{};

// has_constexpr_end_method<Type, void_t< decltype(std::declval<const
// Type&>().constexpr_end()) >>
//   trait: the `void_t< decltype(std::declval<const Type&>().constexpr_end())
// >` case; it reports true.
template<typename Type>
struct has_constexpr_end_method<Type, void_t<
    decltype(std::declval<const Type&>().constexpr_end())
>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_constexpr_end_method_v
    //   variable template: value of has_constexpr_end_method<Type>.
    template<typename Type>
    constexpr bool has_constexpr_end_method_v =
        has_constexpr_end_method<Type>::value;
#endif


//==============================================================================
// 2.  NESTED TYPE DETECTION
//==============================================================================

// has_constexpr_iterator_alias
//   trait: detects a nested type alias `DConstexprIterator`.
template<typename Type,
         typename = void>
struct has_constexpr_iterator_alias : std::false_type
{};

// has_constexpr_iterator_alias<Type, void_t< typename
// Type::constexpr_iterator >>
//   trait: the `void_t< typename Type::constexpr_iterator >` case; it reports
// true.
template<typename Type>
struct has_constexpr_iterator_alias<Type, void_t<
    typename Type::constexpr_iterator
>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_constexpr_iterator_alias_v
    //   variable template: value of has_constexpr_iterator_alias<Type>.
    template<typename Type>
    constexpr bool has_constexpr_iterator_alias_v =
        has_constexpr_iterator_alias<Type>::value;
#endif


//==============================================================================
// 3.  ITERATION PROBES
//==============================================================================
// Probes that are well-formed in a constant-evaluated context.
// We do NOT attempt to invoke std::begin/std::end at compile
// time directly here - instead we rely on the structural
// indicators above plus a simple iterability check.

NS_INTERNAL

    // has_constexpr_iter_pair
    //   trait: detects that both constexpr_begin and constexpr_end exist.
    template<typename Type,
             typename = void>
    struct has_constexpr_iter_pair : std::false_type
    {};

    // has_constexpr_iter_pair<Type, void_t< decltype(std::declval<const
    // Type&>().constexpr_begin()), decltype(std::declval<const
    // Type&>().constexpr_end()) >>
    //   trait: the `void_t< decltype(std::declval<const
    // Type&>().constexpr_begin()), decltype(std::declval<const
    // Type&>().constexpr_end()) >` case; it reports true.
    template<typename Type>
    struct has_constexpr_iter_pair<Type, void_t<
        decltype(std::declval<const Type&>().constexpr_begin()),
        decltype(std::declval<const Type&>().constexpr_end())
    >> : std::true_type
    {};

NS_END  // internal


//==============================================================================
// 4.  has_constexpr_iteration
//==============================================================================

// has_constexpr_iteration
//   trait: true if the container exposes a compile-time
// iteration interface, either via:
//     - a nested `DConstexprIterator` type alias, OR
//     - a `constexpr_begin()` / `constexpr_end()` pair.
template<typename Type>
struct has_constexpr_iteration
{
private:
    using cleaned = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_constexpr_iterator_alias<cleaned>::value ||
          internal::has_constexpr_iter_pair<cleaned>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_constexpr_iteration_v
    //   variable template: value of has_constexpr_iteration<Type>.
    template<typename Type>
    constexpr bool has_constexpr_iteration_v =
        has_constexpr_iteration<Type>::value;
#endif


//==============================================================================
// 5.  is_constexpr_iterable
//==============================================================================

// is_constexpr_iterable
//   trait: true if the type satisfies BOTH:
//     A) is iterable (has begin/end), AND
//     B) supports compile-time iteration (has_constexpr_iteration is true).
//
//   The two criteria correspond directly to the umbrella definition:
// constexpr-iterable means iterable AT compile time. A type with a
// runtime-only begin()/end() is iterable but not constexpr-iterable; a type
// advertising constexpr_begin/constexpr_end without a corresponding runtime
// begin/end is constexpr-iterable through its dedicated entry points.
template<typename Type>
struct is_constexpr_iterable
{
private:
    using cleaned = clean_t<Type>;

public:
    static constexpr bool value =
        ( ( is_iterable<cleaned>::value                        ||
            internal::has_constexpr_iter_pair<cleaned>::value  ||
            has_constexpr_iterator_alias<cleaned>::value )                  &&
          has_constexpr_iteration<cleaned>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_constexpr_iterable_v
    //   variable template: value of is_constexpr_iterable<Type>.
    template<typename Type>
    constexpr bool is_constexpr_iterable_v =
        is_constexpr_iterable<Type>::value;
#endif


//==============================================================================
// 6.  COMBINED CLASSIFICATION
//==============================================================================

// constexpr_iterator_class
//   struct: aggregate compile-time classification of a type's
// constexpr-iteration capabilities.
template<typename Type>
struct constexpr_iterator_class
{
    static constexpr bool has_constexpr_begin =
        has_constexpr_begin_method<Type>::value;
    static constexpr bool has_constexpr_end =
        has_constexpr_end_method<Type>::value;
    static constexpr bool has_constexpr_iter_alias =
        has_constexpr_iterator_alias<Type>::value;
    static constexpr bool has_constexpr_iter =
        has_constexpr_iteration<Type>::value;
    static constexpr bool is_constexpr_iter_able =
        is_constexpr_iterable<Type>::value;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ITERATOR_CONSTEXPR_ITERATOR_TRAITS_HPP
