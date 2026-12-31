/*******************************************************************************
* re_std [type_traits]                                       remove_volatile.hpp
*
* remove_volatile trait header:
*   Strips top-level volatile-qualifier from a type. Yields member
* typedef `type` as the unqualified form.
*
*     remove_volatile<volatile int>::type        -> int
*     remove_volatile<int>::type                 -> int          (passthrough)
*     remove_volatile<volatile int*>::type       -> volatile int*
*                                                 (top-level only)
*     remove_volatile<int* volatile>::type       -> int*
*                                                 (top-level only)
*     remove_volatile<const volatile int>::type  -> const int    (const kept)
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_volatile and
* re_std::remove_volatile_t, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/remove_volatile.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_VOLATILE
    ---------------
2.  REMOVE_VOLATILE_T (C++11+ alias)
    --------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_VOLATILE_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_VOLATILE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  REMOVE_VOLATILE
//==============================================================================

// remove_volatile
//   trait: passthrough (primary template).
template<typename Type>
struct remove_volatile
{
    // type
    //   type: Type unchanged: it is not volatile.
    typedef Type type;
};

// remove_volatile<volatile Type>
//   trait: specialization stripping top-level volatile.
template<typename Type>
struct remove_volatile<volatile Type>
{
    // type
    //   type: Type without its volatile.
    typedef Type type;
};


//==============================================================================
// 2.  REMOVE_VOLATILE_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_volatile_t
    //   alias: convenience alias for remove_volatile<Type>::type.
    template<typename Type>
    using remove_volatile_t = typename remove_volatile<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_VOLATILE_HPP
