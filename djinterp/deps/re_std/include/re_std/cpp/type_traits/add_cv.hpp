/*******************************************************************************
* re_std [type_traits]                                                add_cv.hpp
*
* add_cv trait header:
*   Adds top-level const and volatile qualifiers to a type. Composition
* of add_const over add_volatile (order is irrelevant).
*
*     add_cv<int>::type            -> const volatile int
*     add_cv<const int>::type      -> const volatile int    (idempotent on c)
*     add_cv<int&>::type           -> int&                  (refs ignore cv)
*
* HOW TO USE
* ----------
*   Include this header for re_std::add_cv and re_std::add_cv_t, part of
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
* path:      /include/re_std/cpp/type_traits/add_cv.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADD_CV
    ------
2.  ADD_CV_T (C++11+ alias)
    -----------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ADD_CV_HPP
#define RE_STD_TYPE_TRAITS_ADD_CV_HPP 1

// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./add_const.hpp"     // add_const
#include "./add_volatile.hpp"  // add_volatile


namespace re_std
{


//==============================================================================
// 1.  ADD_CV
//==============================================================================

// add_cv
//   trait: yields Type with both top-level const and volatile added.
template<typename Type>
struct add_cv
{
    // type
    //   type: Type with const and volatile added.
    typedef typename add_const<
                typename add_volatile<Type>::type
            >::type type;
};


//==============================================================================
// 2.  ADD_CV_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // add_cv_t
    //   alias: convenience alias for add_cv<Type>::type.
    template<typename Type>
    using add_cv_t = typename add_cv<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_ADD_CV_HPP
