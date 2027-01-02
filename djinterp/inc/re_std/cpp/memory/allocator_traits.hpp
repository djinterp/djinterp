/*******************************************************************************
* djinterp [re_std]                                         allocator_traits.hpp
*
* uniform allocator interface:
*   allocator_traits<Alloc> normalises an allocator type so that
* container code can speak one vocabulary regardless of which optional
* members the allocator chose to define. Every member type and every
* static function in this trait has a fallback for when the underlying
* allocator omits the corresponding member.
*
* member-type fallbacks:
*   pointer                  A::pointer            else value_type*
*   const_pointer            A::const_pointer      else
*                              pointer_traits<pointer>::rebind<const value_type>
*   void_pointer             A::void_pointer       else
*                              pointer_traits<pointer>::rebind<void>
*   const_void_pointer       A::const_void_pointer else
*                              pointer_traits<pointer>::rebind<const void>
*   difference_type          A::difference_type    else
*                              pointer_traits<pointer>::difference_type
*   size_type                A::size_type          else
*                              make_unsigned<difference_type>
*   propagate_on_container_*  A::p_o_c_*            else false_type
*   is_always_equal          A::is_always_equal    else is_empty<A>
*   rebind_alloc<U>         A::rebind<U>::other  else head-substitution
*
* static-function fallbacks:
*   allocate(a, n)           a.allocate(n)
*   allocate(a, n, hint)     a.allocate(n, hint) if defined
*                              else a.allocate(n)
*   allocate_at_least(a, n)  a.allocate_at_least(n) if defined
*                              else a.allocate(n), for n
*   deallocate(a, p, n)      a.deallocate(p, n)
*   construct(a, p, args...) a.construct(p, args...) if defined
*                              else ::new ((void*)p) U(args...)
*                              (or re_std::construct_at on C++20+)
*   destroy(a, p)            a.destroy(p) if defined
*                              else re_std::destroy_at(p)
*   max_size(a)              a.max_size() if defined
*                              else (size_type)-1 / sizeof(value_type)
*   select_on_container_copy_construction(a)
*                            a.select_on_container_copy_construction()
*                            if defined, else returns a.
*
* C++11+ floor:
*   The detection idiom uses void_t + decltype(declval<A>().X(...)).
*   None of those is available pre-C++11, so the entire header is
*   gated. Code that needs allocator_traits on C++98 must do allocator
*   member calls directly.
*
*   allocate_at_least is C++23's, and here with the rest from C++11 on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::allocator_traits, re_std::rebind_alloc and
* re_std::rebind_traits, part of re_std's <memory>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/memory/allocator_traits.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.01
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATOR_TRAITS_HPP
#define RE_STD_MEMORY_ALLOCATOR_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include <cstddef>                               // size_t
    #include "./allocation_result.hpp"               // allocation_result
    #include "./pointer_traits.hpp"                  // pointer_traits
    #include "./destroy_at.hpp"                      // destroy_at
    #include "../type_traits/integral_constant.hpp"  // integral_constant
    #include "../type_traits/void_t.hpp"             // void_t
    #include "../type_traits/enable_if.hpp"          // enable_if
    #include "../type_traits/is_empty.hpp"           // is_empty
    #include "../type_traits/make_unsigned.hpp"      // make_unsigned
    #include "../utility/declval.hpp"                // declval
    #include "../utility/forward.hpp"                // forward

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        #include "./construct_at.hpp"  // construct_at
    #elif RE_STD_HAS_HEADER_NEW
        // std
        #include <new>  // placement new
    #endif


namespace re_std
{

// =============================================================================
// internal: member-type detection
// =============================================================================

namespace internal
{

    // ---------- pointer ----------
    //   A::pointer if defined, else A::value_type*.

    // alloc_pointer
    //   trait: pointer: A::value_type*, where A has no pointer of its own.
    template<typename A,
             typename = void>
    struct alloc_pointer
    {
        // type
        //   type: A::value_type*.
        typedef typename A::value_type* type;
    };

    // alloc_pointer<A, void_t<...> >
    //   trait: pointer: A's own pointer.
    template<typename A>
    struct alloc_pointer
    <
        A,
        void_t<typename A::pointer>
    >
    {
        // type
        //   type: A::pointer.
        typedef typename A::pointer type;
    };

    // ---------- const_pointer ----------
    //   A::const_pointer if defined, else
    //   pointer_traits<pointer>::rebind<const value_type>.

    // alloc_const_pointer
    //   trait: const_pointer: pointer rebound to const A::value_type, where A
    // has no const_pointer of its own.
    template<typename A,
             typename Ptr,
             typename = void>
    struct alloc_const_pointer
    {
        // type
        //   type: pointer rebound to const A::value_type.
        typedef typename pointer_traits<Ptr>
            ::template rebind<const typename A::value_type> type;
    };

    // alloc_const_pointer<A, Ptr, void_t<...> >
    //   trait: const_pointer: A's own const_pointer.
    template<typename A,
             typename Ptr>
    struct alloc_const_pointer
    <
        A,
        Ptr,
        void_t<typename A::const_pointer>
    >
    {
        // type
        //   type: A::const_pointer.
        typedef typename A::const_pointer type;
    };

    // ---------- void_pointer ----------

    // alloc_void_pointer
    //   trait: void_pointer: pointer rebound to void, where A has no
    // void_pointer of its own.
    template<typename A,
             typename Ptr,
             typename = void>
    struct alloc_void_pointer
    {
        // type
        //   type: pointer rebound to void.
        typedef typename pointer_traits<Ptr>::template rebind<void> type;
    };

    // alloc_void_pointer<A, Ptr, void_t<...> >
    //   trait: void_pointer: A's own void_pointer.
    template<typename A,
             typename Ptr>
    struct alloc_void_pointer
    <
        A,
        Ptr,
        void_t<typename A::void_pointer>
    >
    {
        // type
        //   type: A::void_pointer.
        typedef typename A::void_pointer type;
    };

    // ---------- const_void_pointer ----------

    // alloc_const_void_pointer
    //   trait: const_void_pointer: pointer rebound to const void, where A has
    // no const_void_pointer of its own.
    template<typename A,
             typename Ptr,
             typename = void>
    struct alloc_const_void_pointer
    {
        // type
        //   type: pointer rebound to const void.
        typedef typename pointer_traits<Ptr>::template rebind<const void> type;
    };

    // alloc_const_void_pointer<A, Ptr, void_t<...> >
    //   trait: const_void_pointer: A's own const_void_pointer.
    template<typename A,
             typename Ptr>
    struct alloc_const_void_pointer
    <
        A,
        Ptr,
        void_t<typename A::const_void_pointer>
    >
    {
        // type
        //   type: A::const_void_pointer.
        typedef typename A::const_void_pointer type;
    };

    // ---------- difference_type ----------

    // alloc_difference_type
    //   trait: difference_type: pointer's difference_type, where A has no
    // difference_type of its own.
    template<typename A,
             typename Ptr,
             typename = void>
    struct alloc_difference_type
    {
        // type
        //   type: pointer's difference_type.
        typedef typename pointer_traits<Ptr>::difference_type type;
    };

    // alloc_difference_type<A, Ptr, void_t<...> >
    //   trait: difference_type: A's own difference_type.
    template<typename A,
             typename Ptr>
    struct alloc_difference_type
    <
        A,
        Ptr,
        void_t<typename A::difference_type>
    >
    {
        // type
        //   type: A::difference_type.
        typedef typename A::difference_type type;
    };

    // ---------- size_type ----------
    //   A::size_type if defined, else make_unsigned<difference_type>.

    // alloc_size_type
    //   trait: size_type: the unsigned form of difference_type, where A has no
    // size_type of its own.
    template<typename A,
             typename Diff,
             typename = void>
    struct alloc_size_type
    {
        // type
        //   type: the unsigned form of difference_type.
        typedef typename make_unsigned<Diff>::type type;
    };

    // alloc_size_type<A, Diff, void_t<...> >
    //   trait: size_type: A's own size_type.
    template<typename A,
             typename Diff>
    struct alloc_size_type
    <
        A,
        Diff,
        void_t<typename A::size_type>
    >
    {
        // type
        //   type: A::size_type.
        typedef typename A::size_type type;
    };

    // ---------- propagate_on_container_copy_assignment ----------

    // alloc_pocca
    //   trait: propagate_on_container_copy_assignment: false_type, where A has
    // no propagate_on_container_copy_assignment of its own.
    template<typename A,
             typename = void>
    struct alloc_pocca
    {
        // type
        //   type: false_type.
        typedef false_type type;
    };

    // alloc_pocca<A, void_t<...> >
    //   trait: propagate_on_container_copy_assignment: A's own
    // propagate_on_container_copy_assignment.
    template<typename A>
    struct alloc_pocca
    <
        A,
        void_t
        <
            typename A::propagate_on_container_copy_assignment
        >
    >
    {
        // type
        //   type: A::propagate_on_container_copy_assignment.
        typedef typename A::propagate_on_container_copy_assignment type;
    };

    // ---------- propagate_on_container_move_assignment ----------

    // alloc_pocma
    //   trait: propagate_on_container_move_assignment: false_type, where A has
    // no propagate_on_container_move_assignment of its own.
    template<typename A,
             typename = void>
    struct alloc_pocma
    {
        // type
        //   type: false_type.
        typedef false_type type;
    };

    // alloc_pocma<A, void_t<...> >
    //   trait: propagate_on_container_move_assignment: A's own
    // propagate_on_container_move_assignment.
    template<typename A>
    struct alloc_pocma
    <
        A,
        void_t
        <
            typename A::propagate_on_container_move_assignment
        >
    >
    {
        // type
        //   type: A::propagate_on_container_move_assignment.
        typedef typename A::propagate_on_container_move_assignment type;
    };

    // ---------- propagate_on_container_swap ----------

    // alloc_pocs
    //   trait: propagate_on_container_swap: false_type, where A has no
    // propagate_on_container_swap of its own.
    template<typename A,
             typename = void>
    struct alloc_pocs
    {
        // type
        //   type: false_type.
        typedef false_type type;
    };

    // alloc_pocs<A, void_t<...> >
    //   trait: propagate_on_container_swap: A's own
    // propagate_on_container_swap.
    template<typename A>
    struct alloc_pocs
    <
        A,
        void_t<typename A::propagate_on_container_swap>
    >
    {
        // type
        //   type: A::propagate_on_container_swap.
        typedef typename A::propagate_on_container_swap type;
    };

    // ---------- is_always_equal ----------
    //   A::is_always_equal if defined, else is_empty<A>. The is_empty
    //   fallback was added by C++17 and matches the standard's
    //   default rule.

    // alloc_is_always_equal
    //   trait: is_always_equal: is_empty<A>, where A has no is_always_equal of
    // its own.
    template<typename A,
             typename = void>
    struct alloc_is_always_equal
    {
        // type
        //   type: is_empty<A>.
        typedef typename is_empty<A>::type type;
    };

    // alloc_is_always_equal<A, void_t<...> >
    //   trait: is_always_equal: A's own is_always_equal.
    template<typename A>
    struct alloc_is_always_equal
    <
        A,
        void_t<typename A::is_always_equal>
    >
    {
        // type
        //   type: A::is_always_equal.
        typedef typename A::is_always_equal type;
    };

    // ---------- rebind_alloc ----------
    //   A::rebind<U>::other if defined, else replace A's first
    //   template argument with U.

    // alloc_rebind_substituted
    //   trait: rebind by substitution, where A has no rebind: nothing, unless A
    // is a template.
    template<typename A,
             typename U,
             typename = void>
    struct alloc_rebind_substituted
    {
        // primary: ill-formed if A is not a class template specialisation.
        // The pattern below catches the common case.
    };

    // alloc_rebind_substituted<Tmpl<Head, Tail...>, U>
    //   trait: rebind by substitution: Tmpl<Head, Tail...> becomes Tmpl<U,
    // Tail...>.
    template<template<typename, typename...> class Tmpl,
             typename Head,
             typename... Tail,
             typename U>
    struct alloc_rebind_substituted<Tmpl<Head, Tail...>, U>
    {
        // type
        //   type: Tmpl<U, Tail...>.
        typedef Tmpl<U, Tail...> type;
    };

    // alloc_rebind
    //   trait: A rebound to U: by substitution, where A has no rebind member.
    template<typename A,
             typename U,
             typename = void>
    struct alloc_rebind
        : alloc_rebind_substituted<A, U>
    {
    };

    // alloc_rebind<A, U, void_t<...> >
    //   trait: A rebound to U: A's own rebind<U>::other.
    template<typename A,
             typename U>
    struct alloc_rebind
    <
        A,
        U,
        void_t
        <
            typename A::template rebind<U>::other
        >
    >
    {
        // type
        //   type: A::rebind<U>::other.
        typedef typename A::template rebind<U>::other type;
    };

}  // internal
// =============================================================================
// internal: static-function detection
// =============================================================================

namespace internal
{

    // ---------- has a.allocate_at_least(n) ----------

    // has_allocate_at_least
    //   trait: false: A has none.
    template<typename A,
             typename Size,
             typename = void>
    struct has_allocate_at_least
        : false_type
    {};

    // has_allocate_at_least<A, Size, void_t<...> >
    //   trait: true: it has one.
    template<typename A,
             typename Size>
    struct has_allocate_at_least
    <
        A,
        Size,
        void_t<decltype(re_std::declval<A&>().allocate_at_least(
            re_std::declval<Size>()))>
    >
        : true_type
    {};

    // ---------- has a.allocate(n, hint) ----------

    // has_allocate_hint
    //   trait: false: A has no allocate taking a hint.
    template<typename A,
             typename Size,
             typename CVPtr,
             typename = void>
    struct has_allocate_hint
        : false_type
    {
    };

    // has_allocate_hint<A, Size, CVPtr, void_t<...> >
    //   trait: true: A has an allocate taking a hint.
    template<typename A,
             typename Size,
             typename CVPtr>
    struct has_allocate_hint
    <
        A, Size, CVPtr,
        void_t
        <
            decltype
            (
                re_std::declval<A&>().allocate
                (
                    re_std::declval<Size>(),
                    re_std::declval<CVPtr>()
                )
            )
        >
    >
        : true_type
    {
    };

    // ---------- has a.construct(p, args...) ----------
    //
    //   We use the "auto test(int) -> decltype(...)" trick rather than
    //   void_t because parameter packs sit awkwardly inside the
    //   default-template-arg substitution.

    // has_member_construct
    //   trait: whether A has a construct member callable with a P and Args....
    template<typename A,
             typename P,
             typename... Args>
    struct has_member_construct
    {
    private:
        /**
         * @brief Chosen when a.construct(p, args...) is well-formed.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return true_type, by type only.
         */
        template<typename A1,
                 typename P1,
                 typename... A1rgs>
        static
        auto m_try_call(
            int
        ) -> decltype
             (
                 (void)re_std::declval<A1&>().construct
                 (
                     re_std::declval<P1>(),
                     re_std::declval<A1rgs>()...
                 ),
                 true_type()
             );

        /**
         * @brief Chosen otherwise: the ellipsis loses to any match.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return false_type, by type only.
         */
        template<typename,
                 typename,
                 typename...>
        static
        false_type m_try_call(
            ...
        );

    public:
        // type
        //   type: true_type when the call is well-formed, else false_type.
        typedef decltype(m_try_call<A, P, Args...>(0)) type;
        static const bool value = type::value;
    };

    // ---------- has a.destroy(p) ----------

    // has_member_destroy
    //   trait: false: A has no destroy member for a P.
    template<typename A,
             typename P,
             typename = void>
    struct has_member_destroy
        : false_type
    {
    };

    // has_member_destroy<A, P, void_t<...> >
    //   trait: true: A has a destroy member for a P.
    template<typename A,
             typename P>
    struct has_member_destroy
    <
        A, P,
        void_t
        <
            decltype(re_std::declval<A&>().destroy(re_std::declval<P>()))
        >
    >
        : true_type
    {
    };

    // ---------- has a.max_size() ----------

    // has_member_max_size
    //   trait: false: A has no max_size member.
    template<typename A,
             typename = void>
    struct has_member_max_size
        : false_type
    {
    };

    // has_member_max_size<A, void_t<...> >
    //   trait: true: A has a max_size member.
    template<typename A>
    struct has_member_max_size
    <
        A,
        void_t
        <
            decltype(re_std::declval<const A&>().max_size())
        >
    >
        : true_type
    {
    };

    // ---------- has a.select_on_container_copy_construction() ----------

    // has_member_socc
    //   trait: false: A has no select_on_container_copy_construction member.
    template<typename A,
             typename = void>
    struct has_member_socc
        : false_type
    {
    };

    // has_member_socc<A, void_t<...> >
    //   trait: true: A has a select_on_container_copy_construction member.
    template<typename A>
    struct has_member_socc
    <
        A,
        void_t
        <
            decltype
            (
                re_std::declval<const A&>()
                    .select_on_container_copy_construction()
            )
        >
    >
        : true_type
    {
    };

}  // internal
// =============================================================================
// internal: dispatchers for max_size and select_on_container_copy_construction
//
// These live outside the class because they need full template-argument
// freedom (size_type and value_type are not in scope at namespace level
// otherwise) and they should not be part of the public allocator_traits
// surface.
// =============================================================================

namespace internal
{

    // ---------- max_size dispatch ----------

    /**
     * @brief Returns the allocator's own max_size(), where it has one.
     *
     * @param[in] _a  the allocator.
     * @return _a.max_size().
     */
    template<typename SizeType, typename ValueType, typename A>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        has_member_max_size<A>::value,
        SizeType
    >::type
    alloc_max_size_dispatch(const A& _a, int)
    {
        return static_cast<SizeType>(_a.max_size());
    }

    /**
     * @brief Returns the largest count C++17's wording allows, where the
     *        allocator has no max_size().
     *
     * @return SizeType(-1) / sizeof(ValueType), SizeType being unsigned.
     */
    template<typename SizeType, typename ValueType, typename A>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        !has_member_max_size<A>::value,
        SizeType
    >::type
    alloc_max_size_dispatch(const A&, ...)
    {
        // fallback formula matches the C++17 wording. size_type is
        // required to be unsigned, so (size_type)-1 is its max.
        return static_cast<SizeType>(-1) / sizeof(ValueType);
    }

    // ---------- select_on_container_copy_construction dispatch ----------

    /**
     * @brief Asks the allocator what a copied container should use, where it
     *        says.
     *
     * @param[in] _a  the allocator.
     * @return _a.select_on_container_copy_construction().
     */
    template<typename A>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        has_member_socc<A>::value,
        A
    >::type
    alloc_socc_dispatch(const A& _a, int)
    {
        return _a.select_on_container_copy_construction();
    }

    /**
     * @brief Copies the allocator, where it has no
     *        select_on_container_copy_construction().
     *
     * @param[in] _a  the allocator.
     * @return _a.
     */
    template<typename A>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        !has_member_socc<A>::value,
        A
    >::type
    alloc_socc_dispatch(const A& _a, ...)
    {
        return _a;
    }

}  // internal
// NOTE: this block must precede allocator_traits: the member functions below
// name internal::alloc_*_dispatch through a qualified-id whose nested-name-
// specifier does not depend on a template parameter, so it is looked up at
// template DEFINITION time, not at instantiation.

// =============================================================================
// allocator_traits
// =============================================================================

// allocator_traits<Alloc>
//   class: uniform allocator interface. All members and all static
//          functions have detection-with-fallback semantics.
template<typename Alloc>
struct allocator_traits
{
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // allocator_type
    //   type: Alloc, the allocator described.
    typedef Alloc allocator_type;

    // value_type
    //   type: Alloc::value_type, the type allocated.
    typedef typename Alloc::value_type value_type;

    // pointer
    //   type: Alloc::pointer, else value_type*.
    typedef typename internal::alloc_pointer<Alloc>::type
        pointer;

    // const_pointer
    //   type: Alloc::const_pointer, else pointer rebound to const value_type.
    typedef typename internal::alloc_const_pointer<Alloc, pointer>::type
        const_pointer;

    // void_pointer
    //   type: Alloc::void_pointer, else pointer rebound to void.
    typedef typename internal::alloc_void_pointer<Alloc, pointer>::type
        void_pointer;

    // const_void_pointer
    //   type: Alloc::const_void_pointer, else pointer rebound to const void.
    typedef typename internal::alloc_const_void_pointer<Alloc, pointer>::type
        const_void_pointer;

    // difference_type
    //   type: Alloc::difference_type, else pointer's difference_type.
    typedef typename internal::alloc_difference_type<Alloc, pointer>::type
        difference_type;

    // size_type
    //   type: Alloc::size_type, else the unsigned form of difference_type.
    typedef typename internal::alloc_size_type<Alloc, difference_type>::type
        size_type;

    // propagate_on_container_copy_assignment
    //   type: Alloc's own, else false_type: whether copy assignment takes the
    // source's allocator.
    typedef typename internal::alloc_pocca<Alloc>::type
        propagate_on_container_copy_assignment;

    // propagate_on_container_move_assignment
    //   type: Alloc's own, else false_type: whether move assignment takes the
    // source's allocator.
    typedef typename internal::alloc_pocma<Alloc>::type
        propagate_on_container_move_assignment;

    // propagate_on_container_swap
    //   type: Alloc's own, else false_type: whether swap exchanges the
    // allocators.
    typedef typename internal::alloc_pocs<Alloc>::type
        propagate_on_container_swap;

    // is_always_equal
    //   type: Alloc's own, else whether Alloc is empty: whether any two compare
    // equal.
    typedef typename internal::alloc_is_always_equal<Alloc>::type
        is_always_equal;

    // rebind_alloc / rebind_traits  (require alias templates)
    #if RE_STD_LANG_HAS_ALIAS_TEMPLATES
        template<typename U>
        using rebind_alloc =
            typename internal::alloc_rebind<Alloc, U>::type;

        template<typename U>
        using rebind_traits = allocator_traits<rebind_alloc<U> >;
    #endif

    // -------------------------------------------------------------------------
    // allocate
    // -------------------------------------------------------------------------

    /**
     * @brief Allocates storage for _n objects through _a.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _n  how many.
     * @return _a.allocate(_n).
     */
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    pointer allocate(Alloc& _a, size_type _n)
    {
        return _a.allocate(_n);
    }

    // allocate(a, n, hint) — try a.allocate(n, hint), else a.allocate(n).

    /**
     * @brief Allocates storage for _n objects through _a, passing _hint where
     *        the allocator takes one.
     *
     * @param[in,out] _a     the allocator.
     * @param[in]     _n     how many.
     * @param[in]     _hint  a nearby address.
     * @return _a.allocate(_n, _hint).
     */
    template<typename A>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        internal::has_allocate_hint<A, size_type, const_void_pointer>::value,
        pointer
    >::type
    allocate(A& _a, size_type _n, const_void_pointer _hint)
    {
        return _a.allocate(_n,
                           _hint);
    }

    /**
     * @brief Allocates storage for _n objects through _a, dropping the hint the
     *        allocator cannot take.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _n  how many.
     * @return _a.allocate(_n).
     */
    template<typename A>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        !internal::has_allocate_hint<A, size_type, const_void_pointer>::value,
        pointer
    >::type
    allocate(A& _a, size_type _n, const_void_pointer)
    {
        return _a.allocate(_n);
    }

    // -------------------------------------------------------------------------
    // allocate_at_least(a, n) - a.allocate_at_least(n), else a.allocate(n).

    /**
     * @brief Allocates storage for _n objects at least through _a, which says
     *        for how many it is.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _n  how many at least.
     * @return the storage, and the count to deallocate it with.
     */
    template<typename A>
    static
    RE_STD_CONSTEXPR_CPP20
    typename enable_if
    <
        internal::has_allocate_at_least<A, size_type>::value,
        allocation_result<pointer, size_type>
    >::type
    allocate_at_least(A& _a, size_type _n)
    {
        return _a.allocate_at_least(_n);
    }

    /**
     * @brief Allocates storage for _n objects through _a, which has no way to
     *        give more.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _n  how many.
     * @return _a.allocate(_n), and _n.
     */
    template<typename A>
    static
    RE_STD_CONSTEXPR_CPP20
    typename enable_if
    <
        !internal::has_allocate_at_least<A, size_type>::value,
        allocation_result<pointer, size_type>
    >::type
    allocate_at_least(A& _a, size_type _n)
    {
        const allocation_result<pointer, size_type> out = { _a.allocate(_n),
                                                            _n };

        return out;
    }

    // deallocate
    // -------------------------------------------------------------------------

    /**
     * @brief Gives storage back through _a.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _p  the storage.
     * @param[in]     _n  the count it was allocated for.
     */
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    void deallocate(Alloc& _a, pointer _p, size_type _n)
    {
        _a.deallocate(_p,
                      _n);
    }

    // -------------------------------------------------------------------------
    // construct
    // -------------------------------------------------------------------------

    // two overloads, dispatched on whether Alloc has a member construct.
    //
    // The fallback is `::new((void*)p) U(args...)` on C++11..C++17 and
    // `re_std::construct_at(p, args...)` on C++20+. The C++20 standard
    // mandated the construct_at form so that constexpr-allocator code
    // can trace through allocator_traits without hitting a non-
    // constexpr placement-new expression.

    /**
     * @brief Builds a U at _p through the allocator's own construct.
     *
     * @param[in,out] _a     the allocator.
     * @param[in]     _p     the storage.
     * @param[in]     _args  the arguments, forwarded.
     */
    template<typename U, typename... Args>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        internal::has_member_construct<Alloc, U*, Args...>::value,
        void
    >::type
    construct(Alloc& _a, U* _p, Args&&... _args)
    {
        _a.construct(_p,
                     re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Builds a U at _p where the allocator has no construct:
     *        construct_at from C++20, placement new before.
     *
     * @param[in] _p     the storage.
     * @param[in] _args  the arguments, forwarded.
     */
    template<typename U, typename... Args>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        !internal::has_member_construct<Alloc, U*, Args...>::value,
        void
    >::type
    construct(Alloc&, U* _p, Args&&... _args)
    {
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            re_std::construct_at(_p,
                                 re_std::forward<Args>(_args)...);
        #else
            ::new (static_cast<void*>(_p))
                U(re_std::forward<Args>(_args)...);
        #endif
    }

    // -------------------------------------------------------------------------
    // destroy
    // -------------------------------------------------------------------------

    /**
     * @brief Destroys the U at _p through the allocator's own destroy.
     *
     * @param[in,out] _a  the allocator.
     * @param[in]     _p  the object.
     */
    template<typename U>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        internal::has_member_destroy<Alloc, U*>::value,
        void
    >::type
    destroy(Alloc& _a, U* _p)
    {
        _a.destroy(_p);
    }

    /**
     * @brief Destroys the U at _p where the allocator has no destroy:
     *        destroy_at.
     *
     * @param[in] _p  the object.
     */
    template<typename U>
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    typename enable_if
    <
        !internal::has_member_destroy<Alloc, U*>::value,
        void
    >::type
    destroy(Alloc&, U* _p)
    {
        re_std::destroy_at(_p);
    }

    // -------------------------------------------------------------------------
    // max_size  /  select_on_container_copy_construction
    //
    // Both have detect-or-fallback semantics. The dispatchers live in
    // internal:: (below) so they don't leak through the public surface
    // of allocator_traits.
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the largest count _a can allocate: its own max_size(),
     *        else C++17's formula.
     *
     * @param[in] _a  the allocator.
     * @return the count.
     */
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    size_type max_size(const Alloc& _a) RE_STD_NOEXCEPT
    {
        return internal::alloc_max_size_dispatch<size_type, value_type>
                   (_a, 0);
    }

    /**
     * @brief Returns the allocator a copied container should use: the
     *        allocator's choice, else a copy.
     *
     * @param[in] _a  the allocator.
     * @return that allocator.
     */
    static
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr
    #endif
    Alloc select_on_container_copy_construction(const Alloc& _a)
    {
        return internal::alloc_socc_dispatch(_a,
                                             0);
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_ALLOCATOR_TRAITS_HPP
