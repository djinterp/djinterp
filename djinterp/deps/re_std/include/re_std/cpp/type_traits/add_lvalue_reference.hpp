/*******************************************************************************
* re_std [type_traits]                                  add_lvalue_reference.hpp
*
* add_lvalue_reference trait header:
*   Yields the lvalue-reference form of Type. If Type is `void` (any
* cv-qualification), the trait is a no-op and yields Type unchanged.
* If Type is already an lvalue or rvalue reference, reference collapsing
* (C++11+) or natural template-argument substitution (C++98/03) yields
* the appropriate lvalue reference.
*
*     add_lvalue_reference<int>::type             -> int&
*     add_lvalue_reference<int&>::type            -> int&     (idempotent)
*     add_lvalue_reference<int&&>::type           -> int&     (ref collapse, C++11+)
*     add_lvalue_reference<void>::type            -> void     (no-op)
*     add_lvalue_reference<const void>::type      -> const void
*
*   PORTABILITY:
*   The four cv-qualified forms of `void` are handled by explicit
* specializations to avoid forming the ill-formed type `void&`. All
* other types use the primary template, where `Type&` is well-formed
* by the language rules.
*
* HOW TO USE
* ----------
*   Include this header for re_std::add_lvalue_reference and
* re_std::add_lvalue_reference_t, part of re_std's <type_traits>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/type_traits/add_lvalue_reference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADD_LVALUE_REFERENCE
    --------------------
2.  ADD_LVALUE_REFERENCE_T (C++11+ alias)
    -------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ADD_LVALUE_REFERENCE_HPP
#define RE_STD_TYPE_TRAITS_ADD_LVALUE_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  ADD_LVALUE_REFERENCE
//==============================================================================

// add_lvalue_reference
//   trait: yields Type& for any referenceable Type. Reference collapsing
// (C++11+) handles the case where Type is already a reference; pre-C++11
// the only reference form is lvalue, and `Type&` with Type = U& folds
// to U& by the deduction rules.
template<typename Type>
struct add_lvalue_reference
{
    // type
    //   type: Type&: an lvalue reference to Type.
    typedef Type& type;
};

// void specializations: forming `void&` is ill-formed, so the four
// cv-qualified flavors of void are explicitly mapped to themselves.

// add_lvalue_reference<void>
//   trait: void has no lvalue reference; it maps to itself.
template<>
struct add_lvalue_reference<void>
{
    // type
    //   type: void itself: void has no reference type.
    typedef void type;
};

// add_lvalue_reference<const void>
//   trait: const void has no lvalue reference; it maps to itself.
template<>
struct add_lvalue_reference<const void>
{
    // type
    //   type: const void itself: void has no reference type.
    typedef const void type;
};

// add_lvalue_reference<volatile void>
//   trait: volatile void has no lvalue reference; it maps to itself.
template<>
struct add_lvalue_reference<volatile void>
{
    // type
    //   type: volatile void itself: void has no reference type.
    typedef volatile void type;
};

// add_lvalue_reference<const volatile void>
//   trait: const volatile void has no lvalue reference; it maps to itself.
template<>
struct add_lvalue_reference<const volatile void>
{
    // type
    //   type: const volatile void itself: void has no reference type.
    typedef const volatile void type;
};


//==============================================================================
// 2.  ADD_LVALUE_REFERENCE_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // add_lvalue_reference_t
    //   alias: convenience alias for add_lvalue_reference<Type>::type.
    template<typename Type>
    using add_lvalue_reference_t =
        typename add_lvalue_reference<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_ADD_LVALUE_REFERENCE_HPP
