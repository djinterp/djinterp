/*******************************************************************************
* re_std [type_traits]                                          remove_const.hpp
*
* remove_const trait header:
*   Strips top-level const-qualifier from a type. Yields member typedef
* `type` as the unqualified form.
*
*     remove_const<const int>::type           -> int
*     remove_const<int>::type                 -> int          (passthrough)
*     remove_const<const int*>::type          -> const int*   (top-level only)
*     remove_const<int* const>::type          -> int*         (top-level only)
*     remove_const<const volatile int>::type  -> volatile int (volatile kept)
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_const and re_std::remove_const_t,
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
* path:      /include/re_std/cpp/type_traits/remove_const.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_CONST
    ------------
2.  REMOVE_CONST_T (C++11+ alias)
    -----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_CONST_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_CONST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  REMOVE_CONST
//==============================================================================

// remove_const
//   trait: passthrough (primary template).
template<typename Type>
struct remove_const
{
    // type
    //   type: Type unchanged: it is not const.
    typedef Type type;
};

// remove_const<const Type>
//   trait: specialization stripping top-level const.
template<typename Type>
struct remove_const<const Type>
{
    // type
    //   type: Type without its const.
    typedef Type type;
};


//==============================================================================
// 2.  REMOVE_CONST_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_const_t
    //   alias: convenience alias for remove_const<Type>::type.
    template<typename Type>
    using remove_const_t = typename remove_const<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_CONST_HPP
