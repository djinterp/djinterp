/*******************************************************************************
* djinterp [functional]                                          alternative.hpp
*
* Alternative: an empty context and a choice between two.
*   An Alternative is a context F<A> that carries a monoid structure at every
* element type: a distinguished empty / failure value, and an associative binary
* choice (Haskell's `<|>`) that picks between two contexts. Where Monoid unified
* combining for ordinary values, Alternative unifies the per-type notion of
* "fall back / try the other one" that already lives, under different names, in
* maybe (or_else), and in the sequence types as concatenation: a maybe chooses
* the first that holds a value; a view or a producer chooses by running the
* first sequence and then the second.
*   Because C++ has no native type classes, an Alternative is recognized by
* specializing alternative_traits<F> with two operations - empty() and choice(a,
* b). The free functions are aempty<F>() (the failure, F explicit, like mempty)
* and alt(a, b) (the choice). asum folds a Foldable of alternatives with alt
* from aempty - the Alternative counterpart of mconcat ("take the first that
* succeeds").
*   Alternative is conceptually a refinement of Applicative, but the concept
* here requires only alternative_traits, not a registered Applicative instance:
* the sequence types (view, producer) carry the empty / choice structure through
* their own empty / concat without otherwise being applicative in this
* framework. maybe - which is applicative via the monad bridge - satisfies both.
* result is intentionally not an Alternative: like Haskell's Either it has no
* canonical empty (its failure carries a specific error, so there is no identity
* err to choose).
*   For a uniform Alternative such as maybe, empty() and choice() both return
* F<A>, so they compose and asum is well-typed. For the lazy sequence families
* the result of choice is a concat view / producer - a different type with the
* same value_type, exactly as functor_map yields a transform view - so the laws
* hold over observable elements rather than over the static type, and asum is
* intended for the uniform case.
*
* HOW TO USE
* ----------
*   Include it and choose with alt(a, b), name the failure with aempty<F>(), and
* fold a Foldable of alternatives with asum; a type joins by specializing
* alternative_traits.
*     using namespace djinterp;
*     DMaybe<int> a = nothing<int>(), b = just(7);
*     DMaybe<int> r = alt(a, b);                       // just(7)
*     DMaybe<int> z = aempty<DMaybe<int> >();           // nothing
*
*     // first option that holds a value, from a list of options:
*     std::vector<DMaybe<int> > opts{ nothing<int>(), just(3), just(9) };
*     DMaybe<int> first = asum(opts);                  // just(3)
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
* path:      /inc/djinterp/cpp/functional/alternative.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.11
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALTERNATIVE PROTOCOL
    --------------------
2.  PREDICATE SFINAE STRUCTURAL TRAITS
    ----------------------------------
3.  GENERIC ALTERNATIVE OPERATIONS
    ------------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_ALTERNATIVE_HPP
#define DJINTERP_FUNCTIONAL_ALTERNATIVE_HPP 1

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
#include "./foldable.hpp"            // Foldable, foldable_value_type_t


NS_DJINTERP


//==============================================================================
// 1.  ALTERNATIVE PROTOCOL
//==============================================================================

// alternative_traits
//   trait: primary template, undefined by default. Each concrete
// alternative specializes alternative_traits<F> to expose:
//
//     - value_type     : the inner type A of F<A>
//     - empty()         : static - the failure / identity for choice
//     - choice(a, b)     : static - associative choice between two contexts
//     - is_specialized   = true_type (marker)
//
//   The second parameter is a SFINAE hook used by the family instances
// (view, producer) that key on a structural trait. The primary is left
// undefined so a use on a non-alternative produces a clean resolution error.
// forward declarations
template<typename Alternative,
         typename Enable = void>
struct alternative_traits;

NS_INTERNAL

    // is_alternative_helper
    //   helper: SFINAE detector for whether alternative_traits<T> is
    // specialized. Looks for the is_specialized marker that every
    // specialization provides.
    template<typename Type>
    struct is_alternative_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename alternative_traits<T>::is_specialized{},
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

// is_alternative
//   trait: true if Type has a specialization of alternative_traits (after
// cv-ref stripping). Used to SFINAE-constrain generic operations.
template<typename Type>
struct is_alternative
    : internal::is_alternative_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_alternative_v
//   value: convenience alias for is_alternative<Type>::value.
template<typename Type>
static constexpr bool is_alternative_v = is_alternative<Type>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Alternative
    //   concept: satisfied when Type is a specialized alternative. The
    // PascalCase typeclass face, alongside Functor / Applicative / Foldable /
    // Monoid. (Conceptually a refinement of Applicative; see the header note.)
    template<typename Type>
    concept Alternative = is_alternative<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 2.  PREDICATE SFINAE STRUCTURAL TRAITS
//==============================================================================
//   The inner value type of an alternative, mirroring functor_value_type /
// foldable_value_type. Internal helpers carry a unique alternative_ prefix to
// keep the umbrella build collision-free.

NS_INTERNAL

    // DAlternativeValueTypeHelper
    //   helper: SFINAE extractor for alternative_traits<F>::value_type.
    template<typename AlwaysVoid,
             typename Alternative>
    struct DAlternativeValueTypeHelper
    {};

    template<typename Alternative>
    struct DAlternativeValueTypeHelper<
        void_t<typename alternative_traits<Alternative>::value_type>,
        Alternative>
    {
        using type = typename alternative_traits<Alternative>::value_type;
    };

NS_END  // internal

// alternative_value_type
//   trait: the inner value type A of an alternative F. SFINAE-friendly.
template<typename Alternative>
struct alternative_value_type
{
    using type = typename internal::DAlternativeValueTypeHelper<
        void, typename std::decay<Alternative>::type>::type;
};

// alternative_value_type_t
//   type: convenience alias for alternative_value_type<F>::type.
template<typename Alternative>
using alternative_value_type_t =
    typename alternative_value_type<Alternative>::type;


//==============================================================================
// 3.  GENERIC ALTERNATIVE OPERATIONS
//==============================================================================
//   aempty delegates to alternative_traits<F>::empty; alt to ::choice; asum
// folds a Foldable through alt from aempty. All are D_CONSTEXPR and fold at
// compile time wherever the instance's empty / choice and fold_left do.

// aempty
//   function: the empty / failure element of an alternative. The type
// Alternative must be supplied explicitly (it cannot be deduced), as with
// mempty. For maybe this is nothing; for a sequence it is the empty sequence.
//
//   Example: aempty<DMaybe<int>>() -> nothing
template<typename Alternative>
D_NODISCARD D_CONSTEXPR
auto
aempty() -> decltype(alternative_traits<Alternative>::empty())
{
    return alternative_traits<Alternative>::empty();
}

// alt
//   function: associative choice between two contexts of the same alternative
//   (Haskell's `<|>`). maybe keeps the first that holds a value; a view or
// producer yields the first sequence then the second. For a uniform
// alternative the result is the same F<A>; for a lazy sequence family it is a
// concat context with the same value_type.
//
//   Example: alt(nothing<int>(), just(7)) -> just(7)
template<typename AlternativeA,
         typename AlternativeB>
D_NODISCARD D_CONSTEXPR
auto
alt(
    AlternativeA&& _a,
    AlternativeB&& _b
)
-> decltype(
    alternative_traits<typename std::decay<AlternativeA>::type>::choice(
        std::forward<AlternativeA>(_a),
        std::forward<AlternativeB>(_b)))
{
    return alternative_traits<typename std::decay<AlternativeA>::type>::choice(
        std::forward<AlternativeA>(_a),
        std::forward<AlternativeB>(_b));
}

NS_INTERNAL

    // DAlternativeChoiceHelper
    //   helper: the reducer behind asum - folds the running accumulator and
    // the next option together with alt, threading the accumulator by value.
    // A named functor keeps it usable on every floor. Intended for a uniform
    // alternative, whose alt returns the same type (so the fold accumulator is
    // stable).
    template<typename Alternative>
    struct DAlternativeChoiceHelper
    {
        D_CONSTEXPR
        Alternative operator()(
            Alternative        _acc,
            const Alternative& _option
        ) const
        {
            return ::djinterp::alt(_acc, _option);
        }
    };

NS_END  // internal

// asum
//   function: chooses across every element of a Foldable whose elements are
// themselves a (uniform) alternative - folding from aempty with alt. Returns
// the first element that "succeeds" (for maybe, the first just); aempty if the
// foldable is empty. The Alternative counterpart of mconcat.
//
//   Example: asum(vector<DMaybe<int>>{ nothing, just(3), just(9) }) -> just(3)
template<typename Foldable>
D_NODISCARD D_CONSTEXPR
foldable_value_type_t<Foldable>
asum(
    const Foldable& _fa
)
{
    using alternative_t = foldable_value_type_t<Foldable>;

    return ::djinterp::fold_left(
        _fa,
        ::djinterp::aempty<alternative_t>(),
        internal::DAlternativeChoiceHelper<alternative_t>());
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_ALTERNATIVE_HPP
