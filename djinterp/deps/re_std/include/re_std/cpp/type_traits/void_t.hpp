/*******************************************************************************
* re_std [type_traits]                                                void_t.hpp
*
* void_t alias header:
*   Maps any well-formed type sequence to `void`. The cornerstone of
* the SFINAE detection idiom: a substitution failure in any of the
* template arguments disables the specialization.
*
*   USAGE:
*     template<typename, typename = void>
*     struct has_type_member : false_type {};
*
*     template<typename T>
*     struct has_type_member<T, void_t<typename T::type>> : true_type {};
*
*   PORTABILITY:
*   Requires alias templates and variadic templates (C++11+). Not
* available on C++98/03.
*
* HOW TO USE
* ----------
*   Include this header for re_std::void_t, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/void_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOID_T
    ------
*/

#ifndef RE_STD_TYPE_TRAITS_VOID_T_HPP
#define RE_STD_TYPE_TRAITS_VOID_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: requires alias templates + variadic templates
#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES &&                               \
      RE_STD_LANG_HAS_VARIADIC_TEMPLATES )


namespace re_std
{


//==============================================================================
// 1.  VOID_T
//==============================================================================

namespace internal
{

    // make_void
    //   trait: maps any well-formed type sequence to void. Indirection
    // is required pre-CWG1558 (resolved in C++14) to make void_t
    // properly trigger SFINAE.
    template<typename...>
    struct make_void
    {
        // type
        //   type: void, whatever the arguments, once they are all valid types.
        typedef void type;
    };

}  // internal

// void_t
//   alias: maps any well-formed type sequence to void. Used to trigger
// SFINAE on the well-formedness of an arbitrary expression or type.
template<typename... Types>
using void_t = typename internal::make_void<Types...>::type;

}  // re_std

#endif  // alias templates && variadic templates


#endif  // RE_STD_TYPE_TRAITS_VOID_T_HPP
