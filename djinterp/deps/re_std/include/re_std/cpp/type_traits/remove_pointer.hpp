/*******************************************************************************
* re_std [type_traits]                                        remove_pointer.hpp
*
* remove_pointer trait header:
*   Removes one level of pointer indirection, including through cv-
* qualified pointer forms (T* const, T* volatile, T* const volatile).
*
*     remove_pointer<int*>::type                 -> int
*     remove_pointer<int* const>::type           -> int
*     remove_pointer<int* volatile>::type        -> int
*     remove_pointer<int* const volatile>::type  -> int
*     remove_pointer<int>::type                  -> int  (passthrough)
*     remove_pointer<int**>::type                -> int* (one level only)
*     remove_pointer<const int*>::type           -> const int  (cv on pointee
*                                                              is preserved)
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_pointer and re_std::remove_pointer_t,
* part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/remove_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_POINTER
    --------------
2.  REMOVE_POINTER_T (C++11+ alias)
    -------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_POINTER_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_POINTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  REMOVE_POINTER
//==============================================================================

// remove_pointer
//   trait: passthrough (primary template).
template<typename Type>
struct remove_pointer
{
    // type
    //   type: Type unchanged: it is not a pointer.
    typedef Type type;
};

// remove_pointer<Type*>
//   trait: specialization stripping unqualified pointer.
template<typename Type>
struct remove_pointer<Type*>
{
    // type
    //   type: the type the pointer points to.
    typedef Type type;
};

// remove_pointer<Type* const>
//   trait: specialization stripping const-qualified pointer.
template<typename Type>
struct remove_pointer<Type* const>
{
    // type
    //   type: the type the const pointer points to.
    typedef Type type;
};

// remove_pointer<Type* volatile>
//   trait: specialization stripping volatile-qualified pointer.
template<typename Type>
struct remove_pointer<Type* volatile>
{
    // type
    //   type: the type the volatile pointer points to.
    typedef Type type;
};

// remove_pointer<Type* const volatile>
//   trait: specialization stripping cv-qualified pointer.
template<typename Type>
struct remove_pointer<Type* const volatile>
{
    // type
    //   type: the type the const volatile pointer points to.
    typedef Type type;
};


//==============================================================================
// 2.  REMOVE_POINTER_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_pointer_t
    //   alias: convenience alias for remove_pointer<Type>::type.
    template<typename Type>
    using remove_pointer_t = typename remove_pointer<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_POINTER_HPP
