/*******************************************************************************
* djinterp [re_std]                                     add_lvalue_reference.hpp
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
*     add_lvalue_reference<int&&>::type           -> int&     (C++11+)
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
* path:      /inc/re_std/cpp/type_traits/add_lvalue_reference.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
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

namespace internal
{

    // void_of_reference
    //   trait: void, given a type of which a reference can be formed.
    template<typename Reference>
    struct void_of_reference
    {
        // type
        //   type: void.
        typedef void type;
    };

    // lvalue_reference_of
    //   trait: Type itself, of which no reference can be formed: void, and a
    // function type that has const, volatile, & or && after its parameters.
    template<typename Type,
             typename = void>
    struct lvalue_reference_of
    {
        // type
        //   type: Type.
        typedef Type type;
    };

    // lvalue_reference_of<Type, void>
    //   trait: Type&, for every other type.
    template<typename Type>
    struct lvalue_reference_of<
        Type,
        typename void_of_reference<Type&>::type>
    {
        // type
        //   type: Type&.
        typedef Type& type;
    };

}  // internal

// add_lvalue_reference
//   trait: yields Type& for any referenceable Type, and any other as it is.
// Reference collapsing (C++11+) handles the case where Type is already a
// reference; pre-C++11 the only reference form is lvalue, and `Type&` with
// Type = U& folds to U& by the deduction rules.
template<typename Type>
struct add_lvalue_reference
{
    // type
    //   type: Type&, an lvalue reference to Type, where there is one.
    typedef typename internal::lvalue_reference_of<Type>::type type;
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
