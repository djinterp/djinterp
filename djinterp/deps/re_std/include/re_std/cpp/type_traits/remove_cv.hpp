/*******************************************************************************
* re_std [type_traits]                                             remove_cv.hpp
*
* remove_cv trait header:
*   Strips both top-level const and volatile qualifiers from a type.
* Composes remove_const and remove_volatile.
*
*     remove_cv<const volatile int>::type  -> int
*     remove_cv<const int>::type           -> int
*     remove_cv<volatile int>::type        -> int
*     remove_cv<int>::type                 -> int  (passthrough)
*     remove_cv<const int*>::type          -> const int*  (top-level only)
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_cv and re_std::remove_cv_t, part of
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
* path:      /include/re_std/cpp/type_traits/remove_cv.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_CV
    ---------
2.  REMOVE_CV_T (C++11+ alias)
    --------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_CV_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_CV_HPP 1

// re_std
#include "../../config.hpp"       // RE_STD_* configuration
#include "./remove_const.hpp"     // remove_const
#include "./remove_volatile.hpp"  // remove_volatile


namespace re_std
{


//==============================================================================
// 1.  REMOVE_CV
//==============================================================================

// remove_cv
//   trait: strips top-level const and volatile via composition of
// remove_const and remove_volatile.
template<typename Type>
struct remove_cv
{
    // type
    //   type: Type without its const and volatile.
    typedef typename remove_volatile<
                typename remove_const<Type>::type
            >::type type;
};


//==============================================================================
// 2.  REMOVE_CV_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_cv_t
    //   alias: convenience alias for remove_cv<Type>::type.
    template<typename Type>
    using remove_cv_t = typename remove_cv<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_CV_HPP
