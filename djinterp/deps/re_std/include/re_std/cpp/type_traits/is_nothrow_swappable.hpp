/*******************************************************************************
* re_std [type_traits]                                  is_nothrow_swappable.hpp
*
* is_nothrow_swappable trait:
*   true_type if objects of type Type can be swapped with each other AND
* the swap operation is noexcept; false_type otherwise. Equivalent to
* is_nothrow_swappable_with<Type&, Type&> for referenceable types, false
* for non-referenceable types (handled implicitly by add_lvalue_reference
* + SFINAE inside is_swappable_with).
*
*   PORTABILITY:
*   Available on C++11 and later. C++98/03 omits the trait.
*
*   DEPENDENCIES:
*   is_nothrow_swappable_with, add_lvalue_reference.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_nothrow_swappable, part of re_std's
* <type_traits>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/type_traits/is_nothrow_swappable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_NOTHROW_SWAPPABLE_HPP
#define RE_STD_TYPE_TRAITS_IS_NOTHROW_SWAPPABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./is_nothrow_swappable_with.hpp"  // is_nothrow_swappable_with
#include "./add_lvalue_reference.hpp"       // add_lvalue_reference


namespace re_std
{

    // is_nothrow_swappable
    //   trait: true_type if Type is swappable with itself and the swap
    //          operation is noexcept, false_type otherwise.
    template<typename Type>
    struct is_nothrow_swappable
        : is_nothrow_swappable_with<
              typename add_lvalue_reference<Type>::type,
              typename add_lvalue_reference<Type>::type >
    {};

    // is_nothrow_swappable_v (C++14+)
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        template<typename Type>
        RE_STD_CONSTEXPR bool is_nothrow_swappable_v
            = is_nothrow_swappable<Type>::value;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_NOTHROW_SWAPPABLE_HPP
