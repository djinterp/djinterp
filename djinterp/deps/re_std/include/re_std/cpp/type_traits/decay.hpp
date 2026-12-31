/*******************************************************************************
* re_std [type_traits]                                                 decay.hpp
*
* decay trait header:
*   Applies the type transformations that occur when an lvalue is passed
* by value: array-to-pointer, function-to-pointer, and removal of
* references and cv-qualifiers. Per [meta.trans.other]:
*   1. let U be remove_reference<Type>::type;
*   2. if is_array<U>: yield remove_extent<U>::type*;
*   3. else if is_function<U>: yield add_pointer<U>::type;
*   4. else: yield remove_cv<U>::type.
*
*     decay<int>::type             -> int
*     decay<int&>::type            -> int
*     decay<const int&>::type      -> int
*     decay<int[5]>::type          -> int*
*     decay<int(&)[5]>::type       -> int*
*     decay<void(int)>::type       -> void(*)(int)
*     decay<void(&)(int)>::type    -> void(*)(int)
*
* HOW TO USE
* ----------
*   Include this header for re_std::decay, re_std::U and re_std::decay_t, part
* of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/decay.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DECAY
    -----
2.  DECAY_T (C++11+ alias)
    ----------------------
*/

#ifndef RE_STD_TYPE_TRAITS_DECAY_HPP
#define RE_STD_TYPE_TRAITS_DECAY_HPP 1

// re_std
#include "../../config.hpp"        // RE_STD_* configuration
#include "./conditional.hpp"       // conditional
#include "./is_array.hpp"          // is_array
#include "./is_function.hpp"       // is_function
#include "./remove_cv.hpp"         // remove_cv
#include "./remove_extent.hpp"     // remove_extent
#include "./remove_reference.hpp"  // remove_reference
#include "./add_pointer.hpp"       // add_pointer


namespace re_std
{


//==============================================================================
// 1.  DECAY
//==============================================================================

namespace internal
{

    // decay_array_or_function
    //   trait: handles the array / function / value-type cases on an
    // already-unreferenced type.
    template<typename U,
             bool IsArray,
             bool IsFunction>
    struct decay_select
    {
        // type
        //   type: U without its cv-qualifiers: neither an array nor a function.
        typedef typename remove_cv<U>::type type;
    };

    // decay_select<U, true, false>
    //   trait: decay of an array: a pointer to its element.
    template<typename U>
    struct decay_select<U, true, false>
    {
        // type
        //   type: a pointer to U's element.
        typedef typename remove_extent<U>::type* type;
    };

    // decay_select<U, false, true>
    //   trait: decay of a function: a pointer to it.
    template<typename U>
    struct decay_select<U, false, true>
    {
        // type
        //   type: a pointer to the function U.
        typedef typename add_pointer<U>::type type;
    };

}  // internal

// decay
//   trait: applies argument-type-decay rules to Type.
template<typename Type>
struct decay
{
private:
    // U
    //   type: Type without its reference, the step decay starts from.
    typedef typename remove_reference<Type>::type U;

public:
    // type
    //   type: the type a by-value parameter of type Type would have.
    typedef typename internal::decay_select<
                U,
                is_array<U>::value,
                is_function<U>::value
            >::type type;
};


//==============================================================================
// 2.  DECAY_T (C++11+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    // decay_t
    //   alias: convenience alias for decay<Type>::type.
    template<typename Type>
    using decay_t = typename decay<Type>::type;

#endif  // RE_STD_LANG_HAS_ALIAS_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_DECAY_HPP
