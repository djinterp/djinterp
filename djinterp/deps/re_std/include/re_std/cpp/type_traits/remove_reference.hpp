/*******************************************************************************
* re_std [type_traits]                                      remove_reference.hpp
*
* remove_reference trait header:
*   Removes one level of reference (lvalue or rvalue) from a type. CV-
* qualifiers on the referent are preserved.
*
*     remove_reference<int&>::type        -> int
*     remove_reference<int&&>::type       -> int          (C++11+ only)
*     remove_reference<const int&>::type  -> const int    (cv preserved)
*     remove_reference<int>::type         -> int          (passthrough)
*
*   PORTABILITY:
*   - C++98/03: only the lvalue reference specialization. References to
*     rvalues did not exist in the language.
*   - C++11+:   adds the rvalue reference specialization, gated on
*     RE_STD_LANG_HAS_RVALUE_REFERENCES.
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_reference and
* re_std::remove_reference_t, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/remove_reference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REMOVE_REFERENCE
    ----------------
2.  REMOVE_REFERENCE_T (C++11+ alias)
    ---------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_REMOVE_REFERENCE_HPP
#define RE_STD_TYPE_TRAITS_REMOVE_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  REMOVE_REFERENCE
//==============================================================================

// remove_reference
//   trait: passthrough (primary template).
template<typename Type>
struct remove_reference
{
    // type
    //   type: Type unchanged: it is not a reference.
    typedef Type type;
};

// remove_reference<Type&>
//   trait: specialization stripping lvalue reference.
template<typename Type>
struct remove_reference<Type&>
{
    // type
    //   type: the type the lvalue reference refers to.
    typedef Type type;
};

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    // remove_reference<Type&&>
    //   trait: specialization stripping rvalue reference.
    template<typename Type>
    struct remove_reference<Type&&>
    {
        // type
        //   type: the type the rvalue reference refers to.
        typedef Type type;
    };

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


//==============================================================================
// 2.  REMOVE_REFERENCE_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // remove_reference_t
    //   alias: convenience alias for remove_reference<Type>::type.
    template<typename Type>
    using remove_reference_t = typename remove_reference<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_REMOVE_REFERENCE_HPP
