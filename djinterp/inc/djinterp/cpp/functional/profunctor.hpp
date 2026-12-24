/*******************************************************************************
* djinterp [functional]                                           profunctor.hpp
*
* Profunctors: adapting both the input and the output of an arrow.
*   A profunctor is a two-parameter type P<A, B> that is *contravariant* in its
* first parameter and *covariant* in its second - the shape of a computation
* "from A to B". The one operation, dimap(p, pre, post), pre-composes pre : A'
* -> A onto the input and post-composes post : B -> B' onto the output, turning
* a P<A, B> into a P<A', B'>. For the canonical instance - a function arrow -
* dimap(f, pre, post) is exactly post . f . pre. Where Bifunctor mapped both
* parameters covariantly, Profunctor flips the first: you adapt the input by
* mapping *into* the original domain, and adapt the output by mapping *out* of
* the original codomain.
*   Because C++ has no native type classes - and because a bare lambda does not
* expose its domain and codomain as type parameters - this header ships a light
* arrow wrapper, profn<F>, holding a callable and itself callable. It is the
* canonical Profunctor: dimap composes a new arrow without unwrapping. A
* profunctor is recognized by specializing profunctor_traits<P> with dimap; lmap
* (adapt input only) and rmap (adapt output only) are derived once.
*
* HOW TO USE
* ----------
*   Include it, wrap a callable with make_profn, and adapt it with dimap(p, pre,
* post), or lmap and rmap for one side.
*     using namespace djinterp;
*     auto length = make_profn([](const std::string& s)
*                              { return (int)s.size(); });
*     // adapt input (parse) and output (format) around the core arrow:
*     auto adapted = dimap(length,
*                          // pre:  int -> string
*                          [](int n){ return std::string(n, 'x'); },
*                          // post: int -> int
*                          [](int n){ return n * 10; });
*     int r = adapted(3);                       // length("xxx")*10 = 30
*
*     // pre only, then post only
*     auto only_in  = lmap(length, [](int n){ return std::to_string(n); });
*     auto only_out = rmap(length, [](int n){ return n + 1; });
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
* path:      /inc/djinterp/cpp/functional/profunctor.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.12
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ARROW WRAPPER  (DProfn<F>)
    -----------------------------
2.  PROFUNCTOR PROTOCOL
    -------------------
3.  GENERIC PROFUNCTOR OPERATIONS
    -----------------------------
4.  INSTANCE  (DProfn<F>)
    --------------------
*/

#ifndef DJINTERP_FUNCTIONAL_PROFUNCTOR_HPP
#define DJINTERP_FUNCTIONAL_PROFUNCTOR_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::decay, std::true_type, std::false_type
#include <utility>      // std::forward
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  THE ARROW WRAPPER  (DProfn<F>)
//==============================================================================

// DProfn
//   struct: a profunctor-wrapped callable - the canonical Profunctor. Holds a
// callable F and forwards operator() to it, so a profn is used exactly like the
// function it wraps; dimap / lmap / rmap build a new profn around a composed
// callable without unwrapping.
template<typename Fn>
struct DProfn
{
    Fn m_fn;

    D_CONSTEXPR explicit
    DProfn(
        Fn _f
    )
        : m_fn(_f)
    {}

    template<typename Arg>
    D_CONSTEXPR
    auto operator()(
        Arg&& _arg
    ) const -> decltype( m_fn(
        std::forward<Arg>(_arg)
    ) )
    {
        return m_fn(std::forward<Arg>(_arg));
    }
};

// make_profn
//   function: wraps a callable into a profn (deducing and decaying F).
template<typename Fn>
D_NODISCARD D_CONSTEXPR
DProfn<typename std::decay<Fn>::type>
make_profn(
    Fn&& _f
)
{
    return DProfn<typename std::decay<Fn>::type>(std::forward<Fn>(_f));
}


//==============================================================================
// 2.  PROFUNCTOR PROTOCOL
//==============================================================================

// profunctor_traits
//   trait: primary template, undefined by default. Each concrete profunctor
// specializes profunctor_traits<P> to expose:
//
//     - dimap(p, pre, post) : static - P<A', B'> from P<A, B>,
//                            pre : A' -> A (contravariant), post : B -> B'
//                            (covariant)
//     - is_specialized       = true_type (marker)
//
//   dimap is the whole obligation; lmap and rmap are derived. The second
// template parameter is a SFINAE hook. The primary is left undefined so a use
// on a non-profunctor produces a clean resolution error.
// forward declarations
template<typename Profunctor,
         typename Enable = void>
struct profunctor_traits;

NS_INTERNAL

    // is_profunctor_helper
    //   helper: SFINAE detector for whether profunctor_traits<T> is
    // specialized.
    template<typename Type>
    struct is_profunctor_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename profunctor_traits<T>::is_specialized{},
                std::true_type{});

        template<typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        using type = decltype(m_test<Type>(0));
    };

    // DProfunctorIdentityHelper
    //   helper: identity, used to derive lmap / rmap from dimap (identity on
    // the untouched side). A named functor so it can appear in trailing return
    // types on every floor.
    struct DProfunctorIdentityHelper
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

    // DProfunctorDimapHelper
    //   helper: the composed callable behind a function arrow's dimap -
    //   post . fn . pre. Stored inside a fresh profn. A named functor (not a
    // lambda) so the composition works on every floor, including C++11.
    template<typename Pre,
             typename Fn,
             typename Post>
    struct DProfunctorDimapHelper
    {
        Pre   m_pre;
        Fn    m_fn;
        Post m_post;

        template<typename Arg>
        D_CONSTEXPR
        auto operator()(
            Arg&& _arg
        ) const -> decltype( m_post(
            m_fn(m_pre(std::forward<Arg>(_arg)))
        ) )
        {
            return m_post(m_fn(m_pre(std::forward<Arg>(_arg))));
        }
    };

NS_END  // internal

// is_profunctor
//   trait: true if Type has a specialization of profunctor_traits (after
// cv-ref stripping).
template<typename Type>
struct is_profunctor
    : internal::is_profunctor_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_profunctor_v
//   value: convenience alias for is_profunctor<Type>::value.
template<typename Type>
static constexpr bool is_profunctor_v = is_profunctor<Type>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Profunctor
    //   concept: satisfied when Type is a specialized profunctor.
    template<typename Type>
    concept Profunctor = is_profunctor<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 3.  GENERIC PROFUNCTOR OPERATIONS
//==============================================================================
//   dimap delegates to profunctor_traits<P>::dimap; lmap / rmap are dimap with
// identity on the other side. All are D_CONSTEXPR.

// dimap
//   function: adapts both ends - pre : A' -> A onto the input, post : B -> B'
// onto the output - turning a P<A, B> into a P<A', B'>.
template<typename Profunctor,
         typename Pre,
         typename Post>
D_NODISCARD D_CONSTEXPR
auto
dimap(
    Profunctor&& _p,
    Pre          _pre,
    Post         _post
)
-> decltype(
    profunctor_traits<typename std::decay<Profunctor>::type>::dimap(
        std::forward<Profunctor>(_p),
        _pre,
        _post))
{
    return profunctor_traits<typename std::decay<Profunctor>::type>::dimap(
        std::forward<Profunctor>(_p),
        _pre,
        _post);
}

// lmap
//   function: adapts only the input - pre : A' -> A - leaving the output.
// dimap with identity on the right (the contravariant map).
template<typename Profunctor,
         typename Pre>
D_NODISCARD D_CONSTEXPR
auto
lmap(
    Profunctor&& _p,
    Pre          _pre
)
-> decltype(
    ::djinterp::dimap(std::forward<Profunctor>(_p),
                      _pre,
                      internal::DProfunctorIdentityHelper()))
{
    return ::djinterp::dimap(
        std::forward<Profunctor>(_p),
        _pre,
        internal::DProfunctorIdentityHelper());
}

// rmap
//   function: adapts only the output - post : B -> B' - leaving the input.
// dimap with identity on the left (the covariant map; the profunctor's fmap).
template<typename Profunctor,
         typename Post>
D_NODISCARD D_CONSTEXPR
auto
rmap(
    Profunctor&& _p,
    Post         _post
)
-> decltype(
    ::djinterp::dimap(std::forward<Profunctor>(_p),
                      internal::DProfunctorIdentityHelper(),
                      _post))
{
    return ::djinterp::dimap(
        std::forward<Profunctor>(_p),
        internal::DProfunctorIdentityHelper(),
        _post);
}


//==============================================================================
// 4.  INSTANCE  (DProfn<F>)
//==============================================================================

// profunctor_traits<profn<Fn>>
//   instance: a function arrow is the canonical profunctor. dimap returns a
// fresh profn wrapping post . fn . pre. Written in the explicit two-argument
// `<T, void>` form against the SFINAE-hooked primary.
template<typename Fn>
struct profunctor_traits<DProfn<Fn>, void>
{
    using is_specialized = std::true_type;

    template<typename Pre,
             typename Post>
    static D_CONSTEXPR
    DProfn<internal::DProfunctorDimapHelper<Pre, Fn, Post> > dimap(
        const DProfn<Fn>& _p,
        Pre               _pre,
        Post              _post
    )
    {
        return ::djinterp::make_profn(
            internal::DProfunctorDimapHelper<Pre, Fn, Post>{
                _pre, _p.m_fn, _post});
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_PROFUNCTOR_HPP
