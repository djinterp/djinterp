/*******************************************************************************
* re_std [type_traits]                                             add_const.hpp
*
* add_const trait header:
*   Adds a top-level const-qualifier to a type. Yields member typedef
* `type` as the const-qualified form.
*
*     add_const<int>::type            -> const int
*     add_const<const int>::type      -> const int       (idempotent)
*     add_const<int&>::type           -> int&            (refs ignore cv)
*     add_const<int*>::type           -> int* const
*
*   PORTABILITY:
*   Reference types are unchanged: cv-qualifiers attached to a reference
* type are silently ignored per the C++ standard's reference rules.
*
* HOW TO USE
* ----------
*   Include this header for re_std::add_const and re_std::add_const_t, part of
* re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/add_const.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADD_CONST
    ---------
2.  ADD_CONST_T (C++11+ alias)
    --------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ADD_CONST_HPP
#define RE_STD_TYPE_TRAITS_ADD_CONST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  ADD_CONST
//==============================================================================

// add_const
//   trait: yields Type with a top-level const added. Per [meta.trans.cv],
// if Type is a reference, function, or already const, the trait is a
// no-op. The compiler enforces these rules naturally; no specializations
// are required.
template<typename Type>
struct add_const
{
    // type
    //   type: Type with const added.
    typedef const Type type;
};


//==============================================================================
// 2.  ADD_CONST_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // add_const_t
    //   alias: convenience alias for add_const<Type>::type.
    template<typename Type>
    using add_const_t = typename add_const<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_ADD_CONST_HPP
