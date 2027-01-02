/*******************************************************************************
* djinterp [option]                                                   option.hpp
*
*   The core DOption<> type, its detection trait, and the C++20 concept
* analogs: everything that speaks about a single DOption<>, in one header.
* A DOption<Key, Args...> has a key that is a value, a non-type template
* parameter, and after it any number of "arg" types, context-less by
* default: DOption<> imposes no meaning on what an arg represents. Meaning is
* layered on by the consumer - option_set.hpp's field<T>, say, which gives a
* key a value of type T - never by DOption<> itself.
*
*   In order, it gives DArgNotFound and arg_npos, the reserved sentinels of
* an arg search; DOption<>, the core type, in its unary and its args forms;
* is_option and is_option_v, the test of "is this some DOption<...>?"; and
* option_type, unary_option_type and args_option_type, the concept analogs,
* compiled only where the toolchain has concepts.
*
*   Before 2026.05.27 a separate option_traits.hpp shipped a tag-driven
* search of the args (find_arg, option_find_arg, option_has_arg, value<>,
* option_from_tuple). All of that was retired: an option now carries a
* non-type key followed by an opaque arg pack, and the build pipeline
* (option_builder.hpp), not a per-slot tag search, places the slots. The
* surviving is_option trait, formerly option_traits.hpp's, and the option
* concepts, formerly option_concepts.hpp's, live here beside their type.
*
* HOW TO USE
* ----------
*   DOption<my_key::width, slot_a> names an option; is_option_v<T> tests a
* type; under C++20, option_type<T> constrains a template to options.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17, the floor of
* the whole option family, as the comment above the include says; the concepts
* from C++20. Below C++17, the header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SENTINELS
    ---------
    1.  Sentinels
         1.  DArgNotFound
         2.  arg_npos
2.  THE OPTION TYPE
    ---------------
    1.  The option type
         1.  DOption
3.  DETECTION
    ---------
    1.  Detection
         1.  is_option
         2.  is_option<...>
              1.  is_option_v
4.  CONCEPTS
    --------
    1.  Concepts
         1.  option_type
         2.  unary_option_type
         3.  args_option_type
*/

#ifndef DJINTERP_OPTION_HPP
#define DJINTERP_OPTION_HPP 1

//   THE MODULE FLOOR.
//
//   C++17 rather than the framework floor of C++11, and it is not a preference.
// DOption<> is declared `template<auto Key, typename... Args>` (below, four
// times) and a deduced non-type template parameter is a C++17 feature. There is
// no C++11 or C++14 spelling of this type to fall back to, so the floor is
// stated rather than worked around - by the tiers' rule, a fallback here would
// be a second implementation nobody compiles. Below C++17 the header degrades
// rather than errors (the owner's ruling of 2026.09.30): it compiles to
// nothing, like every header of the family, each of which gates itself the same
// way.
//
//   The C++20 concept analogs further down are an ADDITION on top of this
// floor, gated on D_ENV_LANG_IS_CPP20_OR_HIGHER, which is D1 working as
// intended: a higher tier adds capability, it does not change behaviour.
//
//   This is the option subframework's root - DOptionSet, option_diff,
// option_compose, option_factory, DOptionGenerator, option_override,
// option_set_compare, option_builder and optionator all reach it before any
// C++17 construct of their own, so stating it here covers the family.

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::true_type, std::false_type
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // clean_t


NS_DJINTERP


//==============================================================================
// 1.  SENTINELS
//==============================================================================

// 1.1    Sentinels
//------------------------------------------------------------------------------
// 1.1.1
// DArgNotFound
//   struct: reserved result type for an arg-search miss, distinguishable
// from any real tag.  The framework's own tag-driven arg search was
// retired (2026.05.27); this remains as a sentinel for user-defined
// arg-search helpers.
struct DArgNotFound
{};

// 1.1.2
// arg_npos
//   constant: reserved sentinel index for an arg-search miss.  Mirrors
// std::string::npos in spirit.
D_CONSTEXPR_INLINE_VAR std::size_t arg_npos = static_cast<std::size_t>(-1);


//==============================================================================
// 2.  THE OPTION TYPE
//==============================================================================

// 2.1    The option type
//------------------------------------------------------------------------------
// 2.1.1
// DOption
//   type: a key (NTTP) plus an opaque pack of "arg" types.  DOption<>
// itself imposes no meaning on the args; consumers attach meaning via
// their own context tags.
//
// Example, value<> and verifier<> arg types of the program's own:
//   DOption<window_opt::title>
//   DOption<window_opt::title, value<"Untitled">>
//   DOption<window_opt::title, value<"Untitled">, verifier<&fn>>
template<auto        Key,
         typename... Args>
struct DOption;

// DOption<Key>
//   type: the unary form: a key and no args.
template<auto Key>
struct DOption<Key>
{
    using key_type = decltype(Key);

    static constexpr key_type    key       = Key;
    static constexpr bool        has_args  = false;
    static constexpr std::size_t arg_count = 0;
};

// DOption<Key, First, Rest...>
//   type: the args form, one arg or more. It is written <Key, First,
// Rest...> so that it is strictly more specialized than the primary
// template.  <Key, Args...> would be
// identical to the primary's signature and rejected by the compiler
// as a non-specialization.
template<auto        Key,
         typename    First,
         typename... Rest>
struct DOption<Key, First, Rest...>
{
    using key_type  = decltype(Key);
    using args_type = std::tuple<First, Rest...>;

    static constexpr key_type    key       = Key;
    static constexpr bool        has_args  = true;
    static constexpr std::size_t arg_count = (sizeof...(Rest) + 1);
};


//==============================================================================
// 3.  DETECTION
//==============================================================================

// 3.1    Detection
//------------------------------------------------------------------------------
// 3.1.1
// is_option
//   trait: true iff Type is some DOption<Key, Args...>
// specialization.  Catches both the unary form (DOption<K>)
// and the args form (DOption<K, A, B, ...>) via a single
// Args... pack that may be empty.
template<typename Type>
struct is_option : std::false_type
{};

// 3.1.2
// is_option<...>
//   trait: the case of a DOption<>: true.
template<auto        Key,
         typename... Args>
struct is_option<DOption<Key, Args...>> : std::true_type
{};

// 3.1.2.1
// is_option_v
//   constant: is_option's value.
template<typename Type>
D_CONSTEXPR bool is_option_v = is_option<clean_t<Type>>::value;


//==============================================================================
// 4.  CONCEPTS
//==============================================================================
// The C++20 analogs, where concepts compile.
//
//   Concept analogs of is_option_v, compiled only where the toolchain
// provides concepts.  Pre-C++20 they are simply absent and the trait
// above remains the portable detection path.  Naming follows the
// project's capital-letter concept convention; each concept's shape
// mirrors the corresponding trait condition in `requires` form.  The
// concepts do NOT depend on the args an option carries - args are opaque
// to the subframework.

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 4.1    Concepts
//------------------------------------------------------------------------------
// 4.1.1
// option_type
//   concept: satisfied iff Type is some DOption<...> specialization.
// Parallels is_option_v<Type>.
template<typename Type>
concept option_type = is_option_v<Type>;

// 4.1.2
// unary_option_type
//   concept: satisfied iff Type is a unary option - DOption<K> with no
// args.  Composite over option_type + ::has_args == false.  A SHAPE
// classifier only ("this option carries no extra storage"); carries no
// semantic about the option's role.
template<typename Type>
concept unary_option_type =
    option_type<Type> &&
    requires
    {
        requires (Type::has_args == false);
    };

// 4.1.3
// args_option_type
//   concept: satisfied iff Type is an option with at least one arg.
// Complementary to unary_option_type.  Reports only that there ARE args, not
// anything about their shape.
template<typename Type>
concept args_option_type =
    option_type<Type> &&
    requires
    {
        requires (Type::has_args == true);
        typename Type::args_type;
    };

#endif  // C++20 concepts available

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_HPP
