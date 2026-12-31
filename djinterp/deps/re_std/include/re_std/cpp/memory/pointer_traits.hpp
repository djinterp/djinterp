/*******************************************************************************
* re_std [memory]                                             pointer_traits.hpp
*
* uniform interface for pointer-like types:
*   pointer_traits<Ptr> exposes a fixed set of typedefs and the
* pointer_to() static member, regardless of whether Ptr is a raw
* pointer or a fancy pointer (boost::interprocess::offset_ptr,
* shared memory pointers, GC handles, etc.). It is the customisation
* point that allocator_traits and the smart-pointer family route
* through.
*
* primary template detection:
*   element_type     = Ptr::element_type if defined, else the first
*                      template argument extracted from Ptr.
*   difference_type  = Ptr::difference_type if defined, else
*                      ptrdiff_t.
*   rebind<U>       = Ptr::template rebind<U> if defined, else
*                      template-arg substitution on Ptr.
*   pointer_to(_r)   = Ptr::pointer_to(_r) (no fallback; if Ptr
*                      lacks it, the call is ill-formed).
*
* raw pointer specialisation pointer_traits<T*>:
*   element_type     = T
*   difference_type  = ptrdiff_t
*   rebind<U>       = U*
*   pointer_to(_r)   = re_std::addressof(_r), constexpr.
*
* C++11+ floor:
*   The primary template needs alias templates (rebind), variadic
* templates (extracting the head template arg), and SFINAE on member
* types (void_t). All three are C++11. On C++98/03 the header is empty;
* code that needs pointer_traits must itself be gated on
* RE_STD_LANG_IS_CPP11_OR_HIGHER.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pointer_traits, part of re_std's <memory>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/memory/pointer_traits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_MEMORY_POINTER_TRAITS_HPP
#define RE_STD_MEMORY_POINTER_TRAITS_HPP 1

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./addressof.hpp"   // addressof

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../type_traits/is_void.hpp"  // is_void
    #include "../type_traits/void_t.hpp"   // void_t


namespace re_std
{

// =============================================================================
// internal detection helpers
// =============================================================================

namespace internal
{

    // ---------- element_type detection ----------
    //   if Ptr::element_type is defined, use it. Otherwise extract
    //   the first template argument from Ptr.

    // ptr_element_type
    //   trait: element_type: nothing, where Ptr has none of its own.
    template<typename Ptr,
             typename = void>
    struct ptr_element_type
    {
        // primary: no nested element_type. Fall back to head-arg.
    };

    // ptr_element_type<Ptr, void_t<...> >
    //   trait: element_type: Ptr's own.
    template<typename Ptr>
    struct ptr_element_type
    <
        Ptr,
        void_t<typename Ptr::element_type>
    >
    {
        // type
        //   type: Ptr::element_type.
        typedef typename Ptr::element_type type;
    };

    // ptr_head_arg
    //   trait: the first template argument of a class template instance;
    // nothing for anything else.
    template<typename Ptr>
    struct ptr_head_arg
    {};

    // ptr_head_arg<Tmpl<Head, Tail...> >
    //   trait: the first argument of Tmpl<Head, Tail...>: Head.
    template<template<typename, typename...> class Tmpl,
             typename Head,
             typename... Tail>
    struct ptr_head_arg<Tmpl<Head, Tail...> >
    {
        // type
        //   type: Head.
        typedef Head type;
    };

    // ptr_element_type_or_head
    //   trait: element_type where Ptr has none of its own: its first template
    // argument.
    template<typename Ptr,
             typename = void>
    struct ptr_element_type_or_head
        : ptr_head_arg<Ptr>
    {};

    // ptr_element_type_or_head<Ptr, void_t<...> >
    //   trait: element_type: Ptr's own.
    template<typename Ptr>
    struct ptr_element_type_or_head
    <
        Ptr,
        void_t<typename Ptr::element_type>
    >
    {
        // type
        //   type: Ptr::element_type.
        typedef typename Ptr::element_type type;
    };

    // ---------- difference_type detection ----------
    //   if Ptr::difference_type is defined, use it; else ptrdiff_t.

    // ptr_difference_type
    //   trait: difference_type: std::ptrdiff_t, where Ptr has none of its own.
    template<typename Ptr,
             typename = void>
    struct ptr_difference_type
    {
        // type
        //   type: std::ptrdiff_t.
        typedef std::ptrdiff_t type;
    };

    // ptr_difference_type<Ptr, void_t<...> >
    //   trait: difference_type: Ptr's own.
    template<typename Ptr>
    struct ptr_difference_type
    <
        Ptr,
        void_t<typename Ptr::difference_type>
    >
    {
        // type
        //   type: Ptr::difference_type.
        typedef typename Ptr::difference_type type;
    };

    // ---------- rebind detection ----------
    //   if Ptr::template rebind<U> exists, use it.
    //   Else: re-instantiate Ptr's class template, substituting U
    //         for the head argument.

    // ptr_rebind_substituted
    //   trait: rebind by substitution, where Ptr has no rebind: nothing, unless
    // Ptr is a template.
    template<typename Ptr,
             typename U,
             typename = void>
    struct ptr_rebind_substituted
    {};

    // ptr_rebind_substituted<Tmpl<Head, Tail...>, U>
    //   trait: rebind by substitution: Tmpl<Head, Tail...> becomes Tmpl<U,
    // Tail...>.
    template<template<typename, typename...> class Tmpl,
             typename Head,
             typename... Tail,
             typename U>
    struct ptr_rebind_substituted<Tmpl<Head, Tail...>, U>
    {
        // type
        //   type: Tmpl<U, Tail...>.
        typedef Tmpl<U, Tail...> type;
    };

    // ptr_rebind
    //   trait: Ptr rebound to U: by substitution, where Ptr has no rebind
    // member.
    template<typename Ptr,
             typename U,
             typename = void>
    struct ptr_rebind
        : ptr_rebind_substituted<Ptr, U>
    {};

    // ptr_rebind<Ptr, U, void_t<...> >
    //   trait: Ptr rebound to U: Ptr's own rebind<U>.
    template<typename Ptr,
             typename U>
    struct ptr_rebind
    <
        Ptr,
        U,
        void_t
        <
            typename Ptr::template rebind<U>
        >
    >
    {
        // type
        //   type: Ptr::rebind<U>.
        typedef typename Ptr::template rebind<U> type;
    };

    // ---------- what pointer_to takes ----------
    //   the element; but there is no reference to void, and a pointer to
    //   void has traits like any other.

    // ptr_target
    //   trait: what a pointer can be made to: the element.
    template<typename Element,
             bool     IsVoid = is_void<Element>::value>
    struct ptr_target
    {
        // type
        //   type: Element.
        typedef Element type;
    };

    // ptr_target<Element, true>
    //   trait: a type that nothing is of, in the place of void.
    template<typename Element>
    struct ptr_target<Element, true>
    {
        // type
        //   struct: no object's.
        struct type;
    };

}  // internal
// =============================================================================
// pointer_traits  -  primary template
// =============================================================================

// pointer_traits<Ptr>
//   trait: uniform pointer interface for fancy pointers.
template<typename Ptr>
struct pointer_traits
{
    // pointer
    //   type: Ptr, the pointer-like type described.
    typedef Ptr pointer;

    // element_type
    //   type: Ptr::element_type, else Ptr's first template argument.
    typedef typename internal::ptr_element_type_or_head<Ptr>::type
        element_type;

    // difference_type
    //   type: Ptr::difference_type, else std::ptrdiff_t.
    typedef typename internal::ptr_difference_type<Ptr>::type
        difference_type;

    #if RE_STD_LANG_HAS_ALIAS_TEMPLATES
        template<typename U>
        using rebind = typename internal::ptr_rebind<Ptr, U>::type;
    #endif

    /**
     * @brief Returns a fancy pointer to _r, by Ptr::pointer_to.
     *
     * @param[in,out] _r  the object.
     * @return Ptr::pointer_to(_r).
     */
    static RE_STD_CONSTEXPR_CPP20
    pointer pointer_to(
        typename internal::ptr_target<element_type>::type& _r
    )
    {
        return Ptr::pointer_to(_r);
    }
};

// =============================================================================
// pointer_traits<T*>  -  raw pointer specialisation
// =============================================================================

// pointer_traits<T*>
//   trait: specialisation for raw pointers. Always constexpr-friendly.
template<typename T>
struct pointer_traits<T*>
{
    // pointer
    //   type: T*.
    typedef T* pointer;

    // element_type
    //   type: T, the type pointed to.
    typedef T element_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    #if RE_STD_LANG_HAS_ALIAS_TEMPLATES
        template<typename U>
        using rebind = U*;
    #endif

    /**
     * @brief Returns a raw pointer to _r.
     *
     * @param[in,out] _r  the object.
     * @return addressof(_r).
     */
    static RE_STD_CONSTEXPR
    pointer pointer_to(
        typename internal::ptr_target<element_type>::type& _r
    ) RE_STD_NOEXCEPT
    {
        return re_std::addressof(_r);
    }
};

// pointer_traits<void*> and cv-qualified variants need no specialisation of
// their own: element_type is void there, as the standard has it, and pointer_to
// takes a type that no object is of (see ptr_target).

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_POINTER_TRAITS_HPP
