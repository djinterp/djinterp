/*******************************************************************************
* djinterp [functional]                                              functor.hpp
*
* Functors: mapping a function over a context, with functor_map.
*   A functor here is a type constructor F<T> - a context holding values of type
* T - together with one operation, map : (T -> U) -> F<T> -> F<U>, that applies
* a plain function to the contained value(s) without disturbing the surrounding
* context. DMaybe<T>, DResult<T, E>, lazy views, and producers are all functors;
* this header gives that shared shape a single name so generic code can map over
* any of them with one call, functor_map.
*   Because C++ has no native type classes, a functor is recognized by
* specializing functor_traits<F> with the map operation (and the inner
* value_type). A concrete context that already exposes a .map() supplies a
* one-line specialization; a context whose mapped type depends on the mapping
* function (a view, a producer) specializes the same protocol and lets the
* return type follow from the call. Specializations live in the concrete type's
* own header, exactly as the monad_traits specializations do.
*   Every monad is a functor. Rather than make each monad re-state that, this
* header carries a single blanket specialization (keyed on is_monad) that
* derives map from monad_map - so maybe, result, and any future monad are
* functors automatically, with no per-type wiring. functor.hpp therefore
* references monad.hpp for that bridge; the two are sibling protocol headers in
* the monadic layer.
*   The structural traits and the C++20 Functor concept in section 2 describe
* the protocol vocabulary - functor-ness, the inner value type, and whether a
* given (functor, function) pair is mappable - so generic code can constrain and
* introspect without first naming a concrete functor.
*
* HOW TO USE
* ----------
*   Include it and map with functor_map(fa, f); every monad is a functor
* already, and other types specialize functor_traits.
*     DMaybe<int> m = just(21);
*     auto n = functor_map(m, [](int v) { return v * 2; });  // just(42)
*
*     // generic over ANY functor: maybe, result, view, producer, ...
*     template<typename F, typename Fn>
*     auto bump(F&& _fa, Fn _fn)
*         -> decltype(functor_map(std::forward<F>(_fa), _fn))
*     {
*         return functor_map(std::forward<F>(_fa), _fn);
*     }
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
* path:      /inc/djinterp/cpp/functional/functor.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.10
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FUNCTOR PROTOCOL
    ----------------
2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
    ---------------------------------------------
3.  GENERIC FUNCTOR OPERATIONS
    --------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_FUNCTOR_HPP
#define DJINTERP_FUNCTIONAL_FUNCTOR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::decay, std::true_type, std::false_type
#include <utility>      // std::forward, std::declval
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // void_t
#include "./monad.hpp"               // monad_map, is_monad, monad_rebind


NS_DJINTERP


//==============================================================================
// 1.  FUNCTOR PROTOCOL
//==============================================================================

// functor_traits
//   trait: primary template, undefined by default. Each concrete
// functor specializes functor_traits<F> (the single-argument form;
// the second parameter is a SFINAE hook used only by the blanket
// monad specialization below) to expose:
//
//     - value_type     : the inner type T of F<T>
//     - map(fa, f)      : static F<U> map(F<T>, f) where f : T -> U
//     - is_specialized  = true_type (marker)
//
//   rebind<U> (= F<U>) is supplied as well by contexts for which it is
// well-defined (maybe, result); it is intentionally NOT part of the core
// protocol, because a context whose mapped type depends on the mapping
// function - a view, a producer - has no single F<U> to name. For those,
// map's return type follows from the call alone. The primary is left
// undefined so a use on a non-functor produces a clean resolution error.
// forward declarations
template<typename Functor,
         typename Enable = void>
struct functor_traits;

// functor_traits<Functor> (monad bridge)
//   specialization: every monad is a functor. Keyed on is_monad, this
// derives the functor operation from the monad's own bind+unit (monad_map),
// so maybe, result, and any future monad participate as functors with no
// per-type specialization. A view / producer is not a monad, so its explicit
// specialization (in its own header) never overlaps this one.
template<typename Functor>
struct functor_traits<
    Functor,
    typename std::enable_if<is_monad<Functor>::value>::type>
{
    using is_specialized = std::true_type;
    using value_type     = typename monad_value_type<Functor>::type;

    template<typename To>
    using rebind = typename monad_rebind<Functor, To>::type;

    // map
    //   functorial map via the monad protocol (monad_map = bind+unit).
    // D_CONSTEXPR follows monad_map: it folds at compile time under C++20
    // over a monad whose value is a carrier leaf, and runs at runtime on
    // the C++17 floor where maybe / result are not literal types.
    template<typename Function>
    static D_CONSTEXPR
    auto map(
        const Functor& _fa,
        Function       _function
    ) -> decltype(::djinterp::monad_map(_fa, _function))
    {
        return ::djinterp::monad_map(_fa, _function);
    }
};

NS_INTERNAL

    // is_functor_helper
    //   helper: SFINAE detector for whether functor_traits<T> is
    // specialized. Looks for the is_specialized marker that every
    // specialization (including the monad bridge) provides.
    template<typename Type>
    struct is_functor_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename functor_traits<T>::is_specialized{},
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

// is_functor
//   trait: true if Type has a specialization of functor_traits (after
// cv-ref stripping). Used to SFINAE-constrain generic functor operations.
template<typename Type>
struct is_functor
    : internal::is_functor_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_functor_v
//   value: convenience alias for is_functor<Type>::value.
template<typename Type>
static constexpr bool is_functor_v = is_functor<Type>::value;
#endif


//==============================================================================
// 2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
//==============================================================================
//   Self-contained detection vocabulary for the functor protocol, built on
// the core ::void_t SFINAE sink declared in djinterp.hpp. is_functor (above,
// kept where the protocol is introduced) answers "does a functor_traits
// specialization exist?"; the traits here answer the finer-grained questions
// generic code depends on: what is the inner value type, and is a given
// (functor, function) pair mappable. Each predicate reduces to a `static
// constexpr bool value` (or a `::type` for the type-yielding trait). The
// C++20 concepts close the section. Internal helpers carry a unique functor_
// prefix so the umbrella build never collides them with the like-named
// helpers in monad.hpp.

NS_INTERNAL

    // DFunctorValueTypeHelper
    //   helper: SFINAE extractor for functor_traits<F>::value_type
    // (primary: no `type`, soft failure).
    template<typename AlwaysVoid,
             typename Functor>
    struct DFunctorValueTypeHelper
    {};

    // DFunctorValueTypeHelper (well-formed specialization)
    //   helper: yields functor_traits<F>::value_type when present.
    template<typename Functor>
    struct DFunctorValueTypeHelper<
        void_t<typename functor_traits<Functor>::value_type>,
        Functor>
    {
        using type = typename functor_traits<Functor>::value_type;
    };

    // is_fmappable_helper
    //   helper: detection sink for a well-formed functor_map(F, Fn)
    // (primary: false). The well-formed specialization is defined after
    // functor_map below.
    template<typename AlwaysVoid,
             typename Functor,
             typename Function>
    struct is_fmappable_helper : std::false_type
    {};

NS_END  // internal

// functor_value_type
//   trait: the inner value type T of a functor F, i.e.
// functor_traits<F>::value_type. SFINAE-friendly: has a `::type` only
// when F is a specialized functor.
template<typename Functor>
struct functor_value_type
{
    using type = typename internal::DFunctorValueTypeHelper<
        void, typename std::decay<Functor>::type>::type;
};

// functor_value_type_t
//   type: convenience alias for functor_value_type<F>::type.
template<typename Functor>
using functor_value_type_t = typename functor_value_type<Functor>::type;


//==============================================================================
// 3.  GENERIC FUNCTOR OPERATIONS
//==============================================================================
//   DUAL DOMAIN. functor_map is D_CONSTEXPR and delegates to
// functor_traits<F>::map. For a monad context it folds exactly where monad_map
// does (compile time under C++20 over a carrier-holding maybe / result, runtime
// on the C++17 floor). For a view / producer context, the map is the lazy
// transform that module already provides, so functor_map simply names that one
// transformation uniformly across every functor.

// functor_map
//   function: functorial map (fmap). Applies _function : T -> U to the
// value(s) inside the functor, yielding the same context over U. The exact
// result type is whatever the instance's map produces - F<U> for a concrete
// context (DMaybe<U>, DResult<U, E>), or the instance's transformed view /
// producer otherwise - so it is deduced rather than named.
template<typename Functor,
         typename Function>
D_NODISCARD D_CONSTEXPR
auto
functor_map(
    Functor&&  _fa,
    Function&& _function
)
-> decltype(
    functor_traits<typename std::decay<Functor>::type>::map(
        std::forward<Functor>(_fa),
        std::forward<Function>(_function)))
{
    return functor_traits<typename std::decay<Functor>::type>::map(
        std::forward<Functor>(_fa),
        std::forward<Function>(_function));
}

NS_INTERNAL

    // is_fmappable_helper (well-formed specialization)
    //   helper: true when functor_map(F, Fn) is a valid expression.
    template<typename Functor,
             typename Function>
    struct is_fmappable_helper<
        void_t<decltype(::djinterp::functor_map(
            std::declval<Functor>(), std::declval<Function>()))>,
        Functor,
        Function> : std::true_type
    {};

NS_END  // internal

// is_fmappable
//   trait: true when functor_map(declval<F>(), declval<Fn>()) is a
// well-formed expression.
template<typename Functor,
         typename Function>
struct is_fmappable
    : internal::is_fmappable_helper<void, Functor, Function>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    // is_fmappable_v
    //   value: convenience alias for is_fmappable<...>::value.
    template<typename Functor,
             typename Function>
    constexpr bool is_fmappable_v = is_fmappable<Functor, Function>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Functor
    //   concept: satisfied when Type is a specialized functor. The
    // PascalCase typeclass face, alongside Callable / Predicate.
    template<typename Type>
    concept Functor = is_functor<Type>::value;

    // fmappable_with
    //   concept: satisfied when functor_map(Functor, Function) is
    // well-formed (mirrors monad's mappable_with).
    template<typename Functor,
             typename Function>
    concept fmappable_with = is_fmappable<Functor, Function>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_FUNCTOR_HPP
