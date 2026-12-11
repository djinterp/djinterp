/*******************************************************************************
* djinterp [re_std]                                                enable_if.hpp
*
* enable_if trait header:
*   Defines member typedef `type` as `Type` when `Condition` is true.
* When `Condition` is false, the primary template has no `type` member,
* causing substitution failure (SFINAE).
*
*   USAGE:
*   In C++11+, typically used as a default template argument:
*     template<typename _T,
*              typename enable_if<is_integral<_T>::value, int>::type = 0>
*     void foo(_T _v);
*
*   In C++98/03, used as a return type or extra parameter:
*     template<typename _T>
*     typename enable_if<is_integral<_T>::value, void>::type
*     foo(_T _v);
*
* HOW TO USE
* ----------
*   Include this header for re_std::enable_if and re_std::enable_if_t, part of
* re_std's <type_traits>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/type_traits/enable_if.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENABLE_IF
    ---------
2.  ENABLE_IF_T (C++11+ alias)
    --------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_ENABLE_IF_HPP
#define RE_STD_TYPE_TRAITS_ENABLE_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  ENABLE_IF
//==============================================================================

// enable_if
//   trait: SFINAE primitive. Has member typedef `type` only when
// `Condition` is true.
template<bool     Condition,
         typename Type = void>
struct enable_if
{};

// enable_if<true, Type>
//   trait: specialization for the true case; provides member typedef
// `type` as `Type`.
template<typename Type>
struct enable_if<true, Type>
{
    typedef Type type;
};


//==============================================================================
// 2.  ENABLE_IF_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // enable_if_t
    //   alias: convenience alias for enable_if<Condition, Type>::type.
    template<bool     Condition,
             typename Type = void>
    using enable_if_t = typename enable_if<Condition, Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std

#endif  // RE_STD_TYPE_TRAITS_ENABLE_IF_HPP
