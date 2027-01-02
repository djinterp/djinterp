/*******************************************************************************
* djinterp [re_std]                                              add_pointer.hpp
*
* add_pointer trait header:
*   Yields the pointer-to form of Type, stripping any top-level
* reference first (since `T&*` is ill-formed). Per [meta.trans.ptr].
*
*     add_pointer<int>::type           -> int*
*     add_pointer<int&>::type          -> int*           (ref stripped)
*     add_pointer<int&&>::type         -> int*           (ref stripped, C++11+)
*     add_pointer<int*>::type          -> int**
*     add_pointer<const int>::type     -> const int*
*     add_pointer<void()>::type        -> void(*)()      (function pointer)
*     add_pointer<void>::type          -> void*
*
*   PORTABILITY:
*   The reference-stripping step uses remove_reference; for non-
* referenceable types (the abstract case where forming a pointer fails,
* e.g. function types with cv/ref qualifiers), behavior matches the
* compiler's natural rules.
*
* HOW TO USE
* ----------
*   Include this header for re_std::add_pointer and re_std::add_pointer_t, part
* of re_std's <type_traits>.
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
* path:      /inc/re_std/cpp/type_traits/add_pointer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADD_POINTER
    -----------
2.  ADD_POINTER_T (C++11+ alias)
    ----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ADD_POINTER_HPP
#define RE_STD_TYPE_TRAITS_ADD_POINTER_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./remove_reference.hpp"  // remove_reference


namespace re_std
{


//==============================================================================
// 1.  ADD_POINTER
//==============================================================================

namespace internal
{

    // void_of_pointer
    //   trait: void, given a type to which a pointer can be formed.
    template<typename Pointer>
    struct void_of_pointer
    {
        // type
        //   type: void.
        typedef void type;
    };

    // pointer_to
    //   trait: Type itself, to which no pointer can be formed: a function type
    // that has const, volatile, & or && after its parameters.
    template<typename Type,
             typename = void>
    struct pointer_to
    {
        // type
        //   type: Type.
        typedef Type type;
    };

    // pointer_to<Type, void>
    //   trait: Type*, for every other type.
    template<typename Type>
    struct pointer_to<
        Type,
        typename void_of_pointer<Type*>::type>
    {
        // type
        //   type: Type*.
        typedef Type* type;
    };

}  // internal

// add_pointer
//   trait: yields a pointer to the unreferenced form of Type, or Type itself
// where there is no pointer to it.
template<typename Type>
struct add_pointer
{
    // type
    //   type: a pointer to Type, its reference removed first.
    typedef typename internal::pointer_to<
        typename remove_reference<Type>::type>::type type;
};


//==============================================================================
// 2.  ADD_POINTER_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // add_pointer_t
    //   alias: convenience alias for add_pointer<Type>::type.
    template<typename Type>
    using add_pointer_t = typename add_pointer<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_ADD_POINTER_HPP
