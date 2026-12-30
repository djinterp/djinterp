/*******************************************************************************
* djinterp [functional]                                           polynomial.hpp
*
* Polynomial functors: the base functors that cata folds.
*   A polynomial functor F is built from the variable position (recursion), the
* unit, constants, sums, and products. This header carries the value-level
* inhabitants of F - the C++ things downstream code folds and traverses -
* together with their Functor and Traversable instances, and the type-level
* shapes that document F's structure without a value payload.
*   Why it lives in functional/. These poly_* functors are the canonical base
* functors for recursion.hpp's cata / ana / hylo: `compose = cata[phi]`,
* `evaluate = cata[phi_eval]`, and any other interpretation are one catamorphism
* differing only in the algebra - the structural recursion is written once, in
* recursion.hpp, not per carrier. They also serve as the F parameter to
* functional::free. Nothing here depends on a particular carrier (a grammar, an
* expression ir, an annotated AST): the parse layer's grammar headers build
* their productions on these, but so can any recursive datatype.
*   The Functor instances are what cata calls to rebuild a layer at the result
* type; the Traversable instances lift that to effectful folds (an F-algebra
* into a monad, e.g. accumulating diagnostics). Both are specialised at
* djinterp:: scope, matching the protocol primaries.
*
* HOW TO USE
* ----------
*   Include it and build layers from DPolyVar, DPolyUnit, DPolyConst, DPolySum
* and DPolyProduct; their Functor and Traversable instances let recursion.hpp
* fold them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/functional/polynomial.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUE-LEVEL POLYNOMIAL-FUNCTOR VOCABULARY
    -----------------------------------------
2.  TYPE-LEVEL SHAPES  (documentation only)
    ---------------------------------------
3.  functor_traits AND traversable_traits SPECIALISATIONS
    -----------------------------------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_POLYNOMIAL_HPP
#define DJINTERP_FUNCTIONAL_POLYNOMIAL_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::true_type, std::decay, std::is_same
#include <utility>      // std::declval
// djinterp
#include "../djinterp.hpp"    // framework root
#include "./functor.hpp"      // functor_traits, functor_map
#include "./applicative.hpp"  // applicative_value_type_t, pure
#include "./monad.hpp"        // monad_rebind
#include "./traversable.hpp"  // traversable_traits, traverse
#include "./recursion.hpp"    // functor_traits, through functor.hpp


NS_DJINTERP


//==============================================================================
// 1.  VALUE-LEVEL POLYNOMIAL-FUNCTOR VOCABULARY
//==============================================================================
//   F is a polynomial functor: built from the variable position
// (recursion), the unit, constants, sums, and products.  The five
// types below are the value-level inhabitants of those builders:
// each takes its X parameter and carries the payload appropriate
// to its variant.  They are the C++ counterparts of the formal
// builders Var, 1, K_c, +, × — and they participate in
// functor_traits and traversable_traits (specialisations in
// sections 9 and 10), so generic algorithms like
// `compose = cata[φ]` and `functional::free<F, A>` work over them
// without per-carrier glue.

// DPolyVar
//   struct: the recursive position.  F(X) = X.  When F is applied
// to μF, an inhabitant of DPolyVar<μF> *is* the recursive subtree.
template<typename X>
struct DPolyVar
{
    using value_type = X;

    X m_content;

    DPolyVar()
        : m_content()
    {}

    explicit
    DPolyVar(
        const X& _content
    )
        : m_content(_content)
    {}
};

// DPolyUnit
//   struct: the unit variant.  F(X) = 1.  Carries no payload; the
// X parameter is phantom and exists only to satisfy the functor
// protocol's X-parameterisation.  Used to mark ε-productions or
// nullary constructors.
template<typename X>
struct DPolyUnit
{
    using value_type = X;

    DPolyUnit()
    {}
};

// DPolyConst
//   struct: a constant variant.  F(X) = K_C, a fixed value of type
// C with X phantom.  Used to embed terminal payloads (string
// fragments, token kinds, numeric literals) into F.
template<typename C,
         typename X>
struct DPolyConst
{
    using constant_type = C;
    using value_type    = X;

    C m_content;

    DPolyConst()
        : m_content()
    {}

    explicit
    DPolyConst(
        const C& _content
    )
        : m_content(_content)
    {}
};

// DPolySum
//   struct: a binary sum.  F(X) = L(X) + R(X).  Tagged union of two
// value-level polynomial functors evaluated at the same X.  Used to
// fold a multi-production nonterminal's alternatives into one F.
template<typename Left,
         typename Right>
struct DPolySum
{
    // value_type
    //   alias: the shared X variable of the two arms.  Compile
    // error if the arms disagree.
    using value_type = typename Left::value_type;

    D_STATIC_ASSERT((std::is_same<typename Left::value_type,
                                  typename Right::value_type>::value),
                    "poly_sum: left and right arms must agree on value_type");

    bool   m_is_left;
    Left   m_left;
    Right m_right;

    DPolySum()
        : m_is_left(true),
          m_left   (),
          m_right  ()
    {}

    static
    DPolySum inj_left(
        const Left& _l
    )
    {
        DPolySum _r;
        _r.m_is_left = true;
        _r.m_left    = _l;

        return _r;
    }

    static
    DPolySum inj_right(
        const Right& _r
    )
    {
        DPolySum _x;
        _x.m_is_left = false;
        _x.m_right   = _r;

        return _x;
    }
};

// DPolyProduct
//   struct: a binary product.  F(X) = First(X) × Second(X).
// Encodes a production's RHS string (or a constructor's argument
// list) when that string has two components; n-ary products
// nest as right-associated pairs, matching the RHS-tuple
// presentation in `production`.
template<typename First,
         typename Second>
struct DPolyProduct
{
    using value_type = typename First::value_type;

    D_STATIC_ASSERT((std::is_same<typename First::value_type,
                                  typename Second::value_type>::value),
                    "poly_product: first and second components must agree on "
                    "value_type");

    First   m_first;
    Second m_second;

    DPolyProduct()
        : m_first (),
          m_second()
    {}

    DPolyProduct(
        const First&  _first,
        const Second& _second
    )
        : m_first (_first),
          m_second(_second)
    {}
};


//==============================================================================
// 2.  TYPE-LEVEL SHAPES  (documentation only)
//==============================================================================
//   The builders below carry no value payload — they describe F's
// shape at the type level only.  Useful when generic code wants to
// pattern-match on F's structure (e.g. "is this a sum-of-products
// nonterminal?") without instantiating value-level inhabitants.
// Their value-level companions in section 3 are the carriers
// downstream code actually folds and traverses.

// poly_constant_t
//   meta: the type-level constant.  F(X) = K_C.
template<typename Constant>
struct poly_constant_t
{
    using constant_type = Constant;
};

// poly_recursion_t
//   meta: the type-level recursion marker.  F(X) = X.
struct poly_recursion_t
{};

// poly_sum_t
//   meta: the type-level sum.  F(X) = L(X) + R(X).
template<typename L,
         typename R>
struct poly_sum_t
{
    using left  = L;
    using right = R;
};

// poly_product_t
//   meta: the type-level product.  F(X) = F_1(X) × F_2(X) × … .
template<typename... Variants>
struct poly_product_t
{
    using children = std::tuple<Variants...>;

    D_STATIC_CONSTEXPR std::size_t arity = sizeof...(Variants);
};

// poly_compose_t
//   meta: the type-level composition.  F(X) = Outer(Inner(X)).
template<typename Outer,
         typename Inner>
struct poly_compose_t
{
    using outer = Outer;
    using inner = Inner;
};

// poly_mu_t
//   meta: the initial algebra μF.  Documents that a carrier D is
// ≅ μF for the named F; the isomorphism witnesses live elsewhere
// (parser leg + compose leg of the prism in prism.hpp).
template<typename F>
struct poly_mu_t
{
    using functor = F;
};


//==============================================================================
// 3.  functor_traits AND traversable_traits SPECIALISATIONS
//==============================================================================
//   The poly_* value-level types and the functor_traits /
// traversable_traits primary templates all live at djinterp:: scope,
// so the specialisations below are written directly.
//
//   For map / traverse, the X parameter is recovered by probing
// the supplied function's signature with decltype — the function
// is never invoked on a phantom or unit value.  This is the same
// pattern the maybe/result instances use for the empty / err arms.

// --- DPolyVar --------------------------------------------------

// functor_traits<DPolyVar<X>>
//   specialisation: the identity functor.  map applies f to the stored value.
template<typename X>
struct functor_traits<DPolyVar<X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename U>
    using rebind = DPolyVar<U>;

    template<typename Function>
    static
    auto map(
        const DPolyVar<X>& _fa,
        Function           _f
    ) -> DPolyVar< typename std::decay<decltype(_f(_fa.m_content))>::type>
    {
        using out_t =
            typename std::decay<decltype(_f(_fa.m_content))>::type;

        return DPolyVar<out_t>(_f(_fa.m_content));
    }
};

// traversable_traits<DPolyVar<X>>
//   specialisation: the identity functor as a Traversable.
// traverse(fa, f) runs f on the single value and rebuilds.
template<typename X>
struct traversable_traits<DPolyVar<X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename Function>
    static
    auto traverse(
        const DPolyVar<X>& _fa,
        Function           _function
    )
    -> typename monad_rebind<
        decltype(_function(_fa.m_content)),
        DPolyVar<
            applicative_value_type_t<decltype(_function(
                                                  _fa.m_content))>> >::type
    {
        using effect_t = decltype(_function(_fa.m_content));        // F<B>
        using inner_t  =
            applicative_value_type_t<effect_t>;      // B
        using shape_t  = DPolyVar<inner_t>;

        return ::djinterp::functor_map(_function(_fa.m_content),
                                       [](const inner_t& _x) -> shape_t
                                       {
                                           return shape_t(_x);
                                       });
    }
};

// --- DPolyUnit -------------------------------------------------

// functor_traits<DPolyUnit<X>>
//   specialisation: the constant-at-1 functor.  map probes f for
// its return type and returns the unit at the new X.
template<typename X>
struct functor_traits<DPolyUnit<X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename U>
    using rebind = DPolyUnit<U>;

    template<typename Function>
    static
    auto map(
        const DPolyUnit<X>& /*_fa*/,
        Function            _f
    )
    -> DPolyUnit<
           typename std::decay<decltype(
               _f(std::declval<X>()))>::type>
    {
        using out_t =
            typename std::decay<decltype(
                _f(std::declval<X>()))>::type;

        return DPolyUnit<out_t>();
    }
};

// traversable_traits<DPolyUnit<X>>
//   specialisation: traverse never invokes _function (no X
// inhabitants); the effect is recovered from the function's
// declared return shape and the empty unit lifted via pure.
template<typename X>
struct traversable_traits<DPolyUnit<X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename Function>
    static
    auto traverse(
        const DPolyUnit<X>& /*_fa*/,
        Function            /*_function*/
    )
    -> typename monad_rebind<
           decltype(std::declval<Function&>()(
                                std::declval<const X&>())),
           DPolyUnit<applicative_value_type_t<decltype(
               std::declval<Function&>()(
                   std::declval<const X&>()))>>
       >::type
    {
        using effect_t = decltype(std::declval<Function&>()(
                                      std::declval<const X&>()));
        using inner_t  = applicative_value_type_t<effect_t>;
        using shape_t  = DPolyUnit<inner_t>;
        using result_t =
            typename monad_rebind<effect_t, shape_t>::type;

        return ::djinterp::pure<result_t>(shape_t());
    }
};

// --- DPolyConst ------------------------------------------------

// functor_traits<DPolyConst<C, X>>
//   specialisation: the constant-at-C functor.  map preserves the
// constant payload; X is phantom.
template<typename C,
         typename X>
struct functor_traits<DPolyConst<C, X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename U>
    using rebind = DPolyConst<C, U>;

    template<typename Function>
    static
    auto map(
        const DPolyConst<C, X>& _fa,
        Function                _f
    )
    -> DPolyConst<C,
                  typename std::decay<decltype( _f(std::declval<X>()))>::type>
    {
        using out_t =
            typename std::decay<decltype(
                _f(std::declval<X>()))>::type;

        return DPolyConst<C, out_t>(_fa.m_content);
    }
};

// traversable_traits<DPolyConst<C, X>>
//   specialisation: traverse never invokes _function (X is
// phantom); the constant payload threads through unchanged.
template<typename C,
         typename X>
struct traversable_traits<DPolyConst<C, X>, void>
{
    using is_specialized = std::true_type;
    using value_type     = X;

    template<typename Function>
    static
    auto traverse(
        const DPolyConst<C, X>& _fa,
        Function                /*_function*/
    )
    -> typename monad_rebind<
           decltype(std::declval<Function&>()(
                                std::declval<const X&>())),
           DPolyConst<C, applicative_value_type_t<decltype(
               std::declval<Function&>()(
                   std::declval<const X&>()))>>
       >::type
    {
        using effect_t = decltype(std::declval<Function&>()(
                                      std::declval<const X&>()));
        using inner_t  = applicative_value_type_t<effect_t>;
        using shape_t  = DPolyConst<C, inner_t>;
        using result_t =
            typename monad_rebind<effect_t, shape_t>::type;

        return ::djinterp::pure<result_t>(shape_t(_fa.m_content));
    }
};

// --- DPolySum --------------------------------------------------

// functor_traits<DPolySum<L, R>>
//   specialisation: maps through the active arm.  Requires both
// arms to be Functors (asserted by the rebind requirements).
template<typename L,
         typename R>
struct functor_traits<DPolySum<L, R>, void>
{
    using is_specialized = std::true_type;
    using value_type     = typename L::value_type;

    template<typename U>
    using rebind = DPolySum<
        typename functor_traits<L>::template rebind<U>,
        typename functor_traits<R>::template rebind<U>>;

    template<typename Function>
    static
    auto map(
        const DPolySum<L, R>& _fa,
        Function              _f
    )
    -> DPolySum<decltype(functor_traits<L>::map(_fa.m_left,
                                                _f)),
                decltype(functor_traits<R>::map(_fa.m_right,
                                                _f))>
    {
        using new_l = decltype(functor_traits<L>::map(_fa.m_left,
                                                      _f));
        using new_r = decltype(functor_traits<R>::map(_fa.m_right,
                                                      _f));
        using out_t = DPolySum<new_l, new_r>;

        if (_fa.m_is_left)
        {
            return out_t::inj_left(functor_traits<L>::map(_fa.m_left,
                                                          _f));
        }

        return out_t::inj_right(functor_traits<R>::map(_fa.m_right,
                                                       _f));
    }
};

// --- DPolyProduct ----------------------------------------------

// functor_traits<DPolyProduct<F, G>>
//   specialisation: maps both components.
template<typename F,
         typename G>
struct functor_traits<DPolyProduct<F, G>, void>
{
    using is_specialized = std::true_type;
    using value_type     = typename F::value_type;

    template<typename U>
    using rebind = DPolyProduct<
        typename functor_traits<F>::template rebind<U>,
        typename functor_traits<G>::template rebind<U>>;

    template<typename Function>
    static
    auto map(
        const DPolyProduct<F, G>& _fa,
        Function                  _f
    )
    -> DPolyProduct<decltype(functor_traits<F>::map(_fa.m_first,
                                                    _f)),
                    decltype(functor_traits<G>::map(_fa.m_second,
                                                    _f))>
    {
        using new_f = decltype(functor_traits<F>::map(_fa.m_first,
                                                      _f));
        using new_g = decltype(functor_traits<G>::map(_fa.m_second,
                                                      _f));

        return DPolyProduct<new_f, new_g>(functor_traits<F>::map(_fa.m_first,
                                                                 _f),
                                          functor_traits<G>::map(_fa.m_second,
                                                                 _f));
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_POLYNOMIAL_HPP
