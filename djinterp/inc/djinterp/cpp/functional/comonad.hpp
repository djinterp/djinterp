/*******************************************************************************
* djinterp [functional]                                              comonad.hpp
*
* Comonads: extract a focus, and extend a step across the context.
*   Where a monad lets you put a value into a context (unit) and sequence
* context-producing steps (bind), a comonad lets you take a value *out* of a
* context (extract) and extend a context-consuming step across the whole
* structure (extend). A comonad is a context W<A> from which a focus value can
* always be read - so, unlike maybe or result, it is never empty. The three
* operations mirror the monad's three with the arrows reversed:
*     monad:    unit   : A -> M<A>        bind   : M<A> -> (A -> M<B>) -> M<B>
*     comonad:  extract: W<A> -> A        extend : W<A> -> (W<A> -> B) -> W<B>
*               (and duplicate : W<A> -> W<W<A>>, the dual of join)
*   Because C++ has no native type classes, a comonad is recognized by
* specializing comonad_traits<W> with extract and extend. duplicate is derived
* once, generically, as extend with the identity function.
*   The instances here are the Env (co-reader) comonad over the two standard
* pair types: std::pair<E, A> and DKvPair<K, V>. The focus is the second
* component (the value); the first (the environment / key) rides along
* untouched. extract reads the focus; extend recomputes the focus from the whole
* pair, keeping the environment. These reuse existing types - no empty case to
* worry about, since a pair always has a focus.
*
* HOW TO USE
* ----------
*   Include it and use extract(w), extend(w, f) and duplicate(w); the Env
* comonad over std::pair and DKvPair ships here, and other types specialize
* comonad_traits.
*     using namespace djinterp;
*     std::pair<std::string, int> w("ctx", 10);
*     int a = extract(w);                              // 10
*     // extend: recompute the focus from the whole context
*     auto w2 = extend(w, [](const std::pair<std::string,int>& c){
*                            return c.second * 2;       // sees env + focus
*                        });                            // ("ctx", 20)
*     auto ww = duplicate(w);                           // ("ctx", ("ctx", 10))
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
* path:      /inc/djinterp/cpp/functional/comonad.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.12
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COMONAD PROTOCOL
    ----------------
2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
    ---------------------------------------------
3.  GENERIC COMONAD OPERATIONS
    --------------------------
4.  INSTANCES  (the Env comonad)
    ----------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_COMONAD_HPP
#define DJINTERP_FUNCTIONAL_COMONAD_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::decay, std::true_type, std::false_type
#include <utility>      // std::declval, std::forward, std::pair, std::make_pair
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // void_t
#include "../meta/kv_pair.hpp"       // DKvPair


NS_DJINTERP


//==============================================================================
// 1.  COMONAD PROTOCOL
//==============================================================================

// comonad_traits
//   trait: primary template, undefined by default. Each concrete comonad
// specializes comonad_traits<W> to expose:
//
//     - value_type      : the focus type A of W<A>
//     - extract(w)       : static - read the focus, W<A> -> A
//     - extend(w, f)      : static - W<B> from W<A> and f : W<A> -> B
//                         (the co-bind: f sees the whole context)
//     - is_specialized   = true_type (marker)
//
//   extract and extend are the obligations; duplicate is derived. The second
// template parameter is a SFINAE hook used by the family instances that key on
// a structural trait. The primary is left undefined so a use on a non-comonad
// produces a clean resolution error.
// forward declarations
template<typename Comonad,
         typename Enable = void>
struct comonad_traits;

NS_INTERNAL

    // is_comonad_helper
    //   helper: SFINAE detector for whether comonad_traits<T> is specialized.
    // Looks for the is_specialized marker that every specialization provides.
    template<typename Type>
    struct is_comonad_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename comonad_traits<T>::is_specialized{},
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

// is_comonad
//   trait: true if Type has a specialization of comonad_traits (after cv-ref
// stripping). Used to SFINAE-constrain generic operations.
template<typename Type>
struct is_comonad
    : internal::is_comonad_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_comonad_v
//   value: convenience alias for is_comonad<Type>::value.
template<typename Type>
static constexpr bool is_comonad_v = is_comonad<Type>::value;
#endif


//==============================================================================
// 2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
//==============================================================================
//   The focus type of a comonad, the identity helper that derives duplicate,
// and the C++20 concept. Internal helpers carry a unique comonad_ prefix to
// keep the umbrella build collision-free.

NS_INTERNAL

    // DComonadValueTypeHelper
    //   helper: SFINAE extractor for comonad_traits<W>::value_type.
    template<typename AlwaysVoid,
             typename Comonad>
    struct DComonadValueTypeHelper
    {};

    template<typename Comonad>
    struct DComonadValueTypeHelper<
        void_t<typename comonad_traits<Comonad>::value_type>,
        Comonad>
    {
        using type = typename comonad_traits<Comonad>::value_type;
    };

    // DComonadIdentityHelper
    //   helper: identity, used to derive duplicate from extend (extend with
    // identity duplicates the context). A named functor (not a lambda) so it
    // can appear in trailing return types on every floor. Takes the comonad by
    // value and returns it, so extend sees f : W<A> -> W<A>.
    struct DComonadIdentityHelper
    {
        template<typename X>
        D_CONSTEXPR
        X operator()(
            X _x
        ) const
        {
            return _x;
        }
    };

NS_END  // internal

// comonad_value_type
//   trait: the focus type A of a comonad W. SFINAE-friendly.
template<typename Comonad>
struct comonad_value_type
{
    using type = typename internal::DComonadValueTypeHelper<
        void, typename std::decay<Comonad>::type>::type;
};

// comonad_value_type_t
//   type: convenience alias for comonad_value_type<W>::type.
template<typename Comonad>
using comonad_value_type_t = typename comonad_value_type<Comonad>::type;

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Comonad
    //   concept: satisfied when Type is a specialized comonad. The PascalCase
    // typeclass face, alongside Functor / Monad / Foldable.
    template<typename Type>
    concept Comonad = is_comonad<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 3.  GENERIC COMONAD OPERATIONS
//==============================================================================
//   extract delegates to comonad_traits<W>::extract; extend to ::extend;
// duplicate is extend with identity. All are D_CONSTEXPR and fold at compile
// time wherever the instance's operations do.

// extract
//   function: reads the focus value out of a comonad, W<A> -> A. The dual of
// the monad's unit.
template<typename Comonad>
D_NODISCARD D_CONSTEXPR
auto
extract(
    Comonad&& _w
)
-> decltype(
    comonad_traits<typename std::decay<Comonad>::type>::extract(
        std::forward<Comonad>(_w)))
{
    return comonad_traits<typename std::decay<Comonad>::type>::extract(
        std::forward<Comonad>(_w));
}

// extend
//   function: the co-bind. Applies f : W<A> -> B to the whole comonad and to
// every sub-context, producing W<B>. The dual of the monad's bind.
template<typename Comonad,
         typename Function>
D_NODISCARD D_CONSTEXPR
auto
extend(
    Comonad&& _w,
    Function  _function
)
-> decltype(
    comonad_traits<typename std::decay<Comonad>::type>::extend(
        std::forward<Comonad>(_w),
        _function))
{
    return comonad_traits<typename std::decay<Comonad>::type>::extend(
        std::forward<Comonad>(_w),
        _function);
}

// duplicate
//   function: nests a comonad one level, W<A> -> W<W<A>> - extend with the
// identity. The dual of the monad's join.
template<typename Comonad>
D_NODISCARD D_CONSTEXPR
auto
duplicate(
    Comonad&& _w
)
-> decltype(
    ::djinterp::extend(std::forward<Comonad>(_w),
                       internal::DComonadIdentityHelper()))
{
    return ::djinterp::extend(
        std::forward<Comonad>(_w),
        internal::DComonadIdentityHelper());
}


//==============================================================================
// 4.  INSTANCES  (the Env comonad)
//==============================================================================
//   std::pair and DKvPair as the Env (co-reader) comonad: the focus is the
// second component, the first rides along as the environment. Written in the
// explicit two-argument `<T, void>` form against the SFINAE-hooked primary.

// comonad_traits<std::pair<Env, Focus>>
//   instance: focus is .second; .first is the environment.
template<typename Env,
         typename Focus>
struct comonad_traits<std::pair<Env, Focus>, void>
{
    using is_specialized = std::true_type;
    using value_type     = Focus;

    static D_CONSTEXPR
    Focus extract(
        const std::pair<Env, Focus>& _w
    )
    {
        return _w.second;
    }

    template<typename Function>
    static D_CONSTEXPR
    std::pair<Env,
              typename std::decay<decltype(std::declval<Function&>()(
                  std::declval<const std::pair<Env, Focus>&>()))>::type> extend(
        const std::pair<Env, Focus>& _w,
        Function                     _function
    )
    {
        return std::make_pair(_w.first, _function(_w));
    }
};

// comonad_traits<DKvPair<Key, Value>>
//   instance: focus is the value; the key is the environment.
template<typename Key,
         typename Value>
struct comonad_traits<DKvPair<Key, Value>, void>
{
    using is_specialized = std::true_type;
    using value_type     = Value;

    static D_CONSTEXPR
    Value extract(
        const DKvPair<Key, Value>& _w
    )
    {
        return _w.value;
    }

    template<typename Function>
    static D_CONSTEXPR
    DKvPair<Key,
            typename std::decay<decltype(std::declval<Function&>()(
                std::declval<const DKvPair<Key, Value>&>()))>::type> extend(
        const DKvPair<Key, Value>& _w,
        Function                   _function
    )
    {
        using mapped_t = typename std::decay<decltype(
            std::declval<Function&>()(
                std::declval<const DKvPair<Key, Value>&>()))>::type;

        return DKvPair<Key, mapped_t>(_w.key, _function(_w));
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_COMONAD_HPP
