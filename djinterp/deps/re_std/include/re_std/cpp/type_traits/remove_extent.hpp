/*******************************************************************************
* re_std [type_traits]                                         remove_extent.hpp
*
* remove_extent trait header:
*   Strips one level of array dimensioning from a type. If Type is an
* array (bounded or unbounded), yields the element type; otherwise
* yields Type unchanged.
*
*     remove_extent<int[5]>::type      -> int
*     remove_extent<int[]>::type       -> int
*     remove_extent<int[3][5]>::type   -> int[5]      (only one level)
*     remove_extent<int>::type         -> int         (passthrough)
*     remove_extent<int*>::type        -> int*        (pointers untouched)
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_extent and re_std::remove_extent_t,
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
* path:      /include/re_std/cpp/type_traits/remove_extent.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_EXTENT
    -------------
2.  REMOVE_EXTENT_T (C++11+ alias)
    ------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_EXTENT_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_EXTENT_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  REMOVE_EXTENT
//==============================================================================

// remove_extent
//   trait: passthrough (primary template).
template<typename Type>
struct remove_extent
{
    // type
    //   type: Type unchanged: it is not an array.
    typedef Type type;
};

// remove_extent<Type[]>
//   trait: unbounded array specialization.
template<typename Type>
struct remove_extent<Type[]>
{
    // type
    //   type: the element type: one extent removed.
    typedef Type type;
};

// remove_extent<Type[N]>
//   trait: bounded array specialization.
template<typename Type,
         std::size_t N>
struct remove_extent<Type[N]>
{
    // type
    //   type: the element type: one extent removed.
    typedef Type type;
};


//==============================================================================
// 2.  REMOVE_EXTENT_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_extent_t
    //   alias: convenience alias for remove_extent<Type>::type.
    template<typename Type>
    using remove_extent_t = typename remove_extent<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_EXTENT_HPP
