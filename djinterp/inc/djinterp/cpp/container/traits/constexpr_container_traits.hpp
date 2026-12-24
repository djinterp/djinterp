/*******************************************************************************
* djinterp [container]                            constexpr_container_traits.hpp
*
* Structural traits for the compile-time end of the lifetime axis.
*   Structural traits for the compile-time end of a container's Lifetime axis. A
* container has a static lifetime - is usable in constant evaluation - when both
* its size and its component values are fixed by the program text and types
* alone; it is dynamic otherwise. This module decides that question and
* expresses the verdict in the shared vocabulary of meta/lifetime.hpp.
*   The composition (the formal axis, in code). The Lifetime axis defines a
* container's stage as the latest among its defining data,
*       stage(c) = max( stage|c|, max_p stage(val_c(p)) )      (c < r),
* i.e. static iff the size and all component values are determined at compile
* time. Under the one-bit-per-stage lattice of meta/lifetime.hpp that maximum is
* exactly the lattice meet (bitwise and): the compile-time bit survives only
* when both operands carry it. Hence
*       container_lifetime_of<T> = lifetime_meet( DSizeLifetime<T>,
*                                                 lifetime_of<T> )
* where DSizeLifetime<T> answers "is the size compile-time-expressible?" from
* container-shaped signals, and lifetime_of<T> (from meta/lifetime.hpp) answers
* "are the contents compile-time-constructible?" from the type's literal-ness or
* its opt-in lifetime_category. A zero-size std::array of a literal element
* type holds no element, so its contents are both under every library.
* is_constexpr_container is then simply the compile-time bit of that meet.
*   Detection of a compile-time-expressible size (any one suffices):
*     1. opt-in `is_constexpr_container` member alias equal to std::true_type
*        - an explicit claim of static-lifetime capability (forces `both`);
*     2. a static `extent` member (our DArray<>::extent, std::span<>::extent);
*     3. a structural probe that `T{}.size()` is a constant expression;
*     4. has_constexpr_iteration (constexpr_iterator_traits.hpp).
*   Orthogonality. The compile-time axis is independent of mutability
* (relaxed-constexpr in C++14+ permits constexpr mutators), of iterability (a
* constexpr container may or may not expose begin()/end()), and of storage (a
* static-lifetime value may still be held in dynamic storage; only the converse
* entailment holds).
*   Portability. C++11 baseline. Every `_v` companion is emitted through the
* canonical trait_detect macros, which degrade with the language (inline
* variable on C++17+, variable template on C++14, absent on C++11 - the
* `::value` member is always present).
*
* HOW TO USE
* ----------
*   Include it and ask is_constexpr_container, container_lifetime_of or
* DSizeLifetime, or read DConstexprContainerClass<T>; a type claims the
* capability with an is_constexpr_container member alias.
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
* path:      /inc/djinterp/cpp/container/traits/constexpr_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMPILE-TIME-EXPRESSIBLE-SIZE SIGNALS
    -------------------------------------
2.  LIFETIME OF A CONTAINER
    -----------------------
3.  CLASSIFICATION UMBRELLA
    -----------------------
4.  AGGREGATE SNAPSHOT
    ------------------
*/

#ifndef DJINTERP_CONTAINER_TRAITS_CONSTEXPR_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_CONSTEXPR_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <array>        // std::array
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple_size
#include <type_traits>  // std::integral_constant, std::decay, std::decay_t
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../meta/trait_detect.hpp"                // D_TYPE_TRAIT_* macros
#include "../../meta/lifetime.hpp"                    // DLifetime,
                                                      // is_literal_type,
                                                      // lifetime_meet,
                                                      // lifetime_of
#include "../iterator/constexpr_iterator_traits.hpp"  // has_constexpr_iteration


NS_DJINTERP


//==============================================================================
// 1.  COMPILE-TIME-EXPRESSIBLE-SIZE SIGNALS
//==============================================================================
//   Each answers, structurally, "is the container's size fixed by its type?"
// All probes strip cv-ref via clean_t so the answer agrees for T, const T, T&.

// has_constexpr_container_tag
//   trait: detects an opt-in `is_constexpr_container` member alias - an
// explicit assertion of static-lifetime capability - and takes its boolean
// value (the member is itself a bool_constant, so the success case inherits it
// directly: present-and-true_type yields true, present-and-false_type yields
// false, absent yields false).
D_TYPE_TRAIT_TRUE_AS(has_constexpr_container_tag,
    typename clean_t<Type>::is_constexpr_container,
    clean_t<Type>::is_constexpr_container)
D_TYPE_TRAIT_VALUE_BOOL(has_constexpr_container_tag)

// has_constexpr_extent
//   trait: detects a compile-time `extent` static member (mirrors our
// DArray<>::extent and std::span<>::extent conventions). The same probe as
// bounded_container_traits.hpp's has_fixed_extent_signal: `extent` as a
// std::size_t template argument, so only a constant does - a static constant
// or an enumerator, not a data member or a function named `extent`.
D_TYPE_TRAIT_TRUE(has_constexpr_extent,
    std::integral_constant<std::size_t, clean_t<Type>::extent>)

NS_INTERNAL

    // d_constexpr_size_nonnegative
    //   function: whether a size() result is not negative; an unsigned one
    // always is, and is not compared.
    template<typename Value>
    constexpr bool
    d_constexpr_size_nonnegative(
        Value _value
    ) noexcept
    {
        if constexpr (std::is_signed_v<Value>)
        {
            return (_value >= 0);
        }
        else
        {
            return true;
        }
    }

    // d_constexpr_size_value
    //   function: true when `Type{}.size()` is a constant expression of an
    // integral type other than bool, and not negative - a size. The rules are
    // stated here, and the value is never converted: Size takes the result's
    // own type, where a std::size_t template argument left the negative and
    // the pointer results to the narrowing rule, which compilers apply
    // differently. A result that is not a constant fails the substitution of
    // Size, in the function template's own parameters, and the overload below
    // answers false. The test stands here, and not in the arguments of a
    // class template's specialization, where MSVC took std::list<int>, whose
    // size is not a constant (C2975), and could not resolve a call (C2672).
    // It is called, not named in decltype: for an unevaluated operand, GCC
    // does not define a type's implicit constructor, and a struct holding a
    // std::string would then read as not constant.
    template<typename Type,
             typename Value = std::decay_t<decltype(Type{}.size())>,
             std::enable_if_t<
                 ( std::is_integral_v<Value> &&
                   !std::is_same_v<Value, bool> ),
                 int> = 0,
             Value    Size = Type{}.size()>
    constexpr bool
    d_constexpr_size_value(
        int
    ) noexcept
    {
        return d_constexpr_size_nonnegative(Size);
    }

    // d_constexpr_size_value
    //   function: false, where the overload above fails: `Type{}.size()` is
    // not a constant expression of an integral type other than bool.
    template<typename Type>
    constexpr bool
    d_constexpr_size_value(
        long
    ) noexcept
    {
        return false;
    }

    // DConstexprSizeValue
    //   trait: d_constexpr_size_value's answer, as a type. Never an error;
    // false instead. has_constexpr_size_expression's specialization reads
    // its value, so that nothing in that specialization's arguments is a
    // call.
    template<typename Type>
    struct DConstexprSizeValue
        : std::bool_constant<d_constexpr_size_value<Type>(0)>
    {};

NS_END  // internal

// has_constexpr_size_expression
//   trait: structural test that `T{}.size()` yields a size usable in a
// constant expression: of an integral type other than bool, and not negative.
// Requires Type to be BOTH default-constructible AND a type whose size() is
// constexpr; reports false otherwise - never errors.
D_TYPE_TRAIT_TRUE(has_constexpr_size_expression,
    std::enable_if_t<internal::DConstexprSizeValue<clean_t<Type>>::value>)

// has_tuple_size
//   trait: detects a std::tuple_size specialization - the canonical mark of a
// FIXED-SIZE AGGREGATE (std::array, std::tuple, std::pair, and conforming
// djinterp types). Its ::value is a compile-time count INDEPENDENT of whether
// the element type is literal, so it is the robust compile-time-SIZE signal
// where has_constexpr_size_expression cannot reach: an array<std::string, N>
// has a compile-time size of N even though string is not a literal type and
// array<string, N>{}.size() is therefore not a constant expression. The
// std::tuple_size primary template is incomplete for non-aggregates, so the
// probe is SFINAE-clean (false) for vector, list, and friends.
D_TYPE_TRAIT_TRUE(has_tuple_size,
    decltype(std::tuple_size<clean_t<Type>>::value))


//==============================================================================
// 2.  LIFETIME OF A CONTAINER
//==============================================================================

// DSizeLifetime
//   trait: the Lifetime contribution of the container's SIZE.  Compile-time-
// expressible (an extent, a std::tuple_size, a constexpr size(), or the opt-in
// tag) yields DLifetime::both - a compile-time size is a fortiori a runtime
// size; otherwise the size is an instance property, DLifetime::runtime.  The
// tuple_size disjunct is what lets a fixed-size aggregate of NON-literal
// elements (array<std::string, N>) be recognised as compile-time-sized, which
// in turn is what makes the Storage entailment site = stat => stage(|c|) = c
// hold against this trait: the same fixed-extent evidence drives both axes.
template<typename Type>
struct DSizeLifetime
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DLifetime::value value =
        ( ( has_constexpr_container_tag<clean_type>::value    ||
            has_constexpr_extent<clean_type>::value           ||
            has_tuple_size<clean_type>::value                 ||
            has_constexpr_size_expression<clean_type>::value  ||
            has_constexpr_iteration<clean_type>::value )
              ? DLifetime::both
              : DLifetime::runtime );
};

NS_INTERNAL

    // DContentsLifetime
    //   trait: the Lifetime of a container's contents: lifetime_of's, except
    // for a zero-size std::array below.
    template<typename Type>
    struct DContentsLifetime
    {
        static constexpr DLifetime::value value = lifetime_of<Type>::value;
    };

    // DContentsLifetime<std::array<Element, 0>>
    //   trait: both when Element is literal, since the array holds no element;
    // lifetime_of's answer otherwise. MSVC's zero-size array keeps one element
    // of a default-constructible type, and lifetime_of answered runtime for
    // std::array<int, 0> there, where GCC's and Clang's libraries, whose
    // zero-size arrays are empty, answer both.
    template<typename Element>
    struct DContentsLifetime<std::array<Element, 0>>
    {
        static constexpr DLifetime::value value =
            ( is_literal_type<Element>::value
                  ? DLifetime::both
                  : lifetime_of<std::array<Element, 0>>::value );
    };

NS_END  // internal

// container_lifetime_of
//   trait: the container's position on the Lifetime axis - the lattice MEET of
// its size lifetime and its contents lifetime (DContentsLifetime), reproducing
// the formal stage(c) = max(stage|c|, stage(contents)).  An explicit opt-in tag
// is a coarse assertion of static-lifetime capability and resolves to
// DLifetime::both (static and, a fortiori, dynamic).  Exposes the value plus a
// DLifetimeConstant carrier as `::type`.
template<typename Type>
struct container_lifetime_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DLifetime::value value =
        ( has_constexpr_container_tag<clean_type>::value
              ? DLifetime::both
              : lifetime_meet(
                    DSizeLifetime<clean_type>::value,
                    internal::DContentsLifetime<clean_type>::value ) );

    using type = DLifetimeConstant<value>;
};

// container_lifetime_of_t / container_lifetime_of_v
//   type / value: the carrier and (where the language permits) the value
// companion of container_lifetime_of.
template<typename Type>
using container_lifetime_of_t = typename container_lifetime_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DLifetime::value container_lifetime_of_v =
        container_lifetime_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DLifetime::value container_lifetime_of_v =
        container_lifetime_of<Type>::value;
#endif


//==============================================================================
// 3.  CLASSIFICATION UMBRELLA
//==============================================================================

// is_constexpr_container
//   trait: true iff the container is usable in constant evaluation - the
// compile-time bit of its container_lifetime_of, i.e. a STATIC lifetime: both
// size and contents are fixed at compile time.
template<typename Type>
struct is_constexpr_container
    : std::integral_constant<bool,
          is_compile_time(container_lifetime_of<clean_t<Type>>::value)>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_constexpr_container)

// is_not_constexpr_container
//   trait: explicit negation - a DYNAMIC lifetime; useful in disjoint
// requires-clauses and SFINAE branches.
template<typename Type>
struct is_not_constexpr_container
    : std::integral_constant<bool,
          !is_constexpr_container<Type>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_not_constexpr_container)


//==============================================================================
// 4.  AGGREGATE SNAPSHOT
//==============================================================================

// DConstexprContainerClass
//   struct: a one-stop summary of the compile-time signals and the resulting
// Lifetime verdict, for diagnostics and agent-facing reports.
template<typename Type>
struct DConstexprContainerClass
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool has_tag =
        has_constexpr_container_tag<clean_type>::value;
    static constexpr bool has_extent =
        has_constexpr_extent<clean_type>::value;
    static constexpr bool has_size_expr =
        has_constexpr_size_expression<clean_type>::value;
    static constexpr bool has_iteration =
        has_constexpr_iteration<clean_type>::value;
    static constexpr DLifetime::value life =
        container_lifetime_of<clean_type>::value;
    static constexpr bool is_constexpr =
        is_constexpr_container<clean_type>::value;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_CONSTEXPR_CONTAINER_TRAITS_HPP
