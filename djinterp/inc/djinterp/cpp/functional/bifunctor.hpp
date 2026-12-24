/*******************************************************************************
* djinterp [functional]                                            bifunctor.hpp
*
* Bifunctors: mapping both sides of a two-parameter type.
*   A bifunctor is a two-parameter type constructor F<A, B> that is a functor in
* each parameter independently: bimap(fab, f, g) applies f : A -> C to the first
* and g : B -> D to the second, yielding F<C, D>. Where Functor unified the
* per-type map of a one-parameter context, Bifunctor unifies the per-type "map
* both sides" of a two-parameter one - most visibly result, which already has
* map (success side) and map_err (error side): bimap is exactly the two run
* together, and the one-sided map_first / map_second recover each.
*   Because C++ has no native type classes, a bifunctor is recognized by
* specializing bifunctor_traits<F> with a single bimap. map_first (map only the
* first parameter) and map_second (map only the second) are then derived once,
* generically, as bimap with identity on the other side.
*   The standard instances ship here, each over a two-parameter type: std::pair
* and DKvPair (which have no functor-aware header of their own). result - whose
* bimap unifies its own map / map_err - carries its instance in result.hpp.
*
* HOW TO USE
* ----------
*   Include it and map with bimap(fab, f, g), or one side with map_first or
* map_second; std::pair and DKvPair are instances here, result in result.hpp,
* and other types specialize bifunctor_traits.
*     using namespace djinterp;
*     // map both sides of a result: double the value, tag the error
*     DResult<int, const char*> r = ok<int, const char*>(21);
*     auto r2 = bimap(r,
*                     [](int x){ return x * 2; },
*                     [](const char* e){ return std::string("err: ") + e; });
*                                     // ok(42), a DResult<int, std::string>
*
*     // map just one side of a pair:
*     std::pair<int, int> p(3, 4);
*     auto p2 = map_second(p, [](int y){ return y + 100; });   // (3, 104)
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
* path:      /inc/djinterp/cpp/functional/bifunctor.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.12
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIFUNCTOR PROTOCOL
    ------------------
2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
    ---------------------------------------------
3.  GENERIC BIFUNCTOR OPERATIONS
    ----------------------------
4.  INSTANCES
    ---------
*/

#ifndef DJINTERP_FUNCTIONAL_BIFUNCTOR_HPP
#define DJINTERP_FUNCTIONAL_BIFUNCTOR_HPP 1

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
// 1.  BIFUNCTOR PROTOCOL
//==============================================================================

// bifunctor_traits
//   trait: primary template, undefined by default. Each concrete bifunctor
// specializes bifunctor_traits<F> to expose:
//
//     - first_type      : the first parameter A of F<A, B>
//     - second_type     : the second parameter B of F<A, B>
//     - bimap(fab, f, g) : static - F<C, D> from F<A, B> and f : A -> C,
//                         g : B -> D
//     - is_specialized   = true_type (marker)
//
//   bimap is the whole obligation; map_first and map_second are derived. The
// second template parameter is a SFINAE hook used by the family instances
// that key on a structural trait. The primary is left undefined so a use on a
// non-bifunctor produces a clean resolution error.
// forward declarations
template<typename Bifunctor,
         typename Enable = void>
struct bifunctor_traits;

NS_INTERNAL

    // is_bifunctor_helper
    //   helper: SFINAE detector for whether bifunctor_traits<T> is
    // specialized. Looks for the is_specialized marker that every
    // specialization provides.
    template<typename Type>
    struct is_bifunctor_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename bifunctor_traits<T>::is_specialized{},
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

// is_bifunctor
//   trait: true if Type has a specialization of bifunctor_traits (after
// cv-ref stripping). Used to SFINAE-constrain generic operations.
template<typename Type>
struct is_bifunctor
    : internal::is_bifunctor_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_bifunctor_v
//   value: convenience alias for is_bifunctor<Type>::value.
template<typename Type>
static constexpr bool is_bifunctor_v = is_bifunctor<Type>::value;
#endif


//==============================================================================
// 2.  PREDICATE SFINAE STRUCTURAL TRAITS & CONCEPTS
//==============================================================================
//   The two parameter types of a bifunctor, plus the identity helper that
// derives the one-sided maps, and the C++20 concept. Internal helpers carry a
// unique bifunctor_ prefix to keep the umbrella build collision-free.

NS_INTERNAL

    // DBifunctorFirstTypeHelper / DBifunctorSecondTypeHelper
    //   helpers: SFINAE extractors for the two parameter types.
    template<typename AlwaysVoid,
             typename Bifunctor>
    struct DBifunctorFirstTypeHelper
    {};

    template<typename Bifunctor>
    struct DBifunctorFirstTypeHelper<
        void_t<typename bifunctor_traits<Bifunctor>::first_type>,
        Bifunctor>
    {
        using type = typename bifunctor_traits<Bifunctor>::first_type;
    };

    template<typename AlwaysVoid,
             typename Bifunctor>
    struct DBifunctorSecondTypeHelper
    {};

    template<typename Bifunctor>
    struct DBifunctorSecondTypeHelper<
        void_t<typename bifunctor_traits<Bifunctor>::second_type>,
        Bifunctor>
    {
        using type = typename bifunctor_traits<Bifunctor>::second_type;
    };

    // DBifunctorIdentityHelper
    //   helper: identity, used to derive map_first / map_second from bimap by
    // mapping the untouched side through it. A named functor (not a lambda) so
    // it can appear in trailing return types on every floor.
    struct DBifunctorIdentityHelper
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

// bifunctor_first_type / bifunctor_second_type
//   traits: the first and second parameter types of a bifunctor F.
// SFINAE-friendly.
template<typename Bifunctor>
struct bifunctor_first_type
{
    using type = typename internal::DBifunctorFirstTypeHelper<
        void, typename std::decay<Bifunctor>::type>::type;
};

template<typename Bifunctor>
struct bifunctor_second_type
{
    using type = typename internal::DBifunctorSecondTypeHelper<
        void, typename std::decay<Bifunctor>::type>::type;
};

// bifunctor_first_type_t / bifunctor_second_type_t
//   types: convenience aliases.
template<typename Bifunctor>
using bifunctor_first_type_t = typename bifunctor_first_type<Bifunctor>::type;

template<typename Bifunctor>
using bifunctor_second_type_t = typename bifunctor_second_type<Bifunctor>::type;

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Bifunctor
    //   concept: satisfied when Type is a specialized bifunctor. The
    // PascalCase typeclass face, alongside Functor / Applicative / Foldable.
    template<typename Type>
    concept Bifunctor = is_bifunctor<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 3.  GENERIC BIFUNCTOR OPERATIONS
//==============================================================================
//   bimap delegates to bifunctor_traits<F>::bimap; map_first / map_second are
// bimap with identity on the other side. All are D_CONSTEXPR and fold at
// compile time wherever the instance's bimap does.

// bimap
//   function: maps both parameters at once - f : A -> C over the first, g :
//   B -> D over the second - yielding F<C, D>. The result type is whatever the
// instance produces, so it is deduced.
template<typename Bifunctor,
         typename First,
         typename Second>
D_NODISCARD D_CONSTEXPR
auto
bimap(
    Bifunctor&& _fab,
    First       _f,
    Second      _g
)
-> decltype(
    bifunctor_traits<typename std::decay<Bifunctor>::type>::bimap(
        std::forward<Bifunctor>(_fab),
        _f,
        _g))
{
    return bifunctor_traits<typename std::decay<Bifunctor>::type>::bimap(
        std::forward<Bifunctor>(_fab),
        _f,
        _g);
}

// map_first
//   function: maps only the first parameter (f : A -> C), leaving the second
// untouched - bimap with identity on the right. For result this is its map.
template<typename Bifunctor,
         typename Function>
D_NODISCARD D_CONSTEXPR
auto
map_first(
    Bifunctor&& _fab,
    Function    _f
)
-> decltype(
    ::djinterp::bimap(std::forward<Bifunctor>(_fab),
                      _f,
                      internal::DBifunctorIdentityHelper()))
{
    return ::djinterp::bimap(
        std::forward<Bifunctor>(_fab),
        _f,
        internal::DBifunctorIdentityHelper());
}

// map_second
//   function: maps only the second parameter (g : B -> D), leaving the first
// untouched - bimap with identity on the left. For result this is its map_err.
template<typename Bifunctor,
         typename Function>
D_NODISCARD D_CONSTEXPR
auto
map_second(
    Bifunctor&& _fab,
    Function    _g
)
-> decltype(
    ::djinterp::bimap(std::forward<Bifunctor>(_fab),
                      internal::DBifunctorIdentityHelper(),
                      _g))
{
    return ::djinterp::bimap(
        std::forward<Bifunctor>(_fab),
        internal::DBifunctorIdentityHelper(),
        _g);
}


//==============================================================================
// 4.  INSTANCES
//==============================================================================
//   std::pair and DKvPair, the two standard two-parameter product types with
// no functor-aware header of their own. result's instance lives in result.hpp.
// Written in the explicit two-argument `<T, void>` form against the
// SFINAE-hooked primary.

// bifunctor_traits<std::pair<A, B>>
//   instance: maps each component of the pair.
template<typename A,
         typename B>
struct bifunctor_traits<std::pair<A, B>, void>
{
    using is_specialized = std::true_type;
    using first_type     = A;
    using second_type    = B;

    template<typename First,
             typename Second>
    static D_CONSTEXPR
    std::pair<
        typename std::decay<decltype(std::declval<First&>()(
            std::declval<const A&>()))>::type,
        typename std::decay<decltype(std::declval<Second&>()(
            std::declval<const B&>()))>::type> bimap(
        const std::pair<A, B>& _p,
        First                  _f,
        Second                 _g
    )
    {
        return std::make_pair(_f(_p.first), _g(_p.second));
    }
};

// bifunctor_traits<DKvPair<Key, Value>>
//   instance: maps the key and the value. DKvPair's == compares key and
// value, and key_eq and its ordering the key alone, so mapping the value keeps
// a pair's key_eq and its place in an order while mapping the key may change
// both - expected, and the caller's concern.
template<typename Key,
         typename Value>
struct bifunctor_traits<DKvPair<Key, Value>, void>
{
    using is_specialized = std::true_type;
    using first_type     = Key;
    using second_type    = Value;

    template<typename First,
             typename Second>
    static D_CONSTEXPR
    DKvPair<
        typename std::decay<decltype(std::declval<First&>()(
            std::declval<const Key&>()))>::type,
        typename std::decay<decltype(std::declval<Second&>()(
            std::declval<const Value&>()))>::type> bimap(
        const DKvPair<Key, Value>& _kv,
        First                      _f,
        Second                     _g
    )
    {
        using mapped_key_t = typename std::decay<decltype(
            std::declval<First&>()(std::declval<const Key&>()))>::type;
        using mapped_value_t = typename std::decay<decltype(
            std::declval<Second&>()(std::declval<const Value&>()))>::type;

        return DKvPair<mapped_key_t, mapped_value_t>(
            _f(_kv.key), _g(_kv.value));
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_BIFUNCTOR_HPP
