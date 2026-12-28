/*******************************************************************************
* djinterp [re_std]                                         common_reference.hpp
*
* common_reference trait:
*   The C++20 generalization of common_type that preserves reference
* qualifiers when they are compatible. Where common_type<int&, int&> gives
* `int` (decayed), common_reference<int&, int&> gives `int&`. Used by
* ranges-style code that needs to express "a reference type compatible
* with both inputs."
*
*   Defined recursively just like common_type:
*     common_reference<>           - no `type` member
*     common_reference<T>          - type = T (no decay)
*     common_reference<T1, T2>     - the 4-bullet chain (see below)
*     common_reference<T1, T2, R...> - recursive on common_reference<...,R>
*
*   THE 4-BULLET CHAIN (binary case):
*     1. If both T1 and T2 are reference types and COMMON-REF(T1, T2) is
*        well-formed, and pointers to what the two refer to convert to one to
*        what it refers to, the result is COMMON-REF(T1, T2).
*     2. Otherwise, if basic_common_reference<remove_cvref<T1>,
*        remove_cvref<T2>, XREF<T1>, XREF<T2>>::type is well-formed, that
*        is the result. (XREF<T> is a qualifier-reapplying alias template.)
*        From C++20 std's basic_common_reference is asked next, which a
*        program may have specialized, and std has for its pair and tuple.
*     3. Otherwise, if COND-RES(T1, T2) is well-formed, that is the result.
*     4. Otherwise, if common_type<T1, T2>::type is well-formed, that is
*        the result.
*     5. Otherwise, no `type` member is defined.
*   Until 2026-12-26 the third and the fourth stood the other way round, so
* that two class types, one of them const, lost the const.
*
*   COMMON-REF(A, B) is itself a 4-case dispatcher on the value categories
* of A and B (LL, RR, LR, RL), implemented as four partial specializations
* of internal::common_ref. The primary common_ref template has no `type`
* member, so non-matching cases SFINAE-fall through to bullet 2.
*
*   COND-RES(X, Y) is the type of `false ? <X-returning-call>() :
* <Y-returning-call>()`, where the call expressions use function-reference
* indirection to preserve the precise value category of X and Y. This is
* not the same as a naive `decltype(false ? declval<X>() : declval<Y>())`
* - declval always returns rvalue references, which would distort the
* conditional-expression result.
*
*   PORTABILITY:
*   Available on C++11 and later, gated on
* RE_STD_LANG_HAS_ALIAS_TEMPLATES (the trait's signature uses
* template-template parameters that take a single type and yield a type -
* that requires alias templates, since the qualifier-applying templates
* are typically alias templates). Standardized in C++20; re_std backports.
*
*   DEPENDENCIES:
*   common_type, basic_common_reference, decay, remove_reference,
* remove_cv, is_reference, is_convertible, void_t, re_std::declval.
*
* HOW TO USE
* ----------
*   Include this header for re_std::common_reference and
* re_std::common_reference_t, part of re_std's <type_traits>; it needs C++11 or
* later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/type_traits/common_reference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_COMMON_REFERENCE_HPP
#define RE_STD_TYPE_TRAITS_COMMON_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if    RE_STD_LANG_IS_CPP11_OR_HIGHER \
    && RE_STD_LANG_HAS_ALIAS_TEMPLATES

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <type_traits>  // basic_common_reference
#endif
// re_std
#include "./add_pointer.hpp"             // add_pointer
#include "./common_type.hpp"             // common_type
#include "./basic_common_reference.hpp"  // basic_common_reference
#include "./remove_reference.hpp"        // remove_reference
#include "./remove_cv.hpp"               // remove_cv
#include "./is_reference.hpp"            // is_reference
#include "./is_convertible.hpp"          // is_convertible
#include "./void_t.hpp"                  // void_t
#include "./enable_if.hpp"               // enable_if
#include "../utility/declval.hpp"        // declval


namespace re_std
{

    // common_reference
    //   trait: primary template - has no `type` member. Defined with
    //          empty body for reliable SFINAE (see common_type.hpp for
    //          the same reasoning).
    template<typename... Ts>
    struct common_reference
    {};

    namespace internal
    {

        // copy_cv
        //   trait: yields To with From's cv-qualifiers applied. From
        //          is expected to be a non-reference type. Used inside
        //          the COMMON-REF LL computation.
        template<typename From,
                 typename To>
        struct copy_cv
        {
            // type
            //   type: To unchanged: From has no cv-qualifier to copy.
            typedef To type;
        };

        // copy_cv<const From, To>
        //   trait: copies const from From onto To.
        template<typename From,
                 typename To>
        struct copy_cv<const From, To>
        {
            // type
            //   type: To with const added.
            typedef const To type;
        };

        // copy_cv<volatile From, To>
        //   trait: copies volatile from From onto To.
        template<typename From,
                 typename To>
        struct copy_cv<volatile From, To>
        {
            // type
            //   type: To with volatile added.
            typedef volatile To type;
        };

        // copy_cv<const volatile From, To>
        //   trait: copies const volatile from From onto To.
        template<typename From,
                 typename To>
        struct copy_cv<const volatile From, To>
        {
            // type
            //   type: To with const volatile added.
            typedef const volatile To type;
        };

        // cond_res
        //   trait: COND-RES(X, Y). Yields the type of the conditional
        //          expression `false ? <X-call>() : <Y-call>()` where
        //          each call expression has the precise value category
        //          and qualification of X / Y. The function-reference
        //          dance (`X(&)()`) is the standard's prescribed way to
        //          obtain such an expression.
        template<typename X,
                 typename Y,
                 typename = void>
        struct cond_res
        {};

        // cond_res<X, Y, void_t<...> >
        //   trait: COND-RES(X, Y) where it exists: the type of false ? X() :
        // Y(), with X and Y as function results.
        template<typename X,
                 typename Y>
        struct cond_res<
            X,
            Y,
            re_std::void_t<decltype(false
                                    ? re_std::declval<X(&)()>()()
                                    : re_std::declval<Y(&)()>()() )> >
        {
            // type
            //   type: the type of the conditional expression on an X and a Y.
            typedef decltype(
                false
                ? re_std::declval<X(&)()>()()
                : re_std::declval<Y(&)()>()() ) type;
        };

        // remove_cvref_local
        //   trait: internal equivalent of C++20's remove_cvref. Used by
        //          the basic_common_reference query at bullet 2. Inlined
        //          here (rather than depending on a public remove_cvref)
        //          because remove_cvref may not yet be ported.
        template<typename T>
        struct remove_cvref_local
        {
            // type
            //   type: T without its reference and its cv-qualifiers.
            typedef typename remove_cv<
                typename remove_reference<T>::type >::type type;
        };

        // xref
        //   trait: qualifier-reapplying template. xref<T>::apply<U>
        //          yields U with T's cv- and reference-qualifiers. For
        //          a non-reference cv-unqualified U.
        template<typename T>
        struct xref
        {
            template<typename U>
            using apply = U;
        };

        // xref<const T>
        //   trait: its apply gives a U with const, as T has, over T's other
        // qualifiers.
        template<typename T>
        struct xref<const T>
        {
            template<typename U>
            using apply = const U;
        };

        // xref<volatile T>
        //   trait: its apply gives a U with volatile, as T has, over T's other
        // qualifiers.
        template<typename T>
        struct xref<volatile T>
        {
            template<typename U>
            using apply = volatile U;
        };

        // xref<const volatile T>
        //   trait: its apply gives a U with const volatile, as T has, over T's
        // other qualifiers.
        template<typename T>
        struct xref<const volatile T>
        {
            template<typename U>
            using apply = const volatile U;
        };

        // xref<T&>
        //   trait: its apply gives a U with an lvalue reference, as T has, over
        // T's other qualifiers.
        template<typename T>
        struct xref<T&>
        {
            template<typename U>
            using apply = typename xref<T>::template apply<U>&;
        };

        // xref<T&&>
        //   trait: its apply gives a U with an rvalue reference, as T has, over
        // T's other qualifiers.
        template<typename T>
        struct xref<T&&>
        {
            template<typename U>
            using apply = typename xref<T>::template apply<U>&&;
        };

        // ----- COMMON-REF(A, B) implementation -----------------------

        // common_ref_LL_inner
        //   trait: shared LL computation. Yields cond_res of the
        //          cv-merged lvalue-reference forms. Has `type` only
        //          when cond_res is well-formed (regardless of whether
        //          that type is a reference). The is_reference check
        //          is applied at the outer common_ref<X&, Y&> spec.
        template<typename X,
                 typename Y,
                 typename = void>
        struct common_ref_LL_inner
        {};

        // common_ref_LL_inner<X, Y, void_t<...> >
        //   trait: the shared lvalue computation, where it exists: COND-RES of
        // COPYCV(Y, X)& and COPYCV(X, Y)&.
        template<typename X,
                 typename Y>
        struct common_ref_LL_inner<
            X,
            Y,
            re_std::void_t<typename cond_res<
                typename copy_cv<Y, X>::type&,
                typename copy_cv<X, Y>::type& >::type> >
        {
            // type
            //   type: COND-RES(COPYCV(Y, X)&, COPYCV(X, Y)&).
            typedef typename cond_res<
                typename copy_cv<Y, X>::type&,
                typename copy_cv<X, Y>::type& >::type type;
        };

        // common_ref
        //   trait: primary; no `type` member. Specializations for the
        //          four reference-pattern cases (LL / RR / LR / RL)
        //          provide `type` when their respective COMMON-REF
        //          rule is well-formed.
        template<typename A,
                 typename B,
                 typename = void>
        struct common_ref
        {};

        // common_ref<X&, Y&, enable_if<...> >
        //   trait: COMMON-REF of two lvalue references: COND-RES(COPYCV(X, Y)&,
        // COPYCV(Y, X)&), only when that is itself a reference.
        template<typename X,
                 typename Y>
        struct common_ref<
            X&,
            Y&,
            typename enable_if<
                is_reference<
                    typename common_ref_LL_inner<X, Y>::type
                    >::value
                >::type>
        {
            // type
            //   type: the lvalue references' common reference.
            typedef typename common_ref_LL_inner<X, Y>::type type;
        };

        // common_ref<X&&, Y&&, enable_if<...> >
        //   trait: COMMON-REF of two rvalue references: C =
        // remove_reference<COMMON-REF(X&, Y&)>::type&&, only when X&& and Y&&
        // both convert to C.
        template<typename X,
                 typename Y>
        struct common_ref<
            X&&,
            Y&&,
            typename enable_if<
                (    is_reference<
                         typename common_ref_LL_inner<X, Y>::type
                         >::value
                  && is_convertible<
                         X&&,
                         typename remove_reference<
                             typename common_ref_LL_inner<X, Y>::type
                             >::type&& >::value
                  && is_convertible<
                         Y&&,
                         typename remove_reference<
                             typename common_ref_LL_inner<X, Y>::type
                             >::type&& >::value )
                >::type>
        {
            // type
            //   type: C, the rvalue reference to the lvalue references' common
            // type.
            typedef typename remove_reference<
                typename common_ref_LL_inner<X, Y>::type
                >::type&& type;
        };

        // common_ref<X&&, Y&, enable_if<...> >
        //   trait: COMMON-REF of an rvalue X&& and an lvalue Y&: D =
        // COMMON-REF(const X&, Y&), only when D is a reference and X&& converts
        // to it.
        template<typename X,
                 typename Y>
        struct common_ref<
            X&&,
            Y&,
            typename enable_if<
                (    is_reference<
                         typename common_ref_LL_inner<const X, Y>::type
                         >::value
                  && is_convertible<
                         X&&,
                         typename common_ref_LL_inner<const X, Y>::type
                         >::value )
                >::type>
        {
            // type
            //   type: D, the common reference of const X& and Y&.
            typedef typename common_ref_LL_inner<const X, Y>::type type;
        };

        // common_ref<X&, Y&&, enable_if<...> >
        //   trait: COMMON-REF of an lvalue X& and an rvalue Y&&: the mirror of
        // the case above, COMMON-REF(Y&&, X&).
        template<typename X,
                 typename Y>
        struct common_ref<
            X&,
            Y&&,
            typename enable_if<
                (    is_reference<
                         typename common_ref_LL_inner<const Y, X>::type
                         >::value
                  && is_convertible<
                         Y&&,
                         typename common_ref_LL_inner<const Y, X>::type
                         >::value )
                >::type>
            : common_ref<Y&&, X&>
        {};

        // ----- 4-bullet fallback chain -------------------------------

        // common_reference_sub1
        //   trait: bullet 1 - COMMON-REF if well-formed.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_sub1
        {};

        // common_reference_sub1<T1, T2, void_t<...> >
        //   trait: step 1, where it applies: both are references with a
        // COMMON-REF, to whose object what they refer to converts by its
        // address too: not by a conversion that gives a reference of its own.
        template<typename T1,
                 typename T2>
        struct common_reference_sub1<
            T1, T2,
            typename enable_if<
                ( (is_convertible<
                       typename add_pointer<T1>::type,
                       typename add_pointer<
                           typename common_ref<T1, T2>::type>::type>::value) &&
                  (is_convertible<
                       typename add_pointer<T2>::type,
                       typename add_pointer<
                           typename common_ref<T1, T2>::type>::type>::value) )
                >::type>
        {
            // type
            //   type: COMMON-REF(T1, T2).
            typedef typename common_ref<T1, T2>::type type;
        };

        // common_reference_sub2
        //   trait: bullet 2 - basic_common_reference query.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_sub2
        {};

        // common_reference_sub2<T1, T2, void_t<...> >
        //   trait: step 2, where it applies: basic_common_reference, as a user
        // may specialize it, gives a type.
        template<typename T1,
                 typename T2>
        struct common_reference_sub2<
            T1, T2,
            re_std::void_t<typename basic_common_reference<
                typename remove_cvref_local<T1>::type,
                typename remove_cvref_local<T2>::type,
                xref<T1>::template apply,
                xref<T2>::template apply >::type> >
        {
            // type
            //   type: basic_common_reference's type for the two, their
            // qualifiers passed as templates.
            typedef typename basic_common_reference<
                typename remove_cvref_local<T1>::type,
                typename remove_cvref_local<T2>::type,
                xref<T1>::template apply,
                xref<T2>::template apply >::type type;
        };

        // common_reference_told_std
        //   trait: bullet 2 - the same query of std's trait, which has no
        // answer below C++20.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_told_std
        {};

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            // common_reference_told_std<T1, T2, void_t<...> >
            //   trait: what a program, or std itself, told std's trait.
            template<typename T1,
                     typename T2>
            struct common_reference_told_std<
                T1, T2,
                re_std::void_t<typename std::basic_common_reference<
                    typename remove_cvref_local<T1>::type,
                    typename remove_cvref_local<T2>::type,
                    xref<T1>::template apply,
                    xref<T2>::template apply >::type> >
            {
                // type
                //   type: std::basic_common_reference's type for the two.
                typedef typename std::basic_common_reference<
                    typename remove_cvref_local<T1>::type,
                    typename remove_cvref_local<T2>::type,
                    xref<T1>::template apply,
                    xref<T2>::template apply >::type type;
            };
        #endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

        // common_reference_sub3
        //   trait: bullet 3 - COND-RES.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_sub3
        {};

        // common_reference_sub3<T1, T2, void_t<...> >
        //   trait: step 3, where it applies: COND-RES(T1, T2) exists.
        template<typename T1,
                 typename T2>
        struct common_reference_sub3<
            T1, T2,
            re_std::void_t<typename cond_res<T1, T2>::type> >
        {
            // type
            //   type: COND-RES(T1, T2).
            typedef typename cond_res<T1, T2>::type type;
        };

        // common_reference_sub4
        //   trait: bullet 4 - common_type fallback.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_sub4
        {};

        // common_reference_sub4<T1, T2, void_t<...> >
        //   trait: step 4, where it applies: the two have a common_type.
        template<typename T1,
                 typename T2>
        struct common_reference_sub4<
            T1, T2,
            re_std::void_t<typename common_type<T1, T2>::type> >
        {
            // type
            //   type: common_type<T1, T2>::type.
            typedef typename common_type<T1, T2>::type type;
        };

        // common_reference_2_4
        //   trait: chain link 4: step 4, reached when step 3 gives nothing.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_2_4
            : common_reference_sub4<T1, T2>
        {};

        // common_reference_2_4<T1, T2, void_t<...> >
        //   trait: chain link 4 where step 3 applies: its type.
        template<typename T1,
                 typename T2>
        struct common_reference_2_4<
            T1, T2,
            re_std::void_t<typename common_reference_sub3<T1, T2>::type> >
            : common_reference_sub3<T1, T2>
        {};

        // common_reference_2_std
        //   trait: chain link 3a: link 4, reached when std's trait says
        // nothing.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_2_std
            : common_reference_2_4<T1, T2>
        {};

        // common_reference_2_std<T1, T2, void_t<...> >
        //   trait: chain link 3a where it says something: that.
        template<typename T1,
                 typename T2>
        struct common_reference_2_std<
            T1, T2,
            re_std::void_t<typename common_reference_told_std<T1, T2>::type> >
            : common_reference_told_std<T1, T2>
        {};

        // common_reference_2_3
        //   trait: chain link 3: link 3a, reached when step 2 gives nothing.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_2_3
            : common_reference_2_std<T1, T2>
        {};

        // common_reference_2_3<T1, T2, void_t<...> >
        //   trait: chain link 3 where step 2 applies: its type.
        template<typename T1,
                 typename T2>
        struct common_reference_2_3<
            T1, T2,
            re_std::void_t<typename common_reference_sub2<T1, T2>::type> >
            : common_reference_sub2<T1, T2>
        {};

        // common_reference_2_2
        //   trait: chain link 2: link 3, reached when step 1 gives nothing.
        template<typename T1,
                 typename T2,
                 typename = void>
        struct common_reference_2_2
            : common_reference_2_3<T1, T2>
        {};

        // common_reference_2_2<T1, T2, void_t<...> >
        //   trait: chain link 2 where step 1 applies: its type.
        template<typename T1,
                 typename T2>
        struct common_reference_2_2<
            T1, T2,
            re_std::void_t<typename common_reference_sub1<T1, T2>::type> >
            : common_reference_sub1<T1, T2>
        {};

        // common_reference_n_impl
        //   trait: SFINAE-friendly recursive case for n >= 3 args.
        //          Mirrors common_type_n_impl in shape.
        template<typename Void,
                 typename CR,
                 typename... Rest>
        struct common_reference_n_impl
        {};

        // common_reference_n_impl<void_t<...>, CR, Rest...>
        //   trait: the common reference of three or more: of the first two's,
        // where it exists, with the rest.
        template<typename CR,
                 typename... Rest>
        struct common_reference_n_impl<
            re_std::void_t<typename CR::type>,
            CR,
            Rest...>
            : common_reference<typename CR::type, Rest...>
        {};

    }  // internal

    // common_reference<T>
    //   trait: 1-arg case; type = T (no decay).
    template<typename T>
    struct common_reference<T>
    {
        // type
        //   type: T itself: the common reference of one type.
        typedef T type;
    };

    // common_reference<T1, T2>
    //   trait: binary case; runs the 4-bullet fallback chain.
    template<typename T1,
             typename T2>
    struct common_reference<T1, T2>
        : internal::common_reference_2_2<T1, T2>
    {};

    // common_reference<T1, T2, R...>
    //   trait: n-arg case (n >= 3 by partial ordering).
    template<typename T1,
             typename T2,
             typename... R>
    struct common_reference<T1, T2, R...>
        : internal::common_reference_n_impl<
              void,
              common_reference<T1, T2>,
              R... >
    {};

    // common_reference_t
    //   alias: type alias for the trait. Always available because the
    //          enclosing file is gated on alias-templates support.
    template<typename... Ts>
    using common_reference_t = typename common_reference<Ts...>::type;

}  // re_std

#endif  // CPP11+ && ALIAS_TEMPLATES


#endif  // RE_STD_TYPE_TRAITS_COMMON_REFERENCE_HPP
