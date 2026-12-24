/*******************************************************************************
* djinterp [functional]                                        contravariant.hpp
*
* Contravariant functors: adapting a consumer of A to one of B.
*   A contravariant functor is a type constructor F<T> that consumes values of
* type T rather than producing them, together with one operation that runs a
* plain function *before* the context instead of after:
*     contramap : (B -> A) -> F<A> -> F<B>
*   Where a (covariant) Functor's map post-composes - given F<A> and A -> B it
* yields F<B> - a Contravariant pre-composes: given a consumer of A and a way to
* turn a B into an A, it yields a consumer of B. Predicates, comparators,
* serializers, and "sinks" are the canonical instances: a predicate on A becomes
* a predicate on B by mapping each B to an A first; an A -> string writer
* becomes a B -> string writer by converting B to A up front. This header gives
* that shared shape one name so generic code can pre-adapt any of them with a
* single call, contramap.
*   As with functor / applicative / monad, C++ has no native type classes, so a
* contravariant functor is recognized by specializing contravariant_traits<F>
* with the contramap operation (and the inner value_type). There is no monad
* bridge: contravariance is not derivable from a covariant construction, so
* every instance is registered explicitly, exactly as comonad_traits is.
*   The laws. A lawful instance satisfies
*     contramap(id)                 == id
*     contramap(g) . contramap(f)   == contramap(f . g)
*   - identity is preserved, and composition is preserved *with the arrows
* reversed* (the defining inversion of a contravariant functor). The structural
* traits and the C++20 Contravariant concept in section 2 let generic code
* constrain and introspect without first naming a concrete instance.
*
* HOW TO USE
* ----------
*   Include it and pre-adapt with contramap(f, fa); a type joins by specializing
* contravariant_traits.
*     // a serializer is contravariant: A -> string
*     to_string_of<long> show_long = ...;   // knows how to show a long
*     auto show_size = contramap(
*         [](const std::string& s){ return (long)s.size(); },  // string -> long
*         show_long);                       // to_string_of<std::string>
*     std::string s = show_size.run("hello");             // "5"
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty. Its concepts
* need C++20.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/functional/contravariant.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.01
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTRAVARIANT PROTOCOL
    ----------------------
2.  PREDICATE SFINAE STRUCTURAL TRAITS
    ----------------------------------
3.  GENERIC CONTRAVARIANT OPERATIONS
    --------------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_CONTRAVARIANT_HPP
#define DJINTERP_FUNCTIONAL_CONTRAVARIANT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::decay, std::false_type, std::true_type
#include <utility>      // std::forward
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // void_t


NS_DJINTERP


//==============================================================================
// 1.  CONTRAVARIANT PROTOCOL
//==============================================================================

// contravariant_traits
//   trait: primary template, undefined by default.  Each concrete
// contravariant functor specializes contravariant_traits<F> (the single-
// argument form; the second parameter is a SFINAE hook mirroring the other
// protocol traits) to expose:
//
//     - value_type      : the inner (consumed) type A of F<A>
//     - contramap(g, fa) : static F<B> contramap(g, F<A>) where g : B -> A
//     - is_specialized  = true_type (marker)
//
//   rebind<U> (= F<U>) is supplied as well by instances for which it is well
// defined.  contramap is the whole obligation.  The primary is left undefined
// so a use on a non-contravariant type produces a clean resolution error.
// forward declarations
template<typename Contravariant,
         typename Enable = void>
struct contravariant_traits;

NS_INTERNAL

    // is_contravariant_helper
    //   helper: SFINAE detector for whether contravariant_traits<T> is
    // specialized.  Looks for the is_specialized marker every specialization
    // provides.
    template<typename Type>
    struct is_contravariant_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename contravariant_traits<T>::is_specialized{},
                std::true_type{});

        template<typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        using type = decltype(m_test<Type>(0));
    };

NS_END  // internal

// is_contravariant
//   trait: true if Type has a specialization of contravariant_traits (after
// cv-ref stripping).  Used to SFINAE-constrain generic contravariant ops.
template<typename Type>
struct is_contravariant
    : internal::is_contravariant_helper<
          typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_contravariant_v
//   value: convenience alias for is_contravariant<Type>::value.
template<typename Type>
static constexpr bool is_contravariant_v = is_contravariant<Type>::value;
#endif


//==============================================================================
// 2.  PREDICATE SFINAE STRUCTURAL TRAITS
//==============================================================================
//   Self-contained detection vocabulary for the contravariant protocol,
// mirroring functor.hpp's section 2.  is_contravariant (above) answers "does a
// contravariant_traits specialization exist?"; the trait here answers "what is
// the inner consumed type?".  Internal helpers carry a unique contravariant_
// prefix so the umbrella build never collides them with like-named helpers in
// the sibling protocol headers.

NS_INTERNAL

    // DContravariantValueTypeHelper
    //   helper: SFINAE extractor for contravariant_traits<F>::value_type
    // (primary: no `type`, soft failure).
    template<typename AlwaysVoid,
             typename Contravariant>
    struct DContravariantValueTypeHelper
    {};

    // DContravariantValueTypeHelper (well-formed specialization)
    template<typename Contravariant>
    struct DContravariantValueTypeHelper<
        void_t<typename contravariant_traits<Contravariant>::value_type>,
        Contravariant>
    {
        using type = typename contravariant_traits<Contravariant>::value_type;
    };

NS_END  // internal

// contravariant_value_type
//   trait: the inner consumed type A of a contravariant F, i.e.
// contravariant_traits<F>::value_type.  SFINAE-friendly: has a `::type` only
// when F is a specialized contravariant functor.
template<typename Contravariant>
struct contravariant_value_type
{
    using type = typename internal::DContravariantValueTypeHelper<
        void, typename std::decay<Contravariant>::type>::type;
};

// contravariant_value_type_t
//   type: convenience alias for contravariant_value_type<F>::type.
template<typename Contravariant>
using contravariant_value_type_t =
    typename contravariant_value_type<Contravariant>::type;


//==============================================================================
// 3.  GENERIC CONTRAVARIANT OPERATIONS
//==============================================================================

// contramap
//   function: the contravariant map.  Pre-composes _g : B -> A onto the
// consumer _fa : F<A>, yielding F<B> - the same context now consuming B by
// first turning each B into an A.  The exact result type is whatever the
// instance's contramap produces (F<B> for a concrete context), so it is
// deduced rather than named.  Dispatched to contravariant_traits<F>::contramap
// keyed on the context argument.
//
//   Argument order follows the standard `contramap :: (b -> a) -> f a -> f b`:
// the adapting function first, the context second.
template<typename Function,
         typename Contravariant>
D_NODISCARD D_CONSTEXPR
auto
contramap(
    Function&&      _g,
    Contravariant&& _fa
)
-> decltype(
    contravariant_traits< typename std::decay<Contravariant>::type>::contramap(
        std::forward<Function>(_g),
        std::forward<Contravariant>(_fa)))
{
    return contravariant_traits<
        typename std::decay<Contravariant>::type>::contramap(
            std::forward<Function>(_g),
            std::forward<Contravariant>(_fa));
}

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Contravariant
    //   concept: satisfied when Type is a specialized contravariant functor.
    // The PascalCase typeclass face, alongside Functor / Applicative.
    template<typename Type>
    concept Contravariant = is_contravariant<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_CONTRAVARIANT_HPP
