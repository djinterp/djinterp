/*******************************************************************************
* djinterp [test]                                                test_traits.hpp
*
* The toolkit for testing traits.
*   These are the shorthands and idioms a unit test needs to question a SFINAE
* or detection trait, as against the machinery that writes one.
* trait_detect.hpp makes traits, and type_traits.hpp section 1.2 gives the
* detection idiom they are built from; this header is the third corner: the
* words to ask whether the trait a suite tests behaves like a trait.
*
*   Why it is its own thing. A trait test cannot be written as an ordinary test
* is. The negative case (this expression is not valid for Type) cannot be
* spelled by writing the expression, as an ill-formed expression is a hard
* error, not a `false`. Every honest negative has to go through a SFINAE
* context first. That routing is mechanical, easy to get subtly wrong, and
* was worked out by hand in every suite that touched a trait; this header
* names it once.
*
*   What a trait test asks. Is the probed expression well-formed for Type
* (sections 1 and 2)? What does it yield: which type exactly, in which value
* category, throwing or not, constant or not (sections 1 and 2)? Does that
* answer hold across a set of types (section 3)? Is the trait itself a
* well-formed bool trait, with `::value`, `value_type`, `::type` and a `_v`
* companion that agrees (section 4)? Does it answer alike for `Type`,
* `const Type&`, `Type&&` and the rest (section 5)? Does it survive the types
* nobody thought to try (section 6)? And from C++20, does its concept face
* agree with it, and does the refinement ladder truly subsume (section 8)?
*
*   It uses, and does not spell again. The detection idiom exists already:
* is_detected, is_detected_exact, is_detected_convertible, detected_t,
* detected_or_t and nonesuch, all in type_traits.hpp section 1.2, all reached
* unqualified from djinterp::test. Nothing here renames them: a suite asking
* whether an expression is valid says is_detected, and one asking whether it
* yields exactly X says is_detected_exact. What is added is only what those
* cannot say: the value category, noexcept and constant-expression readings of
* a probe; the quantifiers a test wants, which do not short-circuit
* (conjunction stops at the first false, and so would hide a later cell that
* does not compile); the shape of a trait; the matrix of cv and reference
* forms; and the fixture zoo.
*
*   A failure reported, or the build failed. Nearly everything here comes down
* to a `constexpr bool`, on purpose: a suite hands the bool to its own check
* macro, and a broken trait shows as a red line in the console and the PDF.
* D_TEST_STATIC (section 7) is the other choice: it fails the build. Reach
* for it only where a regression should stop the line, as a dead build makes
* no report at all.
*
*   C++17 or later; below it this header is empty. The floor is the detection
* idiom's, not this header's: type_traits.hpp section 1.2 spells its template
* template parameters `template<typename...> typename Op`, which is C++17
* (P0522), whatever its own comment says of C++11. Past the floor, the `_v`
* companions need variable templates (C++14), is_valid's spelling in line
* needs generic lambdas (C++14), and section 8 needs concepts (C++20). A Trait
* parameter is spelled `template<typename...> typename`, as the probes' are,
* so a trait with a defaulted second parameter (is_bool_trait's
* `typename = void`) binds on Clang before 19 too, which does not apply
* P0522's relaxed matching to a unary template template parameter.
*
* HOW TO USE
* ----------
*     static_assert(holds_for_none<is_test_kind_set,
*                                  D_TEST_HOSTILE_TYPES>::value,
*                   "is_test_kind_set rejects the zoo");
*
*   Ask whether a trait behaves like a trait: the counting and quantifying
* helpers (count_holds, holds_for_all, holds_for_none) run it over a pack of
* the fixture types (DEmpty, DFinalType, DAbstract, DIncomplete, ...).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_KEYWORD_FIXTURES names the namespace the fixture types live in (fixtures
* by default). No D_CFG_* knob reaches this header.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.12
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROBE DECLARATORS
    -----------------
    1.  D_TEST_TYPE_PROBE
    2.  D_TEST_TYPE_PROBE_2
    3.  D_TEST_EXPR_PROBE
    4.  D_TEST_EXPR_PROBE_2
    5.  D_TEST_NOEXCEPT_PROBE
    6.  D_TEST_CONSTEXPR_PROBE
2.  READING A PROBE
    ---------------
    1.  is_nothrow_probe
    2.  yields_lvalue
        yields_xvalue
        yields_prvalue
    3.  is_valid
    4.  The _v companions
3.  QUANTIFIERS OVER TYPES
    ----------------------
    1.  count_true
    2.  count_holds
    3.  holds_for_all
        holds_for_any
        holds_for_none
    4.  The _v companions
4.  THE SHAPE OF A TRAIT
    --------------------
    1.  is_bool_trait
    2.  trait_is_well_formed
    3.  D_TEST_TRAIT_V_AGREES
    4.  The _v companions
5.  CV AND REFERENCE AGREEMENT
    --------------------------
    1.  The cells
    2.  DCvrefReport
    3.  trait_across_cvref
    4.  trait_ignores_cvref
6.  FIXTURES
    --------
    1.  Class types
    2.  Other types
    3.  The hostile lists
7.  PINS IN THE BUILD
    -----------------
    1.  D_TEST_STATIC
8.  THE CONCEPT LAYER
    -----------------
    1.  D_TEST_TRAIT_CONCEPT_AGREE
    2.  D_TEST_DECLARE_SUBSUMES
*/

#ifndef DJINTERP_TEST_TRAITS_HPP
#define DJINTERP_TEST_TRAITS_HPP 1

// the floor: below C++17 this file is empty
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::nullptr_t
#include <type_traits>  // std::integral_constant, std::void_t
#include <utility>      // std::declval
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/trait_detect.hpp"  // D_VOID_T, D_TYPE_TRAIT_*
#include "../../../cpp/meta/type_traits.hpp"   // the detection idiom


// D_KEYWORD_FIXTURES
//   keyword: resolves to `fixtures`, the name of the namespace the fixture
// types live in. Guarded, so a build may name it otherwise.
#ifndef D_KEYWORD_FIXTURES
    #define D_KEYWORD_FIXTURES fixtures
#endif  // D_KEYWORD_FIXTURES

// NS_FIXTURES
//   namespace: opens the fixtures namespace (D_KEYWORD_FIXTURES).
#ifndef NS_FIXTURES
    #define NS_FIXTURES D_NAMESPACE(D_KEYWORD_FIXTURES)
#endif  // NS_FIXTURES

NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  PROBE DECLARATORS
//==============================================================================
//   a probe is an alias template whose instantiation is well-formed exactly
// when the thing under test is.  It is the unit of a trait test: the probe
// carries the question, and the queries in section 2 read the answer off it
// without ever making the compiler commit to the expression.
//
//   Four flavors, as there are four separate facts a probe can carry and no
// one spelling carries more than one of them. D_TEST_TYPE_PROBE asks whether
// a type expression is well-formed. D_TEST_EXPR_PROBE asks whether an
// expression is, and, as the probe is its decltype, what type and value
// category it yields. D_TEST_NOEXCEPT_PROBE asks too whether it does not
// throw, and D_TEST_CONSTEXPR_PROBE whether it is a constant expression.
//
//   Every declarator names its type parameter `Type` (and `Other`, for the
// binary forms), so the expression body is written against those names.  They
// are alias TEMPLATES, so they must be declared at namespace or class scope -
// never inside a test function.  For the one-off, in-function case there is
// is_valid (section 2), which needs no declaration at all.
//
//   These macros sit at file scope in the preprocessor's eyes and are
// namespace-agnostic; the probe they emit lands in whatever namespace the
// macro is invoked in (normally the suite's own djinterp::testing).
//
//   An expression probe (EXPR, NOEXCEPT, CONSTEXPR) is an alias of a member
// of a class template, d_internal_probe_<name>, whose partial specialization
// holds the expression. The expression must sit there, not in the alias
// itself: MSVC skips the access check on an expression reached through an
// alias template, so a probe of a private member would be detected there
// (the fixture DPrivateMembers). In a partial specialization's argument
// every compiler checks it. The probe is still the expression's decltype.

D_ENV_PP_VARIADIC_QUIET_BEGIN

// 1.1    D_TEST_TYPE_PROBE
//------------------------------------------------------------------------------
// D_TEST_TYPE_PROBE
//   macro: names a one-parameter TYPE probe over `Type`.  Instantiation is
// well-formed iff the type expression is.  This is the probe for nested
// typedefs, alias-template applications, and anything else that is a type
// rather than an expression.
//
// Usage:
//   D_TEST_TYPE_PROBE(p_value_type, typename Type::value_type)
//   ...
//   is_detected<p_value_type, my_type>::value
#define D_TEST_TYPE_PROBE(PROBE_NAME, ...)                                    \
    template<typename Type>                                                   \
    using PROBE_NAME = __VA_ARGS__;

// 1.2    D_TEST_TYPE_PROBE_2
//------------------------------------------------------------------------------
// D_TEST_TYPE_PROBE_2
//   macro: the binary form of D_TEST_TYPE_PROBE, over `Type` and `Other`.
#define D_TEST_TYPE_PROBE_2(PROBE_NAME, ...)                                  \
    template<typename Type,                                                   \
             typename Other>                                                  \
    using PROBE_NAME = __VA_ARGS__;

// 1.3    D_TEST_EXPR_PROBE
//------------------------------------------------------------------------------
// D_TEST_EXPR_PROBE
//   macro: names a one-parameter EXPRESSION probe over `Type`.  The probe is
// the `decltype` of the expression, so a successful detection hands back not
// just "well-formed" but the exact result type - which is what lets
// is_detected_exact, is_detected_convertible and the yields_* family in
// section 2 say something sharper than yes/no.
//
//   Write the expression with std::declval so no object is required and the
// value category under test is stated explicitly: `declval<Type&>()` for a
// mutable lvalue, `declval<const Type&>()` for an immutable one,
// `declval<Type>()` for an rvalue.
//
// Usage:
//   D_TEST_EXPR_PROBE(DPSize, std::declval<const Type&>().size())
//   ...
//   is_detected_convertible<std::size_t, DPSize, my_type>::value
#define D_TEST_EXPR_PROBE(PROBE_NAME, ...)                                    \
    template<typename Type,                                                   \
             typename = void>                                                 \
    struct d_internal_probe_##PROBE_NAME                                      \
    {};                                                                       \
    template<typename Type>                                                   \
    struct d_internal_probe_##PROBE_NAME<Type,                                \
                                         std::void_t<decltype(__VA_ARGS__)>>  \
    {                                                                         \
        using type = decltype(__VA_ARGS__);                                   \
    };                                                                        \
    template<typename Type>                                                   \
    using PROBE_NAME = typename d_internal_probe_##PROBE_NAME<Type>::type;

// 1.4    D_TEST_EXPR_PROBE_2
//------------------------------------------------------------------------------
// D_TEST_EXPR_PROBE_2
//   macro: the binary form of D_TEST_EXPR_PROBE, over `Type` and `Other` -
// the shape every cross-type question wants (comparability, assignability,
// constructibility from, conversion to).
//
// Usage:
//   D_TEST_EXPR_PROBE_2(p_eq, std::declval<const Type&>() ==
//                             std::declval<const Other&>())
//   ...
//   is_detected<p_eq, my_type, other_type>::value
#define D_TEST_EXPR_PROBE_2(PROBE_NAME, ...)                                  \
    template<typename Type,                                                   \
             typename Other,                                                  \
             typename = void>                                                 \
    struct d_internal_probe_##PROBE_NAME                                      \
    {};                                                                       \
    template<typename Type,                                                   \
             typename Other>                                                  \
    struct d_internal_probe_##PROBE_NAME<Type,                                \
                                         Other,                               \
                                         std::void_t<decltype(__VA_ARGS__)>>  \
    {                                                                         \
        using type = decltype(__VA_ARGS__);                                   \
    };                                                                        \
    template<typename Type,                                                   \
             typename Other>                                                  \
    using PROBE_NAME =                                                        \
        typename d_internal_probe_##PROBE_NAME<Type, Other>::type;

// 1.5    D_TEST_NOEXCEPT_PROBE
//------------------------------------------------------------------------------
// D_TEST_NOEXCEPT_PROBE
//   macro: names a probe that is well-formed iff the expression is, and whose
// `::value` reports whether that expression is non-throwing.  Two facts, one
// probe, and they must travel together: `noexcept(EXPR)` on an ill-formed
// EXPR is a hard error, so "is it noexcept" is only askable of an expression
// already known to be valid.  Wrapping the noexcept operator in the alias
// makes ill-formedness a substitution failure instead.
//
//   Read it with is_nothrow_probe (section 2), which folds the two facts
// into the single bool a test wants: valid AND non-throwing.  To tell an
// ill-formed expression apart from a merely throwing one, pair it with a
// D_TEST_EXPR_PROBE over the same expression.
//
// Usage:
//   D_TEST_NOEXCEPT_PROBE(p_swap_nothrow,
//                         std::declval<Type&>().swap(std::declval<Type&>()))
//   ...
//   is_nothrow_probe<p_swap_nothrow, my_type>::value
#define D_TEST_NOEXCEPT_PROBE(PROBE_NAME, ...)                                \
    template<typename Type,                                                   \
             typename = void>                                                 \
    struct d_internal_probe_##PROBE_NAME                                      \
    {};                                                                       \
    template<typename Type>                                                   \
    struct d_internal_probe_##PROBE_NAME<Type,                                \
                                         std::void_t<decltype(__VA_ARGS__)>>  \
    {                                                                         \
        using type = std::integral_constant<bool, noexcept(__VA_ARGS__)>;     \
    };                                                                        \
    template<typename Type>                                                   \
    using PROBE_NAME = typename d_internal_probe_##PROBE_NAME<Type>::type;

// 1.6    D_TEST_CONSTEXPR_PROBE
//------------------------------------------------------------------------------
// D_TEST_CONSTEXPR_PROBE
//   macro: names a probe that is well-formed iff the expression is a CONSTANT
// expression.  The expression is evaluated, discarded, and replaced by a
// literal `0` in a template-argument position - so it must survive the
// compiler's constant evaluator to get there, whatever its own type.  A
// non-constant expression fails in the immediate context of the substitution
// and is therefore detected as false rather than diagnosed.
//
//   Read it with is_detected, exactly like a type probe: it either forms or
// it does not.
//
//   Caveat: the probe conflates "ill-formed" with "well-formed but not
// constant".  Pair it with a D_TEST_EXPR_PROBE over the same expression when
// the difference matters - EXPR detected + CONSTEXPR not detected is
// precisely "compiles, but is not constexpr".
//
//   On MSVC itself (cl, not clang-cl), an expression that is well-formed but
// not constant is an error there (C2975), not false: cl does not take a
// template argument that is not constant as a substitution failure. Nor does
// it take some ill-formed ones so, such as a cast to a type that has no such
// constructor (C2440). Probe such an expression only where
// D_ENV_COMPILER_MSVC is not defined; a D_TEST_EXPR_PROBE over it serves on
// every compiler.
//
// Usage:
//   D_TEST_CONSTEXPR_PROBE(p_make_ce, make_test_kind(1, "k", 0, true))
//   ...
//   is_detected<p_make_ce, my_type>::value
#define D_TEST_CONSTEXPR_PROBE(PROBE_NAME, ...)                               \
    template<typename Type,                                                   \
             typename = void>                                                 \
    struct d_internal_probe_##PROBE_NAME                                      \
    {};                                                                       \
    template<typename Type>                                                   \
    struct d_internal_probe_##PROBE_NAME<                                     \
        Type,                                                                 \
        std::void_t<std::integral_constant<int, ((void)(__VA_ARGS__), 0)>>>   \
    {                                                                         \
        using type = std::integral_constant<int, ((void)(__VA_ARGS__), 0)>;   \
    };                                                                        \
    template<typename Type>                                                   \
    using PROBE_NAME = typename d_internal_probe_##PROBE_NAME<Type>::type;
D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 2.  READING A PROBE
//==============================================================================
//   the plain readings are spelled already, in type_traits.hpp section 1.2,
// and are used from here as they are: is_detected<P, T...> (is the probe
// well-formed?), is_detected_exact<X, P, T...> (and is its result exactly
// X?), is_detected_convertible<X, P, T...> (and does its result convert to
// X?), detected_t<P, T...> (the result type, or `nonesuch`) and
// detected_or_t<D, P, T...> (the result type, or D). What follows is only
// what those cannot say.

// 2.1    is_nothrow_probe
//------------------------------------------------------------------------------
// is_nothrow_probe
//   trait: reads a D_TEST_NOEXCEPT_PROBE.  True iff the probed expression is
// BOTH well-formed for `Types...` AND non-throwing.  An ill-formed
// expression reads as false rather than as a diagnostic, which is the whole
// point: it makes the negative case testable.
template<template<typename...> typename Probe,
         typename...                    Types>
struct is_nothrow_probe
    : detected_or_t<std::false_type, Probe, Types...>
{};

// 2.2    yields_lvalue, yields_xvalue and yields_prvalue
//------------------------------------------------------------------------------
// yields_lvalue
//   trait: true iff the EXPRESSION probe is well-formed and its result is an
// lvalue - that is, `decltype(EXPR)` is `X&`.  The question every accessor
// test asks and no plain detection trait answers: `front()` returning a
// reference and `front()` returning a copy are both "detected".
template<template<typename...> typename Probe,
         typename...                    Types>
struct yields_lvalue
    : std::is_lvalue_reference<detected_t<Probe, Types...>>
{};

// yields_xvalue
//   trait: true iff the probe is well-formed and its result is an xvalue -
// `decltype(EXPR)` is `X&&`.
template<template<typename...> typename Probe,
         typename...                    Types>
struct yields_xvalue
    : std::is_rvalue_reference<detected_t<Probe, Types...>>
{};

// yields_prvalue
//   trait: true iff the probe is well-formed and its result is a prvalue -
// `decltype(EXPR)` is a non-reference.  The detection guard is load-bearing:
// on failure detected_t yields `nonesuch`, which is not a reference either,
// so a naive `!is_reference<detected_t<...>>` would report every ill-formed
// expression as a prvalue.
template<template<typename...> typename Probe,
         typename...                    Types>
struct yields_prvalue
    : bool_constant<
        ( is_detected<Probe, Types...>::value &&
          (!std::is_reference<detected_t<Probe, Types...>>::value) )>
{};

// 2.3    is_valid
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief is_valid's SFINAE dispatch, for a `Probe` callable on `Args...`:
     *        this overload survives substitution only then.
     *
     * @param[in] _tag  the literal 0 the caller passes, for which the ellipsis
     *                  overload is always a worse match.
     * @return `true`.
     *
     * The call's result goes through `void(...)`, not a bare comma, so a
     * probed type that overloads `operator,` (fixtures::DEvil) cannot take
     * over the dispatch.
     */
    template<typename    Probe,
             typename... Args>
    D_CONSTEXPR
    auto
    valid_call(
        int _tag
    ) -> decltype(void(std::declval<Probe>()(std::declval<Args>()...)), true)
    {
        return ( (void)_tag, true );
    }

    /**
     * @brief is_valid's fallback, reached only when the call above fails to
     *        substitute.
     *
     * @return `false`.
     */
    template<typename    Probe,
             typename... Args>
    D_CONSTEXPR
    bool
    valid_call(
        ...
    )
    {
        return false;
    }

NS_END  // internal

/**
 * @brief Says whether `_probe(std::declval<Args>()...)` is a well-formed call:
 *        a probe spelled in line.
 *
 * @param[in] _probe  a generic lambda whose trailing return type names the
 *                    expression under test; never called.
 * @return `true` when the call is well-formed.
 *
 * It answers on the spot, with no alias template declared and no name added
 * to the suite's namespace: for the one-off question, where a declarator from
 * section 1 serves a probe several tests share. Only the lambda's declaration
 * is considered, so an empty body is right. Spell its trailing return type
 * `decltype(void( EXPR ))`: `void(...)` makes the return type void whatever
 * EXPR is (so the empty body is plainly well-formed) and gives an overloaded
 * `operator,` no say. It needs generic lambdas (C++14) to be useful; the
 * function itself asks for nothing.
 *
 *     const bool ok = is_valid<my_type&>(
 *         [](auto&& _x) -> decltype(void(_x.size())) {});
 *
 *     const bool no = is_valid<my_type&, int>(
 *         [](auto&& _x, auto&& _i) -> decltype(void(_x.at(_i))) {});
 */
template<typename... Args,
         typename    Probe>
D_NODISCARD D_CONSTEXPR
bool
is_valid(
    Probe&& _probe
)
{
    return ( (void)_probe,
             internal::valid_call<Probe&&, Args...>(0) );
}

// 2.4    The _v companions
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // is_nothrow_probe_v
    //   value: convenience alias for is_nothrow_probe<...>::value.
    template<template<typename...> typename Probe,
             typename...                    Types>
    constexpr bool is_nothrow_probe_v =
        is_nothrow_probe<Probe, Types...>::value;

    // yields_lvalue_v
    //   value: convenience alias for yields_lvalue<...>::value.
    template<template<typename...> typename Probe,
             typename...                    Types>
    constexpr bool yields_lvalue_v =
        yields_lvalue<Probe, Types...>::value;

    // yields_xvalue_v
    //   value: convenience alias for yields_xvalue<...>::value.
    template<template<typename...> typename Probe,
             typename...                    Types>
    constexpr bool yields_xvalue_v =
        yields_xvalue<Probe, Types...>::value;

    // yields_prvalue_v
    //   value: convenience alias for yields_prvalue<...>::value.
    template<template<typename...> typename Probe,
             typename...                    Types>
    constexpr bool yields_prvalue_v =
        yields_prvalue<Probe, Types...>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 3.  QUANTIFIERS OVER TYPES
//==============================================================================
//   "the trait is true for these and false for those" is the shape of nearly
// every trait test, and conjunction / disjunction are the wrong tools for it.
// They SHORT-CIRCUIT: conjunction stops at the first false, disjunction at
// the first true, and the instantiations past that point never happen.  In
// production that is a feature.  In a test it is a hole - the cell that would
// have failed to compile is precisely the one you needed to reach.
//
//   count_holds below evaluates every cell, always, and the three quantifiers
// derive from it.  A trait that hard-errors on the fourth of five types
// therefore breaks the build here instead of hiding behind the third.

// 3.1    count_true
//------------------------------------------------------------------------------
NS_INTERNAL

    // count_true
    //   trait: the number of `true` values in a bool pack.  Recursive rather
    // than folded so the C++11-era spelling still reads the same; the pack is
    // fully expanded by the caller, so every trait instantiation in it has
    // already happened by the time this is entered.
    template<bool... Values>
    struct count_true;

    // count_true specialization (the empty pack)
    //   trait: base case - the empty pack holds nothing.
    template<>
    struct count_true<>
    {
        static D_CONSTEXPR std::size_t value = 0;
    };

    // count_true specialization (a head and a tail)
    //   trait: adds the head to the count of the tail.
    template<bool    Value,
             bool... Rest>
    struct count_true<Value, Rest...>
    {
        static D_CONSTEXPR std::size_t value =
            ( (Value ? static_cast<std::size_t>(1)
                      : static_cast<std::size_t>(0)) +
              count_true<Rest...>::value );
    };

NS_END  // internal

// 3.2    count_holds
//------------------------------------------------------------------------------
// count_holds
//   trait: how many of `Types...` satisfy `Trait`.  Every `Trait<Type>`
// in the pack is instantiated - there is no short-circuit - so this doubles
// as the blunt instrument that proves a trait is SFINAE-friendly across a
// type set: if any cell hard-errors instead of answering, the build stops
// here.  (That is the only way to detect a non-SFINAE-friendly trait from
// inside the same translation unit; a hard error cannot be caught, only
// provoked.)
template<template<typename...> typename Trait,
         typename...                 Types>
struct count_holds
    : std::integral_constant<
          std::size_t,
          internal::count_true<Trait<Types>::value...>::value>
{};

// 3.3    holds_for_all, holds_for_any and holds_for_none
//------------------------------------------------------------------------------
// holds_for_all
//   trait: true iff `Trait` is satisfied by every one of `Types...`.  The
// positive battery.
template<template<typename...> typename Trait,
         typename...                 Types>
struct holds_for_all
    : bool_constant<
        ( count_holds<Trait, Types...>::value == sizeof...(Types) )>
{};

// holds_for_any
//   trait: true iff `Trait` is satisfied by at least one of `Types...`.
template<template<typename...> typename Trait,
         typename...                 Types>
struct holds_for_any
    : bool_constant<( count_holds<Trait, Types...>::value > 0 )>
{};

// holds_for_none
//   trait: true iff `Trait` is satisfied by none of `Types...`.  The
// negative battery - and, paired with the D_TEST_HOSTILE_* lists in section
// 6, the statement "this trait rejects everything it should reject and
// survives everything it cannot classify".
template<template<typename...> typename Trait,
         typename...                 Types>
struct holds_for_none
    : bool_constant<( count_holds<Trait, Types...>::value == 0 )>
{};

// 3.4    The _v companions
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // count_holds_v
    //   value: convenience alias for count_holds<...>::value.
    template<template<typename...> typename Trait,
             typename...                 Types>
    constexpr std::size_t count_holds_v =
        count_holds<Trait, Types...>::value;

    // holds_for_all_v
    //   value: convenience alias for holds_for_all<...>::value.
    template<template<typename...> typename Trait,
             typename...                 Types>
    constexpr bool holds_for_all_v =
        holds_for_all<Trait, Types...>::value;

    // holds_for_any_v
    //   value: convenience alias for holds_for_any<...>::value.
    template<template<typename...> typename Trait,
             typename...                 Types>
    constexpr bool holds_for_any_v =
        holds_for_any<Trait, Types...>::value;

    // holds_for_none_v
    //   value: convenience alias for holds_for_none<...>::value.
    template<template<typename...> typename Trait,
             typename...                 Types>
    constexpr bool holds_for_none_v =
        holds_for_none<Trait, Types...>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 4.  THE SHAPE OF A TRAIT
//==============================================================================
//   a trait is not just a `::value`.  The standard's UnaryTypeTrait contract -
// which every trait emitted by trait_detect.hpp inherits by construction, and
// which every hand-written one is supposed to honour - says the trait is
// publicly and unambiguously derived from an `integral_constant`, and
// therefore carries `value_type`, `type`, a conversion to its value type and
// a call operator that yields it.  Code downstream relies on all of that:
// `std::conditional_t<is_foo<T>{}, ...>` needs the conversion,
// `conjunction<is_foo<T>, is_bar<T>>` needs `::value` to be a bool, and a
// concept face needs `::value` to be a constant expression.
//
//   A trait that answers correctly but is shaped wrong will pass every test a
// suite thinks to write and then break at the first use site that leans on
// the contract.  is_bool_trait is that missing test.

// 4.1    is_bool_trait
//------------------------------------------------------------------------------
// is_bool_trait
//   trait: true iff `Trait` - an INSTANTIATED trait, e.g. `is_foo<int>`, not
// the template - has the shape the standard requires of a bool trait: a
// nested `value_type` that is exactly bool; a `::value` usable as a constant
// expression; a nested `type` that is `bool_constant<value>`; public,
// unambiguous derivation from `bool_constant<value>`; and a conversion to
// bool and a call operator, both inherited from that base and both probed
// here in case an override has shadowed them.
//
//   Every clause is probed, so an instantiation missing any of them reads as
// false instead of diagnosing.  `is_bool_trait<nonesuch>` is false, as is
// `is_bool_trait<int>`.
template<typename Trait,
         typename = void>
struct is_bool_trait : std::false_type
{};

// is_bool_trait specialization (every member present)
//   trait: the specialization reached once every member the contract names is
// present; it then checks that they say the right things.
template<typename Trait>
struct is_bool_trait<
    Trait,
    D_VOID_T<typename Trait::value_type,
             typename Trait::type,
             std::integral_constant<bool, Trait::value>,
             decltype(static_cast<bool>(std::declval<const Trait&>())),
             decltype(std::declval<const Trait&>()())>>
    : bool_constant<
        ( std::is_same<typename Trait::value_type, bool>::value  &&
          std::is_same<typename Trait::type,
                       bool_constant<Trait::value>>::value       &&
          std::is_base_of<bool_constant<Trait::value>, Trait>::value )>
{};

// 4.2    trait_is_well_formed
//------------------------------------------------------------------------------
NS_INTERNAL

    // DWellFormedBinder
    //   trait: binds `Trait` so that "is `Trait<Type>` a well-formed bool
    // trait?" becomes the one-parameter trait the quantifiers in section 3
    // take.  Declared after is_bool_trait, which it names.
    template<template<typename...> typename Trait>
    struct DWellFormedBinder
    {
        // check
        //   trait: is_bool_trait applied to one instantiation of Trait.
        template<typename Type>
        using check = is_bool_trait<Trait<Type>>;
    };

NS_END  // internal

// trait_is_well_formed
//   trait: true iff `Trait<Type>` is a well-formed bool trait for every one
// of `Types...`.  The shape check, run over a battery - and the natural
// partner of the D_TEST_HOSTILE_* lists, since a trait's shape is exactly the
// thing most likely to quietly degrade on the types its author never tried.
template<template<typename...> typename Trait,
         typename...                 Types>
struct trait_is_well_formed
    : holds_for_all<internal::DWellFormedBinder<Trait>::template check,
                    Types...>
{};

// 4.3    D_TEST_TRAIT_V_AGREES
//------------------------------------------------------------------------------
// D_TEST_TRAIT_V_AGREES
//   macro: constant expression, true iff the `_v` companion of TRAIT agrees
// with `TRAIT<...>::value` for the same arguments.  The two are emitted from
// different macros (D_TYPE_TRAIT_TRUE and D_TYPE_TRAIT_VALUE_BOOL) and are
// hand-written just as often; nothing but a test keeps them in step, and a
// stale `_v` pointing at a renamed or re-based trait is a silent, total
// inversion of the answer at every call site that prefers the shorthand.
//
//   TRAIT is pasted, so pass the trait's NAME, not an instantiation - a
// qualified name is fine (only its last token is pasted onto `_v`).  On a
// standard without variable templates there is no `_v` to disagree with, so
// the check is vacuously true.
//
// Usage:
//   D_TEST_TRAIT_V_AGREES(is_test_kind_set, kind_set_type)
//   D_TEST_TRAIT_V_AGREES(::djinterp::test::is_test_kind_set, int)
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_TEST_TRAIT_V_AGREES(TRAIT, ...)                                 \
        ( (TRAIT##_v<__VA_ARGS__>) == (TRAIT<__VA_ARGS__>::value) )
    D_ENV_PP_VARIADIC_QUIET_END
#else
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #define D_TEST_TRAIT_V_AGREES(TRAIT, ...) (true)
    D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 4.4    The _v companions
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // is_bool_trait_v
    //   value: convenience alias for is_bool_trait<Trait>::value.
    template<typename Trait>
    constexpr bool is_bool_trait_v = is_bool_trait<Trait>::value;

    // trait_is_well_formed_v
    //   value: convenience alias for trait_is_well_formed<...>::value.
    template<template<typename...> typename Trait,
             typename...                 Types>
    constexpr bool trait_is_well_formed_v =
        trait_is_well_formed<Trait, Types...>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 5.  CV AND REFERENCE AGREEMENT
//==============================================================================
//   almost every trait in the framework is written to be cv-ref agnostic -
// D_TYPE_TRAIT_HAS_TYPE strips through `clean_t`, and traits that dispatch on
// a class template do the same by hand (is_test_kind_set is
// `internal::..._instantiation<clean_t<Type>>`).  A trait that FORGETS the
// strip still passes every test written against the bare type and then
// answers false the first time a caller hands it a `const T&`.
//
//   The obvious test - probe all eight forms and AND them together - loses
// the one fact worth reporting: WHICH form broke.  DCvrefReport keeps the
// cells, so a failing suite says "const volatile Type" instead of "cvref:
// FAIL".

// 5.1    The cells
//------------------------------------------------------------------------------
//   the eight forms a cv-ref-agnostic trait must answer identically for.
// Named once, here, so the report builder and the agreement trait cannot
// drift apart.  Each is total: add_const / add_lvalue_reference and their
// siblings are no-ops on the types (void, functions, references) that cannot
// take the qualifier, so the cells are well-formed for every `Type` a trait
// might be handed.
NS_INTERNAL

    // DCellConst
    //   type: `const Type`.
    template<typename Type>
    using DCellConst = typename std::add_const<Type>::type;

    // DCellVolatile
    //   type: `volatile Type`.
    template<typename Type>
    using DCellVolatile = typename std::add_volatile<Type>::type;

    // DCellCv
    //   type: `const volatile Type`.
    template<typename Type>
    using DCellCv = typename std::add_cv<Type>::type;

    // DCellLvalueRef
    //   type: `Type&`.
    template<typename Type>
    using DCellLvalueRef = typename std::add_lvalue_reference<Type>::type;

    // DCellConstLvalueRef
    //   type: `const Type&` - the form a by-const-reference parameter hands
    // a trait, and the one most often forgotten.
    template<typename Type>
    using DCellConstLvalueRef =
        typename std::add_lvalue_reference<DCellConst<Type>>::type;

    // DCellRvalueRef
    //   type: `Type&&`.
    template<typename Type>
    using DCellRvalueRef = typename std::add_rvalue_reference<Type>::type;

    // DCellConstRvalueRef
    //   type: `const Type&&`.
    template<typename Type>
    using DCellConstRvalueRef =
        typename std::add_rvalue_reference<DCellConst<Type>>::type;

NS_END  // internal

// 5.2    DCvrefReport
//------------------------------------------------------------------------------
// DCvrefReport
//   struct: the eight-cell outcome of asking one trait about one type under
// every cv-ref qualification.  An aggregate of bools, so it is a literal type
// and the whole matrix is computed during constant evaluation; the accessors
// are what a suite actually reports.
struct DCvrefReport
{
    /**
     * @brief Names the first cell whose answer differs from the bare type's.
     *
     * @return the cell's name ("const volatile Type"), or nullptr when every
     *         cell agrees.
     *
     * This is what turns a failed cv-ref check from "something is wrong" into
     * "`const volatile Type` is wrong": the difference between a report line
     * and a debugging session.
     */
    D_CONSTEXPR
    const char* first_disagreement() const D_NOEXCEPT
    {
        return (with_const       != bare) ? "const Type"
             : (with_volatile    != bare) ? "volatile Type"
             : (with_cv          != bare) ? "const volatile Type"
             : (lvalue_ref       != bare) ? "Type&"
             : (const_lvalue_ref != bare) ? "const Type&"
             : (rvalue_ref       != bare) ? "Type&&"
             : (const_rvalue_ref != bare) ? "const Type&&"
             :                              nullptr;
    }

    /**
     * @brief Says whether every cell answers as the bare type does.
     *
     * @return `true` when they all agree.
     *
     * It is the question a cv-ref test asks; a trait uniformly `false`
     * satisfies it as well as one uniformly `true`, so pair it with `bare`
     * (or with all() or none()) to pin the polarity.
     */
    D_CONSTEXPR
    bool agrees() const D_NOEXCEPT
    {
        return (first_disagreement() == nullptr);
    }

    /**
     * @brief Says whether the trait holds for all eight forms.
     *
     * @return `true` when it does.
     */
    D_CONSTEXPR
    bool all() const D_NOEXCEPT
    {
        return ( bare              &&
                 with_const        &&
                 with_volatile     &&
                 with_cv           &&
                 lvalue_ref        &&
                 const_lvalue_ref  &&
                 rvalue_ref        &&
                 const_rvalue_ref );
    }

    /**
     * @brief Says whether the trait holds for none of the eight forms.
     *
     * @return `true` when it holds for none.
     */
    D_CONSTEXPR
    bool none() const D_NOEXCEPT
    {
        return ( (!bare)              &&
                 (!with_const)        &&
                 (!with_volatile)     &&
                 (!with_cv)           &&
                 (!lvalue_ref)        &&
                 (!const_lvalue_ref)  &&
                 (!rvalue_ref)        &&
                 (!const_rvalue_ref) );
    }

    bool bare;              // `Type`
    bool with_const;        // `const Type`
    bool with_volatile;     // `volatile Type`
    bool with_cv;           // `const volatile Type`
    bool lvalue_ref;        // `Type&`
    bool const_lvalue_ref;  // `const Type&`
    bool rvalue_ref;        // `Type&&`
    bool const_rvalue_ref;  // `const Type&&`
};

// 5.3    trait_across_cvref
//------------------------------------------------------------------------------
/**
 * @brief Asks `Trait` about all eight cv and reference forms of `Type`.
 *
 * @return the report, filled.
 *
 * Constexpr, so a suite can hold the result in a `constexpr DCvrefReport` and
 * still print the failing cell's name at run time.
 *
 *     D_CONSTEXPR DCvrefReport r =
 *         trait_across_cvref<is_test_kind_set, kind_set_type>();
 *
 *     ok &= D_TK_CHECK(r.all(),
 *                      "is_test_kind_set: cv-ref agnostic");
 */
template<template<typename...> typename Trait,
         typename                       Type>
D_NODISCARD D_CONSTEXPR
DCvrefReport
trait_across_cvref()
{
    return DCvrefReport{
        Trait<Type>::value,
        Trait<internal::DCellConst<Type>>::value,
        Trait<internal::DCellVolatile<Type>>::value,
        Trait<internal::DCellCv<Type>>::value,
        Trait<internal::DCellLvalueRef<Type>>::value,
        Trait<internal::DCellConstLvalueRef<Type>>::value,
        Trait<internal::DCellRvalueRef<Type>>::value,
        Trait<internal::DCellConstRvalueRef<Type>>::value
    };
}

// 5.4    trait_ignores_cvref
//------------------------------------------------------------------------------
// trait_ignores_cvref
//   trait: true iff `Trait` answers identically for all eight cv-ref forms
// of `Type` - the report's agrees(), lifted to a trait so it can be pinned
// with D_TEST_STATIC or folded into a larger constant expression.
template<template<typename...> typename Trait,
         typename                    Type>
struct trait_ignores_cvref
    : bool_constant<trait_across_cvref<Trait, Type>().agrees()>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // trait_ignores_cvref_v
    //   value: convenience alias for trait_ignores_cvref<...>::value.
    template<template<typename...> typename Trait,
             typename                    Type>
    constexpr bool trait_ignores_cvref_v =
        trait_ignores_cvref<Trait, Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 6.  FIXTURES
//==============================================================================
//   the type zoo. A trait test is only as good as the types it is tried on, and
// the types a trait's author thinks of are, by construction, the types the
// trait already handles. The fixtures below are the ones nobody thinks of -
// each is here because it is a known way for a detection trait to be WRONG
// rather than merely false:
//
//     DPrivateMembers     access failure must be a substitution failure
//     DAmbiguousMembers   ambiguous lookup must be a substitution failure
//     DIncomplete         a probe must not require completeness
//     DGreedy             converts to anything: catches a trait that tests
//                         convertibility where it meant to test an expression
//     DEvil               overloads `operator&` and `operator,`: catches a
//                         probe that spells `&x` or leans on a bare comma
//     DThrowing           the negative for every noexcept probe
//     DNonliteral         the negative for every constexpr probe
//     the non-class list  void, functions, arrays, references, enums, member
//                         pointers - the shapes that turn a careless
//                         `Type::value_type` into a hard error
//
//   None of these is exotic.  Every one of them is a type a generic container
// or a generic algorithm will eventually be instantiated on.
//
//   The fixtures declare, and mostly do not define, their members: a trait
// only ever names them in unevaluated operands, which does not odr-use them,
// so there is nothing to link.

// 6.1    Class types
//------------------------------------------------------------------------------
NS_FIXTURES

// DEmpty
//   struct: no members at all.  Every member probe must report false for it,
// and none may diagnose.
struct DEmpty
{
};

// DIncomplete
//   struct: declared and never defined.  A probe must tolerate it - report
// false - rather than instantiate anything that requires a complete type.
struct DIncomplete;

// DAbstract
//   struct: carries a pure virtual, so it is never an object type.  Anything
// that tries to materialize a value of it (rather than a reference) breaks.
struct DAbstract
{
    /**
     * @brief Destroys it; virtual, as a polymorphic base's destructor is.
     */
    virtual
    ~DAbstract() = default;

    /**
     * @brief The pure virtual that keeps it abstract; never defined.
     */
    virtual
    void run() = 0;
};

// DFinalType
//   struct: cannot be derived from.  The fixture for any trait that probes by
// inheriting from its subject.
struct DFinalType final
{
};

// DPrivateMembers
//   class: carries a `value_type` and a `size()` that are both PRIVATE.  A
// correct probe reports false; a probe that ignores access control fails to
// compile.  Access checking is part of substitution, so the failure lands in
// the immediate context - this fixture is what proves a probe relies on that
// rather than on luck.
//
//   Its members keep their names, without m_, as the names a probe asks for
// are the point.
class DPrivateMembers
{
private:
    using value_type = int;

    /**
     * @brief The private size() a probe must not see; never defined.
     *
     * @return nothing, as it is never called.
     */
    int size() const;
};

// DValueTypeA
//   struct: a base carrying `value_type`.  Half of DAmbiguousMembers.
struct DValueTypeA
{
    using value_type = int;
};

// DValueTypeB
//   struct: a second base carrying `value_type`.  The other half.
struct DValueTypeB
{
    using value_type = char;
};

// DAmbiguousMembers
//   struct: inherits `value_type` from two bases, so the name is ambiguous.
// Lookup fails in the immediate context - another substitution failure a
// probe has to survive rather than diagnose.
struct DAmbiguousMembers : DValueTypeA,
                           DValueTypeB
{
};

// DGreedy
//   struct: converts to ANYTHING, via a template conversion operator.  It
// satisfies every convertibility-shaped probe and no expression-shaped one,
// which makes it the fixture that separates the two: a trait that claims
// `DGreedy` models a contract is testing convertibility where it meant to test
// an expression.
struct DGreedy
{
    /**
     * @brief Converts to any type; declared, never defined.
     *
     * @return nothing, as it is never called.
     */
    template<typename Type>
    operator Type() const;
};

// DEvil
//   struct: overloads unary `operator&` and `operator,` - the two operators a
// carelessly written probe routes through by accident.  A probe that says
// `&_x` where it meant `std::addressof(_x)`, or that separates sub-expressions
// with a bare comma, silently changes meaning here and nowhere else.
struct DEvil
{
    /**
     * @brief The unary `&` a careless probe takes the address with; declared,
     *        never defined.
     *
     * @return nothing, as it is never called.
     */
    void* operator&() const;

    /**
     * @brief The comma a careless probe separates with; declared, never
     *        defined.
     *
     * @param[in] _rhs  the right operand.
     * @return nothing, as it is never called.
     */
    template<typename Type>
    DEvil operator,(
        Type&& _rhs
    ) const;
};

// DThrowing
//   struct: default-constructs, copies, assigns and destroys, and none of it
// is noexcept.  The negative fixture for every noexcept probe.
//
//   Its members are declared and never defined.
struct DThrowing
{
    /**
     * @brief Default-constructs, not noexcept.
     */
    DThrowing();

    /**
     * @brief Copies, not noexcept.
     *
     * @param[in] _other  the source.
     */
    DThrowing(
        const DThrowing& _other
    );

    /**
     * @brief Moves, not noexcept.
     *
     * @param[in,out] _other  the source.
     */
    DThrowing(
        DThrowing&& _other
    );

    /**
     * @brief Copy-assigns, not noexcept.
     *
     * @param[in] _other  the source.
     * @return this.
     */
    DThrowing& operator=(
        const DThrowing& _other
    );

    /**
     * @brief Move-assigns, not noexcept.
     *
     * @param[in,out] _other  the source.
     * @return this.
     */
    DThrowing& operator=(
        DThrowing&& _other
    );

    /**
     * @brief Destroys, not noexcept.
     */
    ~DThrowing();
};

// DNothrowing
//   struct: the noexcept mirror of `DThrowing` - same surface, every operation
// non-throwing.  The positive fixture for every noexcept probe.
//
//   Its members are declared and never defined.
struct DNothrowing
{
    /**
     * @brief Default-constructs, noexcept.
     */
    DNothrowing() D_NOEXCEPT;

    /**
     * @brief Copies, noexcept.
     *
     * @param[in] _other  the source.
     */
    DNothrowing(
        const DNothrowing& _other
    ) D_NOEXCEPT;

    /**
     * @brief Moves, noexcept.
     *
     * @param[in,out] _other  the source.
     */
    DNothrowing(
        DNothrowing&& _other
    ) D_NOEXCEPT;

    /**
     * @brief Copy-assigns, noexcept.
     *
     * @param[in] _other  the source.
     * @return this.
     */
    DNothrowing& operator=(
        const DNothrowing& _other
    ) D_NOEXCEPT;

    /**
     * @brief Move-assigns, noexcept.
     *
     * @param[in,out] _other  the source.
     * @return this.
     */
    DNothrowing& operator=(
        DNothrowing&& _other
    ) D_NOEXCEPT;

    /**
     * @brief Destroys, noexcept.
     */
    ~DNothrowing() D_NOEXCEPT;
};

// DLiteral
//   struct: a literal type with a constexpr constructor.  The positive
// fixture for D_TEST_CONSTEXPR_PROBE.
struct DLiteral
{
    /**
     * @brief Makes one, in a constant expression.
     *
     * @param[in] _value  its value.
     */
    D_CONSTEXPR
    DLiteral(
        int _value
    ) D_NOEXCEPT
        : value(_value)
    {}

    int value;  // its value
};

// DNonliteral
//   struct: not a literal type - its constructor and destructor are not
// constexpr - so no expression that builds one is ever a constant expression.
// The negative fixture for D_TEST_CONSTEXPR_PROBE.
struct DNonliteral
{
    /**
     * @brief Makes one, never in a constant expression; never defined.
     */
    DNonliteral();

    /**
     * @brief Destroys one, not constexpr; never defined.
     */
    ~DNonliteral();
};

// DPlainEnum
//   enum: an unscoped enumeration - converts to its underlying type, so it
// slips through integral-shaped probes that were meant to reject it.
enum DPlainEnum
{
    plain_enum_zero = 0
};

// DScopedEnum
//   enum: a scoped enumeration - no implicit conversion, so it slips through
// nothing.
enum class DScopedEnum
{
    zero = 0
};

NS_END  // fixtures

// 6.2    Other types
//------------------------------------------------------------------------------
//   the types that are not classes, named as aliases so a pack can spell them
// without a suite having to remember which of `int[]`, `int(&)(int)` and
// `int DLiteral::*` needs parentheses. Each keeps the `*_type` name the
// standard's protocols use.
NS_FIXTURES

// void_type
//   type: `void` - has no members, no size, and no value.
using void_type = void;

// const_void_type
//   type: `const void` - the qualified form, which a cv-ref matrix will
// produce whether or not a suite asked for it.
using const_void_type = const void;

// function_type
//   type: a function type.  Not an object type: it cannot be cv-qualified, it
// cannot be a member, and `declval<Type>()` on it is a reference.
using function_type = int(int);

// function_ptr_type
//   type: a pointer to function.
using function_ptr_type = int (*)(int);

// function_ref_type
//   type: a reference to function.
using function_ref_type = int (&)(int);

// array_type
//   type: a bounded array.
using array_type = int[3];

// unbounded_array_type
//   type: an unbounded array - an incomplete object type.
using unbounded_array_type = int[];

// lvalue_ref_type
//   type: an lvalue reference.  References have no members of their own; a
// trait that forgets to strip one answers about the reference, not the type.
using lvalue_ref_type = int&;

// rvalue_ref_type
//   type: an rvalue reference.
using rvalue_ref_type = int&&;

// member_object_ptr_type
//   type: a pointer to data member.
using member_object_ptr_type = int DLiteral::*;

// member_fn_ptr_type
//   type: a pointer to member function.
using member_fn_ptr_type = void (DThrowing::*)();

// nullptr_type
//   type: std::nullptr_t - converts to every pointer and models nothing.
using nullptr_type = std::nullptr_t;

NS_END  // fixtures

// 6.3    The hostile lists
//------------------------------------------------------------------------------
// D_TEST_HOSTILE_CLASS_TYPES
//   macro: the comma-separated list of every CLASS-type fixture, ready to
// drop straight into a pack position.  Spelled as a macro rather than a type
// list because that is what the quantifiers in section 3 take, and because
// a pack cannot be handed around any other way at this floor.
//
// Usage:
//   holds_for_none<is_test_kind_set, D_TEST_HOSTILE_CLASS_TYPES>::value
#define D_TEST_HOSTILE_CLASS_TYPES                                            \
    ::djinterp::test::fixtures::DEmpty,                                       \
    ::djinterp::test::fixtures::DIncomplete,                                  \
    ::djinterp::test::fixtures::DAbstract,                                    \
    ::djinterp::test::fixtures::DFinalType,                                   \
    ::djinterp::test::fixtures::DPrivateMembers,                              \
    ::djinterp::test::fixtures::DAmbiguousMembers,                            \
    ::djinterp::test::fixtures::DGreedy,                                      \
    ::djinterp::test::fixtures::DEvil,                                        \
    ::djinterp::test::fixtures::DThrowing,                                    \
    ::djinterp::test::fixtures::DNothrowing,                                  \
    ::djinterp::test::fixtures::DLiteral,                                     \
    ::djinterp::test::fixtures::DNonliteral,                                  \
    ::djinterp::test::fixtures::DPlainEnum,                                   \
    ::djinterp::test::fixtures::DScopedEnum

// D_TEST_HOSTILE_NONCLASS_TYPES
//   macro: the comma-separated list of every NON-class fixture.  Kept apart
// from the class list because a trait may legitimately be documented for
// object types only; such a trait must still SURVIVE this list (answer false),
// which is what a run through holds_for_none proves.
#define D_TEST_HOSTILE_NONCLASS_TYPES                                         \
    ::djinterp::test::fixtures::void_type,                                    \
    ::djinterp::test::fixtures::const_void_type,                              \
    ::djinterp::test::fixtures::function_type,                                \
    ::djinterp::test::fixtures::function_ptr_type,                            \
    ::djinterp::test::fixtures::function_ref_type,                            \
    ::djinterp::test::fixtures::array_type,                                   \
    ::djinterp::test::fixtures::unbounded_array_type,                         \
    ::djinterp::test::fixtures::lvalue_ref_type,                              \
    ::djinterp::test::fixtures::rvalue_ref_type,                              \
    ::djinterp::test::fixtures::member_object_ptr_type,                       \
    ::djinterp::test::fixtures::member_fn_ptr_type,                           \
    ::djinterp::test::fixtures::nullptr_type

// D_TEST_HOSTILE_TYPES
//   macro: both lists - the full zoo.  `holds_for_none<is_foo,
// D_TEST_HOSTILE_TYPES>::value` is the one-line statement that `is_foo`
// rejects everything it does not recognize AND compiles for everything it
// cannot classify; the second half of that is enforced by the build, since
// count_holds instantiates every cell.
#define D_TEST_HOSTILE_TYPES                                                  \
    D_TEST_HOSTILE_CLASS_TYPES,                                               \
    D_TEST_HOSTILE_NONCLASS_TYPES

// D_TEST_HOSTILE_CLASS_TYPES_COMPLETE
//   macro: the class list MINUS the incomplete fixture.
//
//   Some traits legitimately require a complete type, and cannot be run
// against `DIncomplete` at all - not "report false", but "fail the build".  The
// std library mandates completeness for most of the <type_traits> property
// traits (is_trivially_destructible and friends), so any probe that routes
// through one inherits the requirement: a trait built on is_literal_type, or
// on std::is_trivially_default_constructible, hard-errors on an incomplete
// type no matter how carefully its own detection expression is written.
//
//   Where that requirement is INTENDED, run the battery over these lists and
// state the requirement as a finding.  Where it is not, the trait has a
// SFINAE-friendliness bug and D_TEST_HOSTILE_CLASS_TYPES is the list that
// finds it - by failing to compile.
#define D_TEST_HOSTILE_CLASS_TYPES_COMPLETE                                   \
    ::djinterp::test::fixtures::DEmpty,                                       \
    ::djinterp::test::fixtures::DAbstract,                                    \
    ::djinterp::test::fixtures::DFinalType,                                   \
    ::djinterp::test::fixtures::DPrivateMembers,                              \
    ::djinterp::test::fixtures::DAmbiguousMembers,                            \
    ::djinterp::test::fixtures::DGreedy,                                      \
    ::djinterp::test::fixtures::DEvil,                                        \
    ::djinterp::test::fixtures::DThrowing,                                    \
    ::djinterp::test::fixtures::DNothrowing,                                  \
    ::djinterp::test::fixtures::DLiteral,                                     \
    ::djinterp::test::fixtures::DNonliteral,                                  \
    ::djinterp::test::fixtures::DPlainEnum,                                   \
    ::djinterp::test::fixtures::DScopedEnum

// D_TEST_HOSTILE_TYPES_COMPLETE
//   macro: the full zoo minus the incomplete fixture - every adversarial shape
// a completeness-requiring trait can still be held to.
#define D_TEST_HOSTILE_TYPES_COMPLETE                                         \
    D_TEST_HOSTILE_CLASS_TYPES_COMPLETE,                                      \
    D_TEST_HOSTILE_NONCLASS_TYPES


//==============================================================================
// 7.  PINS IN THE BUILD
//==============================================================================

D_ENV_PP_VARIADIC_QUIET_BEGIN

// 7.1    D_TEST_STATIC
//------------------------------------------------------------------------------
// D_TEST_STATIC
//   macro: pins a compile-time fact, failing the BUILD rather than the report.
// The stringized condition becomes the diagnostic, so the failure names
// itself.
//
//   Use it sparingly and deliberately.  The framework's default is the
// opposite: hand the constant expression to the suite's own check macro, let
// the run record it, and get a red line in the console and the PDF.  A
// D_TEST_STATIC that fires produces no report at all - which is the right
// trade only for invariants whose regression should stop the line, e.g. that
// a probe stayed SFINAE-friendly, or that a trait is still a bool trait at
// all (everything downstream of that is meaningless if it is not).
//
// Usage:
//   D_TEST_STATIC(is_bool_trait<is_test_kind_set<int>>::value);
#define D_TEST_STATIC(...)                                                    \
    static_assert((__VA_ARGS__), "djinterp test: " #__VA_ARGS__)
D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 8.  THE CONCEPT LAYER
//==============================================================================
//   from C++20. The framework layers a concept face over almost every trait and
// states, in header after header, that "the two agree by construction". They
// agree by construction only for as long as the concept keeps forwarding to the
// trait; the day someone tightens one and not the other, the trait-constrained
// overload and the concept-constrained overload begin to disagree about the
// same type, and nothing in the build says so. The two checks below are the
// ones that say so.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

D_ENV_PP_VARIADIC_QUIET_BEGIN

// 8.1    D_TEST_TRAIT_CONCEPT_AGREE
//------------------------------------------------------------------------------
// D_TEST_TRAIT_CONCEPT_AGREE
//   macro: constant expression, true iff TRAIT<...>::value and CONCEPT<...>
// give the same answer for the same arguments.  Both are pasted through
// unchanged, so either may be qualified.
//
// Usage:
//   D_TEST_TRAIT_CONCEPT_AGREE(is_test_evaluable, test_evaluable, DBasicTest)
#define D_TEST_TRAIT_CONCEPT_AGREE(TRAIT, CONCEPT, ...)                       \
    ( (TRAIT<__VA_ARGS__>::value) == (CONCEPT<__VA_ARGS__>) )
D_ENV_PP_VARIADIC_QUIET_END

// 8.2    D_TEST_DECLARE_SUBSUMES
//------------------------------------------------------------------------------
// D_TEST_DECLARE_SUBSUMES
//   macro: emits `TRAIT_NAME<Type>` - a trait true iff `Type` satisfies BOTH
// concepts and CONCEPT_MORE genuinely SUBSUMES CONCEPT_LESS, i.e. the more
// constrained overload wins.
//
//   Subsumption is not implication, and a refinement ladder that only implies
// is a latent ambiguity: `is_buildable_test_container` implying
// `is_test_object_container` says the set of buildable containers is a subset,
// which is all a trait can say.  Subsumption says the OVERLOAD RESOLVER knows
// it - and it only knows it if the stronger concept is written in terms of the
// weaker one rather than restating its requirements.  A ladder built by
// copy-pasting requirements satisfies every implication test and then makes
// every pair of overloads constrained on it ambiguous.
//
//   The mechanism: two overloads of a ranked constexpr function, one
// constrained on each concept.  If MORE subsumes LESS, the MORE overload is
// more constrained and wins outright (rank 2).  If neither subsumes, the call
// is AMBIGUOUS - which would be a hard error at any ordinary call site, so the
// call is made inside a detection probe, where ambiguity is a substitution
// failure and reads back as false.
//
//   Opens an `internal` namespace for its helpers, so it must be invoked at
// namespace scope inside djinterp (as trait_detect.hpp's
// D_TYPE_TRAIT_MEMBER_TYPE_OR must).  Names are derived from TRAIT_NAME, so
// each invocation needs a distinct one.
//
// Usage:
//   D_TEST_DECLARE_SUBSUMES(buildable_subsumes_object,
//                           is_buildable_test_container_c,
//                           is_test_object_container_c)
//   ...
//   buildable_subsumes_object<my_container>::value
#define D_TEST_DECLARE_SUBSUMES(TRAIT_NAME, CONCEPT_MORE, CONCEPT_LESS)       \
    NS_INTERNAL                                                               \
                                                                              \
        /* TRAIT_NAME##_rank                                              */  \
        /*   function: the less-constrained overload (rank 1).            */  \
        template<typename Type>                                               \
            requires CONCEPT_LESS<Type>                                       \
        D_CONSTEXPR                                                           \
        int                                                                   \
        TRAIT_NAME##_rank()                                                   \
        {                                                                     \
            return 1;                                                         \
        }                                                                     \
                                                                              \
        /* TRAIT_NAME##_rank                                              */  \
        /*   function: the more-constrained overload (rank 2).  Chosen    */  \
        /* over the above only if CONCEPT_MORE subsumes CONCEPT_LESS.     */  \
        template<typename Type>                                               \
            requires CONCEPT_MORE<Type>                                       \
        D_CONSTEXPR                                                           \
        int                                                                   \
        TRAIT_NAME##_rank()                                                   \
        {                                                                     \
            return 2;                                                         \
        }                                                                     \
                                                                              \
        /* TRAIT_NAME##_probe                                             */  \
        /*   trait: the ranked call, in a detection context - an          */  \
        /* ambiguous overload set is a substitution failure here, not a   */  \
        /* diagnostic.                                                    */  \
        template<typename Type>                                               \
        using TRAIT_NAME##_probe =                                            \
            std::integral_constant<int, TRAIT_NAME##_rank<Type>()>;           \
                                                                              \
    NS_END  /* internal */                                                    \
                                                                              \
    /* TRAIT_NAME                                                         */  \
    /*   trait: true iff Type satisfies both concepts and the more       */   \
    /* constrained one wins the overload.                                 */  \
    template<typename Type>                                                   \
    struct TRAIT_NAME                                                         \
        : ::djinterp::bool_constant<                                          \
            ( CONCEPT_LESS<Type>  &&                                          \
              CONCEPT_MORE<Type>  &&                                          \
              (::djinterp::detected_or_t<                                     \
                   std::integral_constant<int, 0>,                            \
                   internal::TRAIT_NAME##_probe,                              \
                   Type>::value == 2) )>                                      \
    {};

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TEST_TRAITS_HPP
